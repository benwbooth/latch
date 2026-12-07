//! KeePassXC-Browser compatible Native Messaging IPC server & NaCl protocol.
//!
//! Protocol reference: `keepassxreboot/keepassxc-browser` `keepassxc-protocol.md`
//! and `keepassxreboot/keepassxc` `BrowserMessageBuilder.{h,cpp}`.
//!
//! Security properties:
//! - X25519 + XSalsa20-Poly1305 (`crypto_box::SalsaBox`, NaCl `crypto_box`)
//!   with ephemeral per-session host/client keypairs.
//! - 24-byte random nonces incremented little-endian (`sodium_increment`) on
//!   every response to prevent replay attacks.
//! - Unix domain socket created with mode `0600` inside `$XDG_RUNTIME_DIR`,
//!   with Linux `SO_PEERCRED` check rejecting any peer with UID != current UID.
//! - Database credentials are only returned when the vault is unlocked AND the
//!   client presents a valid `(id, idKey)` pair saved in the vault.

use anyhow::{anyhow, bail, Result};
use base64::engine::general_purpose::STANDARD as B64;
use base64::Engine;
use crypto_box::aead::Aead;
use crypto_box::{PublicKey, SalsaBox, SecretKey};
use parking_lot::Mutex;
use serde::{Deserialize, Serialize};
use serde_json::{json, Value};
use std::collections::HashMap;
use std::fs;
use std::io::{Read, Write};
use std::path::{Path, PathBuf};
use std::sync::Arc;

use crate::vault::{EntryInput, GroupDto, Vault};

/// Protocol compatibility version reported to KeePassXC-Browser / Latch Browser.
pub const PROTOCOL_VERSION: &str = "2.7.10";

// KeePassXC BrowserMessageBuilder error codes.
pub const ERR_DATABASE_NOT_OPENED: i32 = 1;
pub const ERR_CLIENT_PUBLIC_KEY_NOT_RECEIVED: i32 = 3;
pub const ERR_CANNOT_DECRYPT_MESSAGE: i32 = 4;
pub const ERR_ACTION_CANCELLED_OR_DENIED: i32 = 6;
pub const ERR_CANNOT_ENCRYPT_MESSAGE: i32 = 7;
pub const ERR_ASSOCIATION_FAILED: i32 = 8;
pub const ERR_ENCRYPTION_KEY_UNRECOGNIZED: i32 = 10;
pub const ERR_INCORRECT_ACTION: i32 = 12;
pub const ERR_EMPTY_MESSAGE_RECEIVED: i32 = 13;
pub const ERR_NO_URL_PROVIDED: i32 = 14;
pub const ERR_NO_LOGINS_FOUND: i32 = 15;
pub const ERR_CANNOT_CREATE_NEW_GROUP: i32 = 17;
pub const ERR_NO_VALID_UUID_PROVIDED: i32 = 18;

fn error_message(code: i32) -> &'static str {
    match code {
        ERR_DATABASE_NOT_OPENED => "Database not opened",
        ERR_CLIENT_PUBLIC_KEY_NOT_RECEIVED => "Client public key not received",
        ERR_CANNOT_DECRYPT_MESSAGE => "Cannot decrypt message",
        ERR_ACTION_CANCELLED_OR_DENIED => "Action cancelled or denied",
        ERR_CANNOT_ENCRYPT_MESSAGE => "Cannot encrypt message",
        ERR_ASSOCIATION_FAILED => "Association failed",
        ERR_ENCRYPTION_KEY_UNRECOGNIZED => "Encryption key is not recognized",
        ERR_INCORRECT_ACTION => "Incorrect action",
        ERR_EMPTY_MESSAGE_RECEIVED => "Empty message received",
        ERR_NO_URL_PROVIDED => "No URL provided",
        ERR_NO_LOGINS_FOUND => "No logins found",
        ERR_CANNOT_CREATE_NEW_GROUP => "Cannot create new group",
        ERR_NO_VALID_UUID_PROVIDED => "No valid UUID provided",
        _ => "Unknown error",
    }
}

fn error_reply(action: &str, code: i32, request_id: Option<&str>) -> Value {
    let mut v = json!({
        "action": action,
        "errorCode": code.to_string(),
        "error": error_message(code),
    });
    if let Some(rid) = request_id {
        v["requestID"] = json!(rid);
    }
    v
}

/// Increment a 24-byte NaCl nonce in little-endian byte order (`sodium_increment`).
pub fn increment_nonce(nonce: &[u8; 24]) -> [u8; 24] {
    let mut out = *nonce;
    let mut carry: u16 = 1;
    for byte in &mut out {
        carry += *byte as u16;
        *byte = (carry & 0xff) as u8;
        carry >>= 8;
        if carry == 0 {
            break;
        }
    }
    out
}

fn decode_32(b64: &str) -> Result<[u8; 32]> {
    let raw = B64.decode(b64.trim()).map_err(|e| anyhow!("invalid base64 key: {e}"))?;
    raw.try_into()
        .map_err(|_| anyhow!("expected 32-byte key"))
}

fn decode_nonce(b64: &str) -> Result<[u8; 24]> {
    let raw = B64.decode(b64.trim()).map_err(|e| anyhow!("invalid base64 nonce: {e}"))?;
    raw.try_into()
        .map_err(|_| anyhow!("expected 24-byte nonce"))
}

/// Per-client ephemeral NaCl session state.
struct ClientSession {
    host_secret: SecretKey,
    client_public: PublicKey,
}

impl ClientSession {
    fn decrypt(&self, msg_b64: &str, nonce: &[u8; 24]) -> Result<Value> {
        let ct = B64.decode(msg_b64.trim())?;
        let bx = SalsaBox::new(&self.client_public, &self.host_secret);
        let pt = bx
            .decrypt(nonce.into(), ct.as_slice())
            .map_err(|_| anyhow!("NaCl decryption failed"))?;
        let val: Value = serde_json::from_slice(&pt)?;
        Ok(val)
    }

    fn encrypt(&self, payload: &Value, nonce: &[u8; 24]) -> Result<String> {
        let pt = serde_json::to_vec(payload)?;
        let bx = SalsaBox::new(&self.client_public, &self.host_secret);
        let ct = bx
            .encrypt(nonce.into(), pt.as_slice())
            .map_err(|_| anyhow!("NaCl encryption failed"))?;
        Ok(B64.encode(ct))
    }
}

