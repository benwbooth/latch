//! Direct Google Drive v3 REST backend powered by Hearth Internet Accounts
//! OAuth2 tokens (`io.github.benwbooth.Accounts1.AccessToken`, same as Canopy).
//!
//! Lets users browse folders, download `.kdbx` vaults, and run Latch's full
//! safe two-way sync directly against their existing Hearth Google account
//! without configuring rclone separately.

use anyhow::{anyhow, bail, Context, Result};
use serde_json::{json, Value};
use std::io::Read;
use std::sync::OnceLock;
use std::time::Duration;

use crate::cloud_sync::RemoteItem;
use crate::hearth;

const API: &str = "https://www.googleapis.com/drive/v3";
const UPLOAD: &str = "https://www.googleapis.com/upload/drive/v3";
const FOLDER_MIME: &str = "application/vnd.google-apps.folder";
const KDBX_MIME: &str = "application/octet-stream";

#[derive(Debug, Clone)]
pub struct DriveFileMeta {
    pub id: String,
    pub name: String,
    pub signature: String,
}

fn agent() -> &'static ureq::Agent {
    static AGENT: OnceLock<ureq::Agent> = OnceLock::new();
    AGENT.get_or_init(|| {
        ureq::AgentBuilder::new()
            .timeout_connect(Duration::from_secs(20))
            .timeout_read(Duration::from_secs(90))
            .user_agent(concat!("latch/", env!("CARGO_PKG_VERSION")))
            .try_proxy_from_env(true)
            .build()
    })
}

fn escape_q(s: &str) -> String {
    s.replace('\\', "\\\\").replace('\'', "\\'")
}

fn google_err(status: u16, body: &str) -> anyhow::Error {
    let v: Value = serde_json::from_str(body).unwrap_or(Value::Null);
    let msg = v
        .pointer("/error/message")
        .and_then(|x| x.as_str())
        .unwrap_or(body);
    anyhow!("Google Drive ({status}): {msg}")
}

/// Execute a Google Drive request with automatic one-shot OAuth token refresh on 401.
fn with_auth<F>(account_id: &str, mut call: F) -> Result<ureq::Response>
where
    F: FnMut(&str) -> std::result::Result<ureq::Response, ureq::Error>,
{
    let token = hearth::google_access_token(account_id, false)?;
    match call(&token) {
        Ok(resp) => Ok(resp),
        Err(ureq::Error::Status(401, _)) => {
            let fresh = hearth::google_access_token(account_id, true)?;
            match call(&fresh) {
                Ok(resp) => Ok(resp),
                Err(ureq::Error::Status(code, resp)) => {
                    let body = resp.into_string().unwrap_or_default();
                    Err(google_err(code, &body))
                }
                Err(ureq::Error::Transport(t)) => Err(anyhow!("Network Error: {t}")),
            }
        }
        Err(ureq::Error::Status(code, resp)) => {
            let body = resp.into_string().unwrap_or_default();
            Err(google_err(code, &body))
        }
        Err(ureq::Error::Transport(t)) => Err(anyhow!("Network Error: {t}")),
    }
}

fn find_child(
    account_id: &str,
    parent_id: &str,
    name: &str,
    folders_only: bool,
) -> Result<Option<Value>> {
    let mut q = format!(
        "'{}' in parents and name = '{}' and trashed = false",
        escape_q(parent_id),
        escape_q(name)
    );
    if folders_only {
        q.push_str(&format!(" and mimeType = '{FOLDER_MIME}'"));
    }
    let resp = with_auth(account_id, |tok| {
        agent()
            .get(&format!("{API}/files"))
            .set("Authorization", &format!("Bearer {tok}"))
            .query("q", &q)
            .query("fields", "files(id,name,mimeType,md5Checksum,size,modifiedTime,version)")
            .query("pageSize", "10")
            .query("supportsAllDrives", "true")
            .query("includeItemsFromAllDrives", "true")
            .call()
    })?;
    let v: Value = resp.into_json()?;
    Ok(v["files"].as_array().and_then(|a| a.first()).cloned())
}