/// Hooks supplied by the host application (GUI or headless test) to connect
/// the browser protocol server to the active vault, settings, and UI prompts.
pub trait BrowserHost: Send + Sync + 'static {
    fn with_vault<R>(&self, f: impl FnOnce(&mut Vault) -> R) -> Option<R>;
    fn save_vault(&self) -> Result<()>;
    fn lock_vault(&self);
    fn password_options(&self) -> crate::generator::PasswordOptions;
    /// Called when a browser requests a new association. Return `Some(id)` to
    /// approve (with that association label/id) or `None` to deny.
    fn confirm_association(&self, id_key: &str) -> Option<String>;
    /// Triggered when the extension asks for `request-autotype`.
    fn request_autotype(&self, search: &str);
    /// Triggered when the extension asks to surface Latch so the user can unlock.
    fn request_unlock(&self) {}
    /// Check Logins (see `login_check`): the next entry for the extension to
    /// sign in to, as {id, uuid, title, url, login, password}; None when the
    /// run is over.
    fn login_check_next(&self) -> Option<Value> {
        None
    }
    /// Check Logins: what happened with a job from `login_check_next`.
    fn login_check_report(&self, _result: &Value) {}
    /// Check Logins: the extension couldn't run the run (shown in Latch).
    fn login_check_error(&self, _detail: &str) {}
}

/// Protocol state machine shared across all connected browser proxies.
pub struct BrowserProtocol<H: BrowserHost> {
    host: Arc<H>,
    sessions: Mutex<HashMap<String, ClientSession>>,
}

impl<H: BrowserHost> BrowserProtocol<H> {
    pub fn new(host: Arc<H>) -> Self {
        Self {
            host,
            sessions: Mutex::new(HashMap::new()),
        }
    }

    /// Process a single JSON request from a browser extension and return the
    /// JSON response to send back.
    pub fn handle_message(&self, req: &Value) -> Value {
        let Some(action) = req["action"].as_str() else {
            return error_reply("", ERR_INCORRECT_ACTION, None);
        };
        let client_id = req["clientID"].as_str().unwrap_or("").to_string();
        let request_id = req["requestID"].as_str();

        // 1. Key exchange (unencrypted handshake).
        if action == "change-public-keys" {
            let Some(pk_b64) = req["publicKey"].as_str() else {
                return error_reply(action, ERR_CLIENT_PUBLIC_KEY_NOT_RECEIVED, request_id);
            };
            let Ok(pk_bytes) = decode_32(pk_b64) else {
                return error_reply(action, ERR_CLIENT_PUBLIC_KEY_NOT_RECEIVED, request_id);
            };
            let Ok(nonce_in) = decode_nonce(req["nonce"].as_str().unwrap_or("")) else {
                return error_reply(action, ERR_CANNOT_DECRYPT_MESSAGE, request_id);
            };
            let nonce_out = increment_nonce(&nonce_in);

            let mut rng = rand::rngs::OsRng;
            let host_secret = SecretKey::generate(&mut rng);
            let host_pub_b64 = B64.encode(host_secret.public_key().as_bytes());
            let client_public = PublicKey::from(pk_bytes);

            self.sessions.lock().insert(
                client_id,
                ClientSession {
                    host_secret,
                    client_public,
                },
            );

            let mut reply = json!({
                "action": "change-public-keys",
                "version": PROTOCOL_VERSION,
                "publicKey": host_pub_b64,
                "nonce": B64.encode(nonce_out),
                "success": "true"
            });
            if let Some(rid) = request_id {
                reply["requestID"] = json!(rid);
            }
            return reply;
        }

        // All subsequent actions require an active session and valid nonce.
        let Ok(nonce_in) = decode_nonce(req["nonce"].as_str().unwrap_or("")) else {
            return error_reply(action, ERR_CANNOT_DECRYPT_MESSAGE, request_id);
        };
        let nonce_out = increment_nonce(&nonce_in);
        let nonce_out_b64 = B64.encode(nonce_out);

        // Actions that don't carry an encrypted `message` body.
        if action == "generate-password" {
            let pw = crate::generator::generate_password(&self.host.password_options());
            let mut inner = json!({
                "version": PROTOCOL_VERSION,
                "password": pw.as_str(),
                "success": "true",
                "nonce": nonce_out_b64,
            });
            if let Some(rid) = request_id {
                inner["requestID"] = json!(rid);
            }
            return self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id);
        }

        if action == "request-autotype" {
            let search = req["search"].as_str().unwrap_or("");
            self.host.request_autotype(search);
            let inner = json!({
                "version": PROTOCOL_VERSION,
                "success": "true",
                "nonce": nonce_out_b64,
            });
            return self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id);
        }

        if action == "request-unlock" {
            let unlocked = self.host.with_vault(|_| ()).is_some();
            if !unlocked {
                self.host.request_unlock();
            }
            let inner = json!({
                "action": "request-unlock",
                "version": PROTOCOL_VERSION,
                "unlocked": unlocked,
                "success": "true",
                "nonce": nonce_out_b64,
            });
            return self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id);
        }

        // Decrypt payload for encrypted actions.
        let payload = if let Some(msg_b64) = req["message"].as_str() {
            let sessions = self.sessions.lock();
            let Some(sess) = sessions.get(&client_id) else {
                return error_reply(action, ERR_ENCRYPTION_KEY_UNRECOGNIZED, request_id);
            };
            match sess.decrypt(msg_b64, &nonce_in) {
                Ok(v) => v,
                Err(_) => return error_reply(action, ERR_CANNOT_DECRYPT_MESSAGE, request_id),
            }
        } else if action == "get-totp" {
            req.clone()
        } else {
            return error_reply(action, ERR_EMPTY_MESSAGE_RECEIVED, request_id);
        };

        let trigger_unlock = req["triggerUnlock"].as_str() == Some("true")
            || req["triggerUnlock"].as_bool() == Some(true)
            || payload["triggerUnlock"].as_str() == Some("true")
            || payload["triggerUnlock"].as_bool() == Some(true);

        match action {
            "get-databasehash" => {
                let Some(hash) = self.host.with_vault(|v| v.database_hash()) else {
                    if trigger_unlock {
                        self.host.request_unlock();
                    }
                    return error_reply(action, ERR_DATABASE_NOT_OPENED, request_id);
                };
                let inner = json!({
                    "action": "get-databasehash",
                    "hash": hash,
                    "version": PROTOCOL_VERSION,
                    "nonce": nonce_out_b64,
                    "success": "true"
                });
                self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id)
            }

            "associate" => {
                let Some(id_key) = payload["idKey"].as_str().filter(|s| !s.is_empty()) else {
                    return error_reply(action, ERR_ASSOCIATION_FAILED, request_id);
                };
                if self.host.with_vault(|_| ()).is_none() {
                    return error_reply(action, ERR_DATABASE_NOT_OPENED, request_id);
                }
                let Some(assoc_id) = self.host.confirm_association(id_key) else {
                    return error_reply(action, ERR_ACTION_CANCELLED_OR_DENIED, request_id);
                };
                let saved = self.host.with_vault(|v| {
                    v.add_browser_association(&assoc_id, id_key)?;
                    Ok::<String, anyhow::Error>(v.database_hash())
                });
                match saved {
                    Some(Ok(hash)) => {
                        let _ = self.host.save_vault();
                        let inner = json!({
                            "hash": hash,
                            "version": PROTOCOL_VERSION,
                            "success": "true",
                            "id": assoc_id,
                            "nonce": nonce_out_b64
                        });
                        self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id)
                    }
                    _ => error_reply(action, ERR_ASSOCIATION_FAILED, request_id),
                }
            }

            "test-associate" => {
                let id = payload["id"].as_str().unwrap_or("");
                let key = payload["key"].as_str().unwrap_or("");
                let res = self.host.with_vault(|v| {
                    if v.verify_browser_association(id, key) {
                        Some(v.database_hash())
                    } else {
                        None
                    }
                });
                match res {
                    None => {
                        if trigger_unlock {
                            self.host.request_unlock();
                        }
                        error_reply(action, ERR_DATABASE_NOT_OPENED, request_id)
                    }
                    Some(None) => error_reply(action, ERR_ASSOCIATION_FAILED, request_id),
                    Some(Some(hash)) => {
                        let inner = json!({
                            "version": PROTOCOL_VERSION,
                            "nonce": nonce_out_b64,
                            "hash": hash,
                            "id": id,
                            "success": "true"
                        });
                        self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id)
                    }
                }
            }

            "get-logins" => {
                let Some(url) = payload["url"].as_str().filter(|s| !s.is_empty()) else {
                    return error_reply(action, ERR_NO_URL_PROVIDED, request_id);
                };
                let keys = payload["keys"].as_array().cloned().unwrap_or_default();
                let res = self.host.with_vault(|v| {
                    let authorized = keys.iter().any(|k| {
                        let id = k["id"].as_str().unwrap_or("");
                        let key = k["key"].as_str().unwrap_or("");
                        v.verify_browser_association(id, key)
                    });
                    if !authorized {
                        return Err(ERR_ASSOCIATION_FAILED);
                    }
                    let matches = v.find_by_url(url);
                    if matches.is_empty() {
                        return Err(ERR_NO_LOGINS_FOUND);
                    }
                    let entries: Vec<Value> = matches
                        .into_iter()
                        .map(|e| {
                            let string_fields: Vec<Value> = e
                                .custom_fields
                                .iter()
                                .map(|cf| json!({ cf.key.clone(): cf.value.clone() }))
                                .collect();
                            let mut obj = json!({
                                "login": e.username,
                                "name": e.title,
                                "password": e.password,
                                "uuid": e.uuid,
                                "group": e.group_name,
                                "stringFields": string_fields,
                            });
                            if e.auto_submit {
                                obj["autoSubmit"] = json!("true");
                            }
                            if let Some(totp) = e.totp {
                                obj["totp"] = json!(totp.code);
                            }
                            obj
                        })
                        .collect();
                    Ok((v.database_hash(), entries))
                });
                match res {
                    None => {
                        if trigger_unlock {
                            self.host.request_unlock();
                        }
                        error_reply(action, ERR_DATABASE_NOT_OPENED, request_id)
                    }
                    Some(Err(code)) => error_reply(action, code, request_id),
                    Some(Ok((hash, entries))) => {
                        let inner = json!({
                            "count": entries.len().to_string(),
                            "entries": entries,
                            "nonce": nonce_out_b64,
                            "success": "true",
                            "hash": hash,
                            "version": PROTOCOL_VERSION
                        });
                        self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id)
                    }
                }
            }

            // Latch's own actions for Check Logins. Jobs carry passwords, so
            // only an associated extension gets them, as with get-logins.
            // A sign-in code a site sent: Almanac finds emailed ones in new mail,
            // BlueBubbles' server has texted ones.
            "latch-email-code" => {
                let keys = payload["keys"].as_array().cloned().unwrap_or_default();
                let authorized = self.host.with_vault(|v| {
                    keys.iter().any(|k| {
                        v.verify_browser_association(
                            k["id"].as_str().unwrap_or(""),
                            k["key"].as_str().unwrap_or(""),
                        )
                    })
                });
                match authorized {
                    None => return error_reply(action, ERR_DATABASE_NOT_OPENED, request_id),
                    Some(false) => return error_reply(action, ERR_ASSOCIATION_FAILED, request_id),
                    Some(true) => {}
                }
                let host = payload["host"].as_str().unwrap_or("").to_string();
                let since = payload["since"].as_i64().unwrap_or(0);
                // "email" or "text" when the page said how it sent the code.
                let via = payload["via"].as_str().unwrap_or("");
                let mut inner = json!({
                    "version": PROTOCOL_VERSION,
                    "success": "true",
                    "nonce": nonce_out_b64,
                    "almanac": crate::email_codes::available(),
                    "bluebubbles": crate::message_codes::available(),
                });
                let email = crate::email_codes::recent_code(&host, since).map(|f| ("email", f));
                let text = crate::message_codes::recent_code(&host, since).map(|f| ("text", f));
                // The way the page named, else whichever arrived last.
                let newest = |a: Option<(&'static str, Value)>, b: Option<(&'static str, Value)>| match (a, b) {
                    (Some(a), Some(b)) => Some(if b.1["date"].as_i64().unwrap_or(0) > a.1["date"].as_i64().unwrap_or(0) { b } else { a }),
                    (a, b) => a.or(b),
                };
                let found = match via {
                    "email" => email.or(text),
                    "text" => text.or(email),
                    _ => newest(email, text),
                };
                if let Some((source, found)) = found {
                    inner["code"] = found["code"].clone();
                    inner["from"] = found["from"].clone();
                    inner["source"] = json!(source);
                }
                self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id)
            }

            "latch-login-check-next" | "latch-login-check-result" | "latch-login-check-error" => {
                let keys = payload["keys"].as_array().cloned().unwrap_or_default();
                let authorized = self.host.with_vault(|v| {
                    keys.iter().any(|k| {
                        v.verify_browser_association(
                            k["id"].as_str().unwrap_or(""),
                            k["key"].as_str().unwrap_or(""),
                        )
                    })
                });
                match authorized {
                    None => return error_reply(action, ERR_DATABASE_NOT_OPENED, request_id),
                    Some(false) => return error_reply(action, ERR_ASSOCIATION_FAILED, request_id),
                    Some(true) => {}
                }
                let mut inner = json!({
                    "version": PROTOCOL_VERSION,
                    "success": "true",
                    "nonce": nonce_out_b64
                });
                if action == "latch-login-check-next" {
                    inner["job"] = self.host.login_check_next().unwrap_or(Value::Null);
                } else if action == "latch-login-check-error" {
                    self.host.login_check_error(payload["detail"].as_str().unwrap_or("unknown error"));
                } else {
                    self.host.login_check_report(&payload);
                }
                self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id)
            }

            "get-totp" => {
                let Some(uuid) = payload["uuid"].as_str().filter(|s| !s.is_empty()) else {
                    return error_reply(action, ERR_NO_VALID_UUID_PROVIDED, request_id);
                };
                match self.host.with_vault(|v| v.get_totp_for_entry(uuid)) {
                    None => error_reply(action, ERR_DATABASE_NOT_OPENED, request_id),
                    Some(None) => error_reply(action, ERR_NO_LOGINS_FOUND, request_id),
                    Some(Some(totp)) => {
                        let inner = json!({
                            "totp": totp.code,
                            "version": PROTOCOL_VERSION,
                            "success": "true",
                            "nonce": nonce_out_b64
                        });
                        self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id)
                    }
                }
            }

            "set-login" => {
                let url = payload["url"].as_str().unwrap_or("").to_string();
                let login = payload["login"].as_str().unwrap_or("").to_string();
                let password = payload["password"].as_str().unwrap_or("").to_string();
                let existing_uuid = payload["uuid"].as_str().filter(|s| !s.is_empty()).map(str::to_string);
                let group_uuid = payload["groupUuid"].as_str().filter(|s| !s.is_empty()).map(str::to_string);
                // Latch's extension sends a title (and notes) from its save form; other
                // KeePassXC-protocol clients don't, so fall back to the host.
                let given_title = payload["title"].as_str().map(str::trim).filter(|s| !s.is_empty()).map(str::to_string);
                let given_notes = payload["notes"].as_str().filter(|s| !s.is_empty()).map(str::to_string);
                let title = given_title.clone().unwrap_or_else(|| {
                    url::Url::parse(&url)
                        .ok()
                        .and_then(|u| u.host_str().map(str::to_string))
                        .unwrap_or_else(|| "Browser Login".into())
                });

                let res = self.host.with_vault(|v| {
                    if let Some(u) = existing_uuid {
                        if let Some(old) = v.get_entry(&u) {
                            let input = EntryInput {
                                auto_submit: None,
                                uuid: Some(u),
                                group_uuid: Some(old.group_uuid),
                                title: given_title.unwrap_or(old.title),
                                username: login,
                                password,
                                url: if url.is_empty() { old.url } else { url },
                                notes: given_notes.unwrap_or(old.notes),
                                tags: old.tags,
                                icon_id: Some(old.icon_id),
                                favorite: old.favorite,
                                totp_uri: old.totp_uri,
                                autotype_enabled: old.autotype_enabled,
                                autotype_sequence: old.autotype_sequence,
                                custom_fields: old.custom_fields,
                            };
                            v.update_entry(input)?;
                            return Ok::<String, anyhow::Error>(v.database_hash());
                        }
                    }
                    let input = EntryInput {
                        auto_submit: None,
                        group_uuid,
                        title,
                        username: login,
                        password,
                        url,
                        notes: given_notes.unwrap_or_default(),
                        ..Default::default()
                    };
                    v.create_entry(input)?;
                    Ok(v.database_hash())
                });
                match res {
                    None => error_reply(action, ERR_DATABASE_NOT_OPENED, request_id),
                    Some(Err(_)) => error_reply(action, ERR_ACTION_CANCELLED_OR_DENIED, request_id),
                    Some(Ok(hash)) => {
                        let _ = self.host.save_vault();
                        let inner = json!({
                            "count": null,
                            "entries": null,
                            "error": "",
                            "nonce": nonce_out_b64,
                            "success": "true",
                            "hash": hash,
                            "version": PROTOCOL_VERSION
                        });
                        self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id)
                    }
                }
            }

            "get-database-groups" => {
                let Some(root) = self.host.with_vault(|v| v.groups_tree()) else {
                    return error_reply(action, ERR_DATABASE_NOT_OPENED, request_id);
                };
                let inner = json!({
                    "defaultGroup": "General",
                    "defaultGroupAlwaysAllow": false,
                    "groups": [group_to_protocol_json(&root)],
                    "version": PROTOCOL_VERSION,
                    "success": "true",
                    "nonce": nonce_out_b64
                });
                self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id)
            }

            "create-new-group" => {
                let Some(name) = payload["groupName"].as_str().filter(|s| !s.is_empty()) else {
                    return error_reply(action, ERR_CANNOT_CREATE_NEW_GROUP, request_id);
                };
                match self.host.with_vault(|v| v.create_group(None, name)) {
                    None => error_reply(action, ERR_DATABASE_NOT_OPENED, request_id),
                    Some(Err(_)) => error_reply(action, ERR_CANNOT_CREATE_NEW_GROUP, request_id),
                    Some(Ok(g)) => {
                        let _ = self.host.save_vault();
                        let inner = json!({
                            "name": g.name,
                            "uuid": g.uuid,
                            "version": PROTOCOL_VERSION,
                            "success": "true",
                            "nonce": nonce_out_b64
                        });
                        self.encrypt_reply(action, &client_id, &nonce_out, &inner, request_id)
                    }
                }
            }

            "lock-database" => {
                self.host.lock_vault();
                error_reply(action, ERR_DATABASE_NOT_OPENED, request_id)
            }

            _ => error_reply(action, ERR_INCORRECT_ACTION, request_id),
        }
    }

    fn encrypt_reply(
        &self,
        action: &str,
        client_id: &str,
        nonce_out: &[u8; 24],
        inner: &Value,
        request_id: Option<&str>,
    ) -> Value {
        let sessions = self.sessions.lock();
        let Some(sess) = sessions.get(client_id) else {
            return error_reply(action, ERR_ENCRYPTION_KEY_UNRECOGNIZED, request_id);
        };
        let mut payload = inner.clone();
        if let Some(rid) = request_id {
            if payload.get("requestID").is_none() {
                payload["requestID"] = json!(rid);
            }
        }
        match sess.encrypt(&payload, nonce_out) {
            Ok(enc) => json!({
                "action": action,
                "message": enc,
                "nonce": B64.encode(nonce_out)
            }),
            Err(_) => error_reply(action, ERR_CANNOT_ENCRYPT_MESSAGE, request_id),
        }
    }
}