fn create_folder(account_id: &str, parent_id: &str, name: &str) -> Result<String> {
    let meta = json!({
        "name": name,
        "mimeType": FOLDER_MIME,
        "parents": [parent_id]
    });
    let resp = with_auth(account_id, |tok| {
        agent()
            .post(&format!("{API}/files"))
            .set("Authorization", &format!("Bearer {tok}"))
            .query("fields", "id")
            .send_json(meta.clone())
    })?;
    let v: Value = resp.into_json()?;
    v["id"]
        .as_str()
        .map(str::to_string)
        .ok_or_else(|| anyhow!("Google Drive returned no folder id"))
}

fn resolve_folder_id(account_id: &str, subpath: &str, create_missing: bool) -> Result<Option<String>> {
    let mut current = "root".to_string();
    for seg in subpath.split('/').filter(|s| !s.is_empty()) {
        if let Some(found) = find_child(account_id, &current, seg, true)? {
            if let Some(id) = found["id"].as_str() {
                current = id.to_string();
                continue;
            }
        }
        if create_missing {
            current = create_folder(account_id, &current, seg)?;
        } else {
            return Ok(None);
        }
    }
    Ok(Some(current))
}

fn meta_from_value(v: &Value) -> Option<DriveFileMeta> {
    let id = v["id"].as_str()?.to_string();
    let name = v["name"].as_str().unwrap_or("").to_string();
    let md5 = v["md5Checksum"].as_str().unwrap_or("");
    let size = v["size"].as_str().unwrap_or("0");
    let ver = v["version"].as_str().unwrap_or("");
    let mtime = v["modifiedTime"].as_str().unwrap_or("");
    let signature = if !md5.is_empty() {
        format!("{md5}:{size}:{ver}")
    } else {
        format!("{mtime}:{size}:{ver}")
    };
    Some(DriveFileMeta {
        id,
        name,
        signature,
    })
}

/// List folders and `.kdbx` files at `<subpath>` inside Google Drive My Drive.
pub fn list_path(account_id: &str, subpath: &str) -> Result<Vec<RemoteItem>> {
    let clean = subpath.trim_matches('/');
    let Some(folder_id) = resolve_folder_id(account_id, clean, false)? else {
        return Ok(Vec::new());
    };
    let q = format!("'{}' in parents and trashed = false", escape_q(&folder_id));
    let mut items = Vec::new();
    let mut page_token: Option<String> = None;

    loop {
        let resp = with_auth(account_id, |tok| {
            let mut req = agent()
                .get(&format!("{API}/files"))
                .set("Authorization", &format!("Bearer {tok}"))
                .query("q", &q)
                .query("fields", "nextPageToken,files(id,name,mimeType,size,modifiedTime)")
                .query("pageSize", "200")
                .query("orderBy", "folder,name")
                .query("supportsAllDrives", "true")
                .query("includeItemsFromAllDrives", "true");
            if let Some(pt) = page_token.as_deref() {
                req = req.query("pageToken", pt);
            }
            req.call()
        })?;
        let v: Value = resp.into_json()?;
        if let Some(arr) = v["files"].as_array() {
            for f in arr {
                let Some(name) = f["name"].as_str() else {
                    continue;
                };
                let is_dir = f["mimeType"].as_str() == Some(FOLDER_MIME);
                if !is_dir && !name.to_ascii_lowercase().ends_with(".kdbx") {
                    continue;
                }
                let rel = if clean.is_empty() {
                    name.to_string()
                } else {
                    format!("{clean}/{name}")
                };
                let size = f["size"]
                    .as_str()
                    .and_then(|s| s.parse::<i64>().ok())
                    .unwrap_or(0);
                items.push(RemoteItem {
                    name: name.to_string(),
                    path: rel,
                    is_dir,
                    size,
                    mod_time: f["modifiedTime"].as_str().unwrap_or("").to_string(),
                });
            }
        }
        page_token = v["nextPageToken"]
            .as_str()
            .filter(|s| !s.is_empty())
            .map(str::to_string);
        if page_token.is_none() || items.len() >= 1000 {
            break;
        }
    }

    items.sort_by(|a, b| {
        b.is_dir
            .cmp(&a.is_dir)
            .then_with(|| a.name.to_lowercase().cmp(&b.name.to_lowercase()))
    });
    Ok(items)
}