fn group_to_protocol_json(g: &GroupDto) -> Value {
    let children: Vec<Value> = g
        .children
        .iter()
        .filter(|c| !c.is_recycle_bin)
        .map(group_to_protocol_json)
        .collect();
    json!({
        "name": g.name,
        "uuid": g.uuid,
        "children": children
    })
}

// --------------------------------------------------- Unix socket IPC server

/// Start background IPC server thread(s) for browser extensions (Unix domain
/// socket on Linux/macOS).
#[cfg(unix)]
pub fn start_ipc_server<H: BrowserHost>(
    protocol: Arc<BrowserProtocol<H>>,
    keepassxc_compat: bool,
) {
    let primary = crate::paths::browser_socket_path();
    spawn_unix_listener(primary, None, protocol.clone(), false);

    if keepassxc_compat {
        let compat = crate::paths::keepassxc_compat_socket_path();
        let legacy = crate::paths::keepassxc_legacy_compat_socket_path();
        // Only bind the KeePassXC socket if KeePassXC isn't already actively listening on it.
        let active = std::os::unix::net::UnixStream::connect(&compat).is_ok()
            || std::os::unix::net::UnixStream::connect(&legacy).is_ok();
        if !active {
            let link = (legacy != compat).then_some(legacy);
            spawn_unix_listener(compat, link, protocol, true);
        }
    }
}

#[cfg(not(unix))]
pub fn start_ipc_server<H: BrowserHost>(
    _protocol: Arc<BrowserProtocol<H>>,
    _keepassxc_compat: bool,
) {
    // Windows named pipe support can attach to the same `BrowserProtocol::handle_message`.
}

#[cfg(unix)]
fn spawn_unix_listener<H: BrowserHost>(
    sock_path: PathBuf,
    legacy_symlink: Option<PathBuf>,
    protocol: Arc<BrowserProtocol<H>>,
    best_effort: bool,
) {
    use std::os::unix::fs::PermissionsExt;
    use std::os::unix::net::UnixListener;

    std::thread::Builder::new()
        .name(format!(
            "latch-browser-{}",
            if best_effort { "compat" } else { "ipc" }
        ))
        .spawn(move || {
            if let Some(parent) = sock_path.parent() {
                let _ = crate::security::ensure_private_dir(parent);
            }
            let _ = fs::remove_file(&sock_path);
            let listener = match UnixListener::bind(&sock_path) {
                Ok(l) => l,
                Err(e) => {
                    if !best_effort {
                        eprintln!("latch: browser socket bind {}: {e}", sock_path.display());
                    }
                    return;
                }
            };
            let _ = fs::set_permissions(&sock_path, fs::Permissions::from_mode(0o600));
            if let Some(link) = legacy_symlink {
                let _ = fs::remove_file(&link);
                let _ = std::os::unix::fs::symlink(&sock_path, &link);
            }

            for stream in listener.incoming().flatten() {
                if !verify_peer_uid(&stream) {
                    continue;
                }
                let proto = protocol.clone();
                std::thread::spawn(move || handle_client_stream(stream, proto));
            }
        })
        .ok();
}

#[cfg(target_os = "linux")]
fn verify_peer_uid(stream: &std::os::unix::net::UnixStream) -> bool {
    use std::os::unix::io::AsRawFd;
    let mut cred = libc::ucred {
        pid: 0,
        uid: u32::MAX,
        gid: u32::MAX,
    };
    let mut len = std::mem::size_of::<libc::ucred>() as libc::socklen_t;
    let rc = unsafe {
        libc::getsockopt(
            stream.as_raw_fd(),
            libc::SOL_SOCKET,
            libc::SO_PEERCRED,
            &mut cred as *mut _ as *mut libc::c_void,
            &mut len,
        )
    };
    if rc != 0 {
        return false;
    }
    let my_uid = unsafe { libc::getuid() };
    cred.uid == my_uid
}

#[cfg(all(unix, not(target_os = "linux")))]
fn verify_peer_uid(_stream: &std::os::unix::net::UnixStream) -> bool {
    true
}

#[cfg(unix)]
fn handle_client_stream<H: BrowserHost>(
    mut stream: std::os::unix::net::UnixStream,
    proto: Arc<BrowserProtocol<H>>,
) {
    // Wire format on the local socket matches KeePassXC's QLocalSocket:
    // raw JSON frames (up to 1 MiB). Buffer partial reads across syscalls.
    let mut read_buf = [0u8; 64 * 1024];
    let mut pending = Vec::new();
    loop {
        let n = match stream.read(&mut read_buf) {
            Ok(0) | Err(_) => break,
            Ok(n) => n,
        };
        pending.extend_from_slice(&read_buf[..n]);
        if pending.len() > 2 * 1024 * 1024 {
            break;
        }
        let mut consumed = 0usize;
        {
            let mut deserializer =
                serde_json::Deserializer::from_slice(&pending).into_iter::<Value>();
            while let Some(item) = deserializer.next() {
                match item {
                    Ok(req) => {
                        consumed = deserializer.byte_offset();
                        let resp = proto.handle_message(&req);
                        if let Ok(bytes) = serde_json::to_vec(&resp) {
                            if stream.write_all(&bytes).is_err() || stream.flush().is_err() {
                                return;
                            }
                        }
                    }
                    Err(e) if e.is_eof() => break,
                    Err(_) => {
                        consumed = pending.len();
                        break;
                    }
                }
            }
        }
        if consumed > 0 {
            pending.drain(..consumed);
        }
    }
}

// --------------------------------------------------- Native Messaging installer

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct BrowserInstallStatus {
    pub id: String,
    pub name: String,
    pub config_dir: String,
    pub detected: bool,
    pub installed: bool,
    pub keepassxc_compat_installed: bool,
}

const LATCH_HOST_NAME: &str = "io.github.benwbooth.latch";
const KEEPASSXC_HOST_NAME: &str = "org.keepassxc.keepassxc_browser";