/// Stat a `.kdbx` file at `remote_path` (e.g. `Vaults/Passwords.kdbx`).
pub fn stat_file(account_id: &str, remote_path: &str) -> Result<Option<DriveFileMeta>> {
    let clean = remote_path.trim_matches('/');
    if clean.is_empty() {
        bail!("Remote path cannot be empty.");
    }
    let (dir, file_name) = match clean.rsplit_once('/') {
        Some((d, f)) => (d, f),
        None => ("", clean),
    };
    let Some(parent_id) = resolve_folder_id(account_id, dir, false)? else {
        return Ok(None);
    };
    let Some(found) = find_child(account_id, &parent_id, file_name, false)? else {
        return Ok(None);
    };
    Ok(meta_from_value(&found))
}

/// Download raw bytes of a Google Drive file by path.
pub fn download_file(account_id: &str, remote_path: &str) -> Result<Vec<u8>> {
    let meta = stat_file(account_id, remote_path)?
        .ok_or_else(|| anyhow!("File not found on Google Drive: {remote_path}"))?;
    download_by_id(account_id, &meta.id)
}

/// Download raw bytes of a Google Drive file by its Drive file ID.
pub fn download_by_id(account_id: &str, file_id: &str) -> Result<Vec<u8>> {
    let resp = with_auth(account_id, |tok| {
        agent()
            .get(&format!("{API}/files/{file_id}"))
            .set("Authorization", &format!("Bearer {tok}"))
            .query("alt", "media")
            .query("supportsAllDrives", "true")
            .call()
    })?;
    let mut bytes = Vec::new();
    resp.into_reader()
        .read_to_end(&mut bytes)
        .context("read Google Drive media response")?;
    Ok(bytes)
}

/// Upload bytes to `remote_path` on Google Drive:
/// - Updates existing file in-place (`PATCH uploadType=media`), preserving Drive
///   revision history and File ID.
/// - Or creates parent folders and uploads new file (`POST uploadType=multipart`).
pub fn upload_file(
    account_id: &str,
    remote_path: &str,
    bytes: &[u8],
) -> Result<DriveFileMeta> {
    let clean = remote_path.trim_matches('/');
    if clean.is_empty() {
        bail!("Remote path cannot be empty.");
    }
    let (dir, file_name) = match clean.rsplit_once('/') {
        Some((d, f)) => (d, f),
        None => ("", clean),
    };
    let parent_id = resolve_folder_id(account_id, dir, true)?
        .ok_or_else(|| anyhow!("Could not create parent folder on Google Drive"))?;

    if let Some(existing) = find_child(account_id, &parent_id, file_name, false)? {
        if let Some(id) = existing["id"].as_str() {
            let resp = with_auth(account_id, |tok| {
                agent()
                    .request("PATCH", &format!("{UPLOAD}/files/{id}"))
                    .set("Authorization", &format!("Bearer {tok}"))
                    .set("Content-Type", KDBX_MIME)
                    .query("uploadType", "media")
                    .query("fields", "id,name,md5Checksum,size,modifiedTime,version")
                    .query("supportsAllDrives", "true")
                    .send_bytes(bytes)
            })?;
            let v: Value = resp.into_json()?;
            return meta_from_value(&v)
                .ok_or_else(|| anyhow!("Google Drive update returned invalid metadata"));
        }
    }

    // Create new file via multipart/related upload.
    let boundary = "latch_kdbx_boundary_9a8f7e6d";
    let meta_json = json!({
        "name": file_name,
        "parents": [parent_id]
    })
    .to_string();

    let mut body = Vec::with_capacity(meta_json.len() + bytes.len() + 256);
    body.extend_from_slice(
        format!(
            "--{boundary}\r\nContent-Type: application/json; charset=UTF-8\r\n\r\n{meta_json}\r\n\
             --{boundary}\r\nContent-Type: {KDBX_MIME}\r\n\r\n"
        )
        .as_bytes(),
    );
    body.extend_from_slice(bytes);
    body.extend_from_slice(format!("\r\n--{boundary}--\r\n").as_bytes());

    let resp = with_auth(account_id, |tok| {
        agent()
            .post(&format!("{UPLOAD}/files"))
            .set("Authorization", &format!("Bearer {tok}"))
            .set(
                "Content-Type",
                &format!("multipart/related; boundary={boundary}"),
            )
            .query("uploadType", "multipart")
            .query("fields", "id,name,md5Checksum,size,modifiedTime,version")
            .query("supportsAllDrives", "true")
            .send_bytes(&body)
    })?;
    let v: Value = resp.into_json()?;
    meta_from_value(&v).ok_or_else(|| anyhow!("Google Drive create returned invalid metadata"))
}