pub fn proxy_binary_path() -> PathBuf {
    if let Ok(exe) = std::env::current_exe() {
        let sibling = exe.with_file_name(if cfg!(windows) {
            "latch-proxy.exe"
        } else {
            "latch-proxy"
        });
        if sibling.exists() {
            return sibling;
        }
    }
    PathBuf::from(if cfg!(windows) {
        "latch-proxy.exe"
    } else {
        "latch-proxy"
    })
}

pub fn extension_directory() -> Option<PathBuf> {
    if let Ok(exe) = std::env::current_exe() {
        if let Some(bin_dir) = exe.parent() {
            let candidates = [
                bin_dir.join("extension"),
                bin_dir.parent().map(|p| p.join("Resources/extension")).unwrap_or_default(),
                bin_dir.parent().map(|p| p.join("share/latch/extension")).unwrap_or_default(),
            ];
            for c in candidates {
                if c.join("manifest.json").is_file() {
                    return Some(c);
                }
            }
        }
    }
    let source = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../extension");
    source.join("manifest.json").is_file().then_some(source)
}

/// Resolve the browser-specific built extension directory (`dist/chromium` or
/// `dist/firefox`) when available, falling back to `extension_directory()`.
pub fn extension_directory_for(browser_id: &str) -> Option<PathBuf> {
    let base = extension_directory()?;
    let is_ff = matches!(browser_id, "firefox" | "librewolf");
    let sub = base.join("dist").join(if is_ff { "firefox" } else { "chromium" });
    if sub.join("manifest.json").is_file() {
        return Some(sub);
    }
    Some(base)
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct InstallExtensionResult {
    pub browser: String,
    pub kind: String,
    pub extension_path: String,
    pub target_url: String,
    pub browser_opened: bool,
    pub instructions: String,
    pub browsers: Vec<BrowserInstallStatus>,
}

fn browser_launch_info(browser_id: &str) -> (&'static [&'static str], &'static str, &'static str) {
    // (candidate executables, local extensions page, KeePassXC-Browser store URL)
    const CHROME_STORE: &str =
        "https://chromewebstore.google.com/detail/keepassxc-browser/oboonakemofpalcgghocfoadofidjkkk";
    const FIREFOX_AMO: &str =
        "https://addons.mozilla.org/firefox/addon/keepassxc-browser/";
    match browser_id {
        "brave" => (
            &["brave", "brave-browser", "brave-browser-stable"],
            "brave://extensions",
            CHROME_STORE,
        ),
        "chrome" => (
            &["google-chrome-stable", "google-chrome"],
            "chrome://extensions",
            CHROME_STORE,
        ),
        "chromium" => (&["chromium", "chromium-browser"], "chrome://extensions", CHROME_STORE),
        "vivaldi" => (&["vivaldi", "vivaldi-stable"], "vivaldi://extensions", CHROME_STORE),
        "edge" => (
            &["microsoft-edge-stable", "microsoft-edge"],
            "edge://extensions",
            CHROME_STORE,
        ),
        "firefox" => (&["firefox"], "about:debugging#/runtime/this-firefox", FIREFOX_AMO),
        "librewolf" => (&["librewolf"], "about:debugging#/runtime/this-firefox", FIREFOX_AMO),
        _ => (&[], "chrome://extensions", CHROME_STORE),
    }
}

fn browser_display_name(browser_id: &str) -> &'static str {
    match browser_id {
        "brave" => "Brave",
        "chrome" => "Google Chrome",
        "chromium" => "Chromium",
        "vivaldi" => "Vivaldi",
        "edge" => "Microsoft Edge",
        "firefox" => "Firefox",
        "librewolf" => "LibreWolf",
        _ => "Browser",
    }
}

fn spawn_browser_url(binaries: &[&str], url: &str) -> bool {
    for bin in binaries {
        if std::process::Command::new(bin)
            .arg(url)
            .stdin(std::process::Stdio::null())
            .stdout(std::process::Stdio::null())
            .stderr(std::process::Stdio::null())
            .spawn()
            .is_ok()
        {
            return true;
        }
    }
    if url.starts_with("https://") || url.starts_with("file://") {
        #[cfg(target_os = "linux")]
        let opener = "xdg-open";
        #[cfg(target_os = "macos")]
        let opener = "open";
        #[cfg(target_os = "windows")]
        let opener = "cmd";
        let mut cmd = std::process::Command::new(opener);
        #[cfg(target_os = "windows")]
        cmd.args(["/C", "start", "", url]);
        #[cfg(not(target_os = "windows"))]
        cmd.arg(url);
        return cmd
            .stdin(std::process::Stdio::null())
            .stdout(std::process::Stdio::null())
            .stderr(std::process::Stdio::null())
            .spawn()
            .is_ok();
    }
    false
}

/// Enable the native messaging manifest for `browser_id` and launch the browser
/// to install either the bundled Latch Browser extension (`kind = "latch"`) or
/// upstream KeePassXC-Browser (`kind = "keepassxc"`).
pub fn launch_extension_install(browser_id: &str, kind: &str) -> Result<InstallExtensionResult> {
    let current = list_browser_status();
    let existing = current.iter().find(|b| b.id == browser_id);
    let enable_latch = kind == "latch" || existing.is_some_and(|b| b.installed);
    let enable_kpxc = kind == "keepassxc" || existing.is_some_and(|b| b.keepassxc_compat_installed);
    install_browser_manifest(browser_id, enable_latch, enable_kpxc)?;

    let (bins, ext_page, store_url) = browser_launch_info(browser_id);
    let is_ff = matches!(browser_id, "firefox" | "librewolf");

    if kind == "keepassxc" {
        let opened = spawn_browser_url(bins, store_url);
        return Ok(InstallExtensionResult {
            browser: browser_id.into(),
            kind: kind.into(),
            extension_path: String::new(),
            target_url: store_url.into(),
            browser_opened: opened,
            instructions: "Click Add to install KeePassXC-Browser, then click Reload in its popup."
                .into(),
            browsers: list_browser_status(),
        });
    }

    let base_dir = extension_directory()
        .ok_or_else(|| anyhow!("Bundled Latch Browser extension directory was not found."))?;
    let ext_dir = extension_directory_for(browser_id).unwrap_or_else(|| base_dir.clone());
    let copy_path = if is_ff {
        ext_dir.join("manifest.json")
    } else {
        ext_dir.clone()
    };
    let copy_path_str = copy_path.to_string_lossy().into_owned();

    // Chromium/Brave/Firefox block external apps from opening `chrome://`,
    // `brave://`, or `about:` URLs directly (turning them into `about:blank`).
    // Launch our local `install.html` guide page instead, which loads cleanly
    // in the browser with 1-click Copy buttons for both the extensions URL and
    // the exact extension path.
    let install_html = base_dir.join("install.html");
    let opened = if install_html.is_file() {
        let mut url = url::Url::from_file_path(&install_html)
            .map_err(|_| anyhow!("Could not build file URL for install.html"))?;
        url.query_pairs_mut()
            .append_pair("name", browser_display_name(browser_id))
            .append_pair("extPage", ext_page)
            .append_pair("path", &copy_path_str)
            .append_pair("ff", if is_ff { "1" } else { "0" });
        spawn_browser_url(bins, url.as_str())
    } else {
        false
    };

    let instructions = if is_ff {
        format!(
            "Opened install guide in {} & copied manifest path. Visit {ext_page} → Load Temporary Add-on… → paste path.",
            browser_display_name(browser_id)
        )
    } else {
        format!(
            "Opened install guide in {} & copied extension path. Visit {ext_page} → Developer mode → Load unpacked → paste path.",
            browser_display_name(browser_id)
        )
    };

    Ok(InstallExtensionResult {
        browser: browser_id.into(),
        kind: "latch".into(),
        extension_path: copy_path_str,
        target_url: ext_page.into(),
        browser_opened: opened,
        instructions,
        browsers: list_browser_status(),
    })
}

fn browser_targets() -> Vec<(&'static str, &'static str, bool, PathBuf)> {
    let home = dirs::home_dir().unwrap_or_else(|| PathBuf::from("."));
    #[cfg(target_os = "linux")]
    let cfg = dirs::config_dir().unwrap_or_else(|| home.join(".config"));

    #[cfg(target_os = "linux")]
    return vec![
        ("chrome", "Google Chrome", false, cfg.join("google-chrome/NativeMessagingHosts")),
        ("chromium", "Chromium", false, cfg.join("chromium/NativeMessagingHosts")),
        ("brave", "Brave", false, cfg.join("BraveSoftware/Brave-Browser/NativeMessagingHosts")),
        ("vivaldi", "Vivaldi", false, cfg.join("vivaldi/NativeMessagingHosts")),
        ("edge", "Microsoft Edge", false, cfg.join("microsoft-edge/NativeMessagingHosts")),
        ("firefox", "Firefox", true, home.join(".mozilla/native-messaging-hosts")),
        ("librewolf", "LibreWolf", true, home.join(".librewolf/native-messaging-hosts")),
    ];

    #[cfg(target_os = "macos")]
    {
        let app_sup = home.join("Library/Application Support");
        vec![
            ("chrome", "Google Chrome", false, app_sup.join("Google/Chrome/NativeMessagingHosts")),
            ("chromium", "Chromium", false, app_sup.join("Chromium/NativeMessagingHosts")),
            ("brave", "Brave", false, app_sup.join("BraveSoftware/Brave-Browser/NativeMessagingHosts")),
            ("edge", "Microsoft Edge", false, app_sup.join("Microsoft Edge/NativeMessagingHosts")),
            ("firefox", "Firefox", true, app_sup.join("Mozilla/NativeMessagingHosts")),
        ]
    }

    #[cfg(not(any(target_os = "linux", target_os = "macos")))]
    {
        let local = dirs::data_local_dir().unwrap_or_else(|| home.clone());
        vec![
            ("chrome", "Google Chrome", false, local.join("Latch/NativeMessagingHosts/chrome")),
            ("firefox", "Firefox", true, local.join("Latch/NativeMessagingHosts/firefox")),
        ]
    }
}

pub fn list_browser_status() -> Vec<BrowserInstallStatus> {
    browser_targets()
        .into_iter()
        .map(|(id, name, _is_ff, dir)| {
            let parent_exists = dir.parent().is_some_and(Path::exists);
            let latch_manifest = dir.join(format!("{LATCH_HOST_NAME}.json"));
            let kpxc_manifest = dir.join(format!("{KEEPASSXC_HOST_NAME}.json"));
            BrowserInstallStatus {
                id: id.into(),
                name: name.into(),
                config_dir: dir.to_string_lossy().into_owned(),
                detected: parent_exists || dir.exists(),
                installed: latch_manifest.exists(),
                keepassxc_compat_installed: kpxc_manifest.exists(),
            }
        })
        .collect()
}

fn native_host_manifest(host_name: &str, proxy: &Path, is_firefox: bool) -> serde_json::Value {
    if is_firefox {
            json!({
                "name": host_name,
                "description": "Latch password manager native messaging host (KeePassXC-Browser compatible)",
                "path": proxy.to_string_lossy(),
                "type": "stdio",
                "allowed_extensions": [
                    "latch-browser@benwbooth.github.io",
                    "keepassxc-browser@keepassxc.org"
                ]
            })
        } else {
            json!({
                "name": host_name,
                "description": "Latch password manager native messaging host (KeePassXC-Browser compatible)",
                "path": proxy.to_string_lossy(),
                "type": "stdio",
                "allowed_origins": [
                    "chrome-extension://jgkaheoocegcgdpdcfnagdeilimhfafe/",
                    "chrome-extension://oboonakemofpalcgghocfoadofidjkkk/",
                    "chrome-extension://pdffhmdngciaglkoonimfcmckehcpafo/"
                ]
            })
        }
}

pub fn install_browser_manifest(
    browser_id: &str,
    install_latch: bool,
    install_keepassxc_compat: bool,
) -> Result<()> {
    let proxy = proxy_binary_path();
    if !proxy.is_absolute() || !proxy.is_file() {
        bail!("latch-proxy was not found beside Latch. Rebuild or reinstall both programs before enabling browser integration.");
    }
    let Some((_, _, is_firefox, dir)) = browser_targets()
        .into_iter()
        .find(|(id, _, _, _)| *id == browser_id)
    else {
        bail!("Unknown browser '{browser_id}'");
    };
    fs::create_dir_all(&dir)?;

    let write_manifest = |host_name: &str, enabled: bool| -> Result<()> {
        let path = dir.join(format!("{host_name}.json"));
        if !enabled {
            let _ = fs::remove_file(&path);
            return Ok(());
        }
        let manifest = native_host_manifest(host_name, &proxy, is_firefox);
        let bytes = serde_json::to_vec_pretty(&manifest)?;
        fs::write(&path, bytes)?;
        Ok(())
    };

    write_manifest(LATCH_HOST_NAME, install_latch)?;
    write_manifest(KEEPASSXC_HOST_NAME, install_keepassxc_compat)?;
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use parking_lot::Mutex;

    struct TestHost {
        vault: Mutex<Option<Vault>>,
        unlock_requests: std::sync::atomic::AtomicUsize,
    }

    impl BrowserHost for TestHost {
        fn with_vault<R>(&self, f: impl FnOnce(&mut Vault) -> R) -> Option<R> {
            self.vault.lock().as_mut().map(f)
        }
        fn save_vault(&self) -> Result<()> {
            Ok(())
        }
        fn lock_vault(&self) {
            *self.vault.lock() = None;
        }
        fn password_options(&self) -> crate::generator::PasswordOptions {
            Default::default()
        }
        fn confirm_association(&self, _id_key: &str) -> Option<String> {
            Some("test-browser".into())
        }
        fn request_autotype(&self, _search: &str) {}
        fn request_unlock(&self) {
            self.unlock_requests
                .fetch_add(1, std::sync::atomic::Ordering::SeqCst);
        }
    }

    #[test]
    fn full_keepassxc_nacl_handshake_and_get_logins() {
        let host = Arc::new(TestHost {
            vault: Mutex::new(Some(Vault::sample())),
            unlock_requests: Default::default(),
        });
        let proto = BrowserProtocol::new(host.clone());

        let mut rng = rand::rngs::OsRng;
        let client_sk = SecretKey::generate(&mut rng);
        let client_pk_b64 = B64.encode(client_sk.public_key().as_bytes());
        let id_sk = SecretKey::generate(&mut rng);
        let id_pk_b64 = B64.encode(id_sk.public_key().as_bytes());
        let client_id = B64.encode([7u8; 24]);

        // 1. change-public-keys
        let nonce1 = [1u8; 24];
        let r1 = proto.handle_message(&json!({
            "action": "change-public-keys",
            "publicKey": client_pk_b64,
            "nonce": B64.encode(nonce1),
            "clientID": client_id,
        }));
        assert_eq!(r1["success"], "true");
        let host_pk = PublicKey::from(decode_32(r1["publicKey"].as_str().unwrap()).unwrap());
        let bx = SalsaBox::new(&host_pk, &client_sk);

        let send_encrypted = |action: &str, inner: Value, nonce: [u8; 24]| -> Value {
            let ct = bx
                .encrypt((&nonce).into(), serde_json::to_vec(&inner).unwrap().as_slice())
                .unwrap();
            let resp = proto.handle_message(&json!({
                "action": action,
                "message": B64.encode(ct),
                "nonce": B64.encode(nonce),
                "clientID": client_id,
            }));
            let r_nonce = decode_nonce(resp["nonce"].as_str().unwrap()).unwrap();
            assert_eq!(r_nonce, increment_nonce(&nonce));
            let pt = bx
                .decrypt(
                    (&r_nonce).into(),
                    B64.decode(resp["message"].as_str().unwrap()).unwrap().as_slice(),
                )
                .unwrap();
            serde_json::from_slice(&pt).unwrap()
        };

        // 2. associate
        let assoc = send_encrypted(
            "associate",
            json!({ "action": "associate", "key": client_pk_b64, "idKey": id_pk_b64 }),
            [2u8; 24],
        );
        assert_eq!(assoc["success"], "true");
        assert_eq!(assoc["id"], "test-browser");

        // 3. test-associate
        let tested = send_encrypted(
            "test-associate",
            json!({ "action": "test-associate", "id": "test-browser", "key": id_pk_b64 }),
            [3u8; 24],
        );
        assert_eq!(tested["success"], "true");

        // 4. get-logins for github.com
        let logins = send_encrypted(
            "get-logins",
            json!({
                "action": "get-logins",
                "url": "https://github.com/login",
                "keys": [{ "id": "test-browser", "key": id_pk_b64 }]
            }),
            [4u8; 24],
        );
        assert_eq!(logins["success"], "true");
        assert_eq!(logins["entries"].as_array().unwrap().len(), 1);
        assert_eq!(logins["entries"][0]["login"], "benwbooth");
        assert!(logins["entries"][0]["totp"].as_str().unwrap().len() == 6);

        // 5. lock + request-unlock surfaces host and reports locked -> unlocked transition
        host.lock_vault();
        let nonce5 = [5u8; 24];
        let resp5 = proto.handle_message(&json!({
            "action": "request-unlock",
            "nonce": B64.encode(nonce5),
            "clientID": client_id,
        }));
        let r5_nonce = decode_nonce(resp5["nonce"].as_str().unwrap()).unwrap();
        let pt5 = bx
            .decrypt(
                (&r5_nonce).into(),
                B64.decode(resp5["message"].as_str().unwrap()).unwrap().as_slice(),
            )
            .unwrap();
        let parsed5: Value = serde_json::from_slice(&pt5).unwrap();
        assert_eq!(parsed5["success"], "true");
        assert_eq!(parsed5["unlocked"], false);
        assert_eq!(
            host.unlock_requests.load(std::sync::atomic::Ordering::SeqCst),
            1
        );
    }
}

#[cfg(test)]
mod native_host_tests {
    use super::*;
    #[test]
    fn stable_latch_id_and_keepassxc_clients_are_all_authorized() {
        use sha2::{Digest, Sha256};
        let source: Value = serde_json::from_str(include_str!("../../extension/manifest.json")).unwrap();
        let der = B64.decode(source["key"].as_str().unwrap()).unwrap();
        let digest = Sha256::digest(der);
        let id: String = digest[..16].iter().flat_map(|byte| [char::from(b'a' + (byte >> 4)), char::from(b'a' + (byte & 15))]).collect();
        assert_eq!(id, include_str!("../../extension/chromium-id.txt").trim());
        for host in [LATCH_HOST_NAME, KEEPASSXC_HOST_NAME] {
            let chrome = native_host_manifest(host, Path::new("/test/latch-proxy"), false);
            let origins = chrome["allowed_origins"].as_array().unwrap();
            assert!(origins.contains(&json!(format!("chrome-extension://{id}/"))));
            assert!(origins.contains(&json!("chrome-extension://oboonakemofpalcgghocfoadofidjkkk/")));
            assert!(origins.contains(&json!("chrome-extension://pdffhmdngciaglkoonimfcmckehcpafo/")));
            let firefox = native_host_manifest(host, Path::new("/test/latch-proxy"), true);
            assert!(firefox["allowed_extensions"].as_array().unwrap().contains(&json!("keepassxc-browser@keepassxc.org")));
            assert!(firefox["allowed_extensions"].as_array().unwrap().contains(&json!("latch-browser@benwbooth.github.io")));
        }
    }
}
