//! Compositor-assisted focus for Arbor/Niri, where a portal shortcut has no
//! xdg-activation token. Never inject into an unverified destination window.
use anyhow::{anyhow, bail, Context, Result};

#[cfg(target_os = "linux")]
fn request(message: serde_json::Value) -> Result<serde_json::Value> {
    use std::{
        io::{BufRead, BufReader, Write},
        os::unix::net::UnixStream,
        time::Duration,
    };
    let path = std::env::var_os("ARBOR_SOCKET")
        .or_else(|| std::env::var_os("NIRI_SOCKET"))
        .ok_or_else(|| anyhow!("Compositor focus control unavailable"))?;
    let mut stream = UnixStream::connect(path).context("Connect to compositor")?;
    stream.set_read_timeout(Some(Duration::from_secs(1)))?;
    stream.set_write_timeout(Some(Duration::from_secs(1)))?;
    writeln!(stream, "{message}")?;
    let mut response = String::new();
    BufReader::new(stream).read_line(&mut response)?;
    let reply: serde_json::Value = serde_json::from_str(&response)?;
    reply
        .get("Ok")
        .cloned()
        .ok_or_else(|| anyhow!("Compositor rejected focus request"))
}

pub fn supported() -> bool {
    cfg!(target_os = "linux")
        && (std::env::var_os("ARBOR_SOCKET").is_some() || std::env::var_os("NIRI_SOCKET").is_some())
}

/// The window Auto-Type will type into.
pub struct Target {
    pub id: u64,
    pub title: String,
    pub app_id: String,
}

pub fn capture_target() -> Result<Option<Target>> {
    if !supported() {
        return Ok(None);
    }
    #[cfg(target_os = "linux")]
    {
        let reply = request(serde_json::json!("FocusedWindow"))?;
        let window = &reply["FocusedWindow"];
        if window["pid"].as_u64() == Some(std::process::id().into()) {
            bail!("Focus the login field in the destination app, then press the global auto-type shortcut.");
        }
        let id = window["id"]
            .as_u64()
            .ok_or_else(|| anyhow!("No destination window is focused."))?;
        return Ok(Some(Target {
            id,
            title: window["title"].as_str().unwrap_or_default().to_string(),
            app_id: window["app_id"].as_str().unwrap_or_default().to_string(),
        }));
    }
    #[cfg(not(target_os = "linux"))]
    Ok(None)
}

const PICKER_TITLE: &str = "Latch Quick Auto-Type";

fn matches_window_title(actual: &str, expected: &str) -> bool {
    actual == expected
        || actual
            .strip_prefix(expected)
            .is_some_and(|rest| rest.starts_with(" — ") || rest.starts_with(" - "))
}

pub fn focus_picker() -> Result<()> {
    if !supported() {
        return Ok(());
    }
    #[cfg(target_os = "linux")]
    {
        for _ in 0..30 {
            let reply = request(serde_json::json!("Windows"))?;
            if let Some(id) = reply["Windows"]
                .as_array()
                .into_iter()
                .flatten()
                .find(|w| {
                    w["pid"].as_u64() == Some(std::process::id().into())
                        && w["title"]
                            .as_str()
                            .is_some_and(|title| matches_window_title(title, PICKER_TITLE))
                })
                .and_then(|w| w["id"].as_u64())
            {
                return focus(id);
            }
            std::thread::sleep(std::time::Duration::from_millis(20));
        }
        bail!("The auto-type picker could not be focused. Please try again.");
    }
    #[cfg(not(target_os = "linux"))]
    Ok(())
}

pub fn focus_main_window() -> Result<()> {
    if !supported() {
        return Ok(());
    }
    #[cfg(target_os = "linux")]
    {
        for _ in 0..30 {
            let reply = request(serde_json::json!("Windows"))?;
            if let Some(id) = reply["Windows"]
                .as_array()
                .into_iter()
                .flatten()
                .find(|w| {
                    w["pid"].as_u64() == Some(std::process::id().into())
                        && !w["title"]
                            .as_str()
                            .is_some_and(|title| matches_window_title(title, PICKER_TITLE))
                })
                .and_then(|w| w["id"].as_u64())
            {
                return focus(id);
            }
            std::thread::sleep(std::time::Duration::from_millis(20));
        }
        bail!("The Latch window could not be focused.");
    }
    #[cfg(not(target_os = "linux"))]
    Ok(())
}

pub fn restore_target(target: Option<u64>) -> Result<()> {
    if !supported() {
        return Ok(());
    }
    #[cfg(target_os = "linux")]
    return focus(target.ok_or_else(|| anyhow!("No auto-type destination was captured."))?);
    #[cfg(not(target_os = "linux"))]
    {
        let _ = target;
        Ok(())
    }
}

#[cfg(target_os = "linux")]
fn focus(id: u64) -> Result<()> {
    request(serde_json::json!({"Action": {"FocusWindow": {"id": id}}}))?;
    for _ in 0..25 {
        if verify_target(Some(id)).is_ok() {
            return Ok(());
        }
        std::thread::sleep(std::time::Duration::from_millis(20));
    }
    bail!("The destination window did not accept focus.")
}

pub fn verify_target(target: Option<u64>) -> Result<()> {
    if !supported() {
        return Ok(());
    }
    #[cfg(target_os = "linux")]
    {
        let reply = request(serde_json::json!("FocusedWindow"))?;
        if target.is_none() || reply["FocusedWindow"]["id"].as_u64() != target {
            bail!("Focus changed before auto-type. Focus the login field and try again.");
        }
    }
    #[cfg(not(target_os = "linux"))]
    let _ = target;
    Ok(())
}

#[cfg(all(test, target_os = "linux"))]
mod tests {
    use super::*;
    use std::{collections::HashMap, fs, process::{Child, Command, Stdio}, time::{Duration, Instant}};
    struct TestProcess(Child);
    impl Drop for TestProcess {
        fn drop(&mut self) { let _ = self.0.kill(); let _ = self.0.wait(); }
    }
    #[test]
    fn matches_qt_app_suffixed_window_titles() {
        assert!(matches_window_title("Latch Quick Auto-Type", PICKER_TITLE));
        assert!(matches_window_title("Latch Quick Auto-Type — Latch", PICKER_TITLE));
        assert!(matches_window_title("Latch Quick Auto-Type - Latch", PICKER_TITLE));
        assert!(!matches_window_title("Latch — ben — Latch", PICKER_TITLE));
        assert!(!matches_window_title("Latch Quick Auto-Type Extra", PICKER_TITLE));
    }

    fn wait_window(pid: u32, title: &str) -> u64 {
        let deadline = Instant::now() + Duration::from_secs(15);
        loop {
            let reply = request(serde_json::json!("Windows")).unwrap();
            if let Some(id) = reply["Windows"].as_array().unwrap().iter()
                .find(|w| {
                    w["pid"].as_u64() == Some(pid.into())
                        && w["title"]
                            .as_str()
                            .is_some_and(|actual| matches_window_title(actual, title))
                })
                .and_then(|w| w["id"].as_u64()) { return id; }
            assert!(Instant::now() < deadline, "Test window did not appear: {title}");
            std::thread::sleep(Duration::from_millis(50));
        }
    }

    #[test]
    #[ignore = "opens an isolated sample Latch and a harmless local test form on Arbor"]
    fn live_picker_accepts_enter_and_types_into_captured_form() {
        assert!(supported());
        latch_core::portal::initialize();
        latch_core::security::harden_process();
        latch_core::autotype::authorize_portal().unwrap();
        let dir = tempfile::tempdir().unwrap();
        let config = dir.path().join("config"); fs::create_dir_all(&config).unwrap();
        fs::write(config.join("settings.json"), r#"{"browser_integration":false,"keepassxc_compat_socket":false,"auto_lock_secs":0}"#).unwrap();
        let root = std::path::Path::new(env!("CARGO_MANIFEST_DIR"));
        let log = fs::File::create(dir.path().join("latch.log")).unwrap();
        let sample = TestProcess(Command::new(root.join("target/debug/latch"))
            .arg("--sample").env("LATCH_CONFIG_DIR", &config)
            .env("LATCH_DATA_DIR", dir.path().join("data"))
            .env("LATCH_NO_PORTAL", "1").env("LATCH_NO_HEARTH", "1")
            .stdout(Stdio::null()).stderr(Stdio::from(log)).spawn().unwrap());
        let form = dir.path().join("Form.qml");
        fs::write(&form, r##"
import QtQuick
import QtQuick.Controls.Basic
ApplicationWindow {
    id: testForm; width: 540; height: 300; visible: true
    title: "Latch Auto-Type Integration Test"
    Column {
        anchors.centerIn: parent; spacing: 12
        Label { text: "Harmless auto-type test — sample credentials only" }
        TextField { id: username; placeholderText: "Sample username"; focus: true; KeyNavigation.tab: password }
        TextField {
            id: password; placeholderText: "Sample password"; echoMode: TextInput.Password
            onAccepted: {
                if (username.text === "benwbooth" && password.text === "K9#mP2vX!qL8nR4$tW7z") {
                    console.log("LATCH_AUTOTYPE_DELIVERY_OK"); Qt.exit(0)
                } else { console.log("LATCH_AUTOTYPE_DELIVERY_WRONG"); Qt.exit(1) }
            }
        }
    }
    Timer { interval: 45000; running: true; onTriggered: Qt.exit(2) }
}
"##).unwrap();
        let mut form_process = TestProcess(Command::new(root.join(".qt-env/bin/qml"))
            .arg("-f").arg(&form).env("QT_QUICK_CONTROLS_STYLE", "Basic")
            .env("QML_IMPORT_PATH", root.join(".qt-env/lib/qt-6/qml"))
            .stdout(Stdio::null()).stderr(Stdio::null()).spawn().unwrap());
        let target = wait_window(form_process.0.id(), "Latch Auto-Type Integration Test");
        focus(target).unwrap();
        let connection = zbus::blocking::connection::Builder::session().unwrap()
            .method_timeout(Duration::from_secs(3)).build().unwrap();
        let service = format!("org.kde.StatusNotifierItem-{}-1", sample.0.id());
        let deadline = Instant::now() + Duration::from_secs(15);
        let menu = loop {
            if let Ok(proxy) = zbus::blocking::Proxy::new(&connection, service.as_str(), "/MenuBar", "com.canonical.dbusmenu") {
                type Layout = (i32, HashMap<String, zbus::zvariant::OwnedValue>, Vec<zbus::zvariant::OwnedValue>);
                if let Ok((_, layout)) = proxy.call::<_, _, (u32, Layout)>("GetLayout", &(0i32, -1i32, Vec::<&str>::new())) {
                    if let Some(id) = layout.2.into_iter().find_map(|child| {
                        let (id, properties, _): Layout = child.try_into().unwrap();
                        let label = properties.get("label").and_then(|v| <&str>::try_from(v).ok());
                        (label == Some("Quick Auto-Type…")).then_some(id)
                    }) { break (proxy, id); }
                }
            }
            assert!(Instant::now() < deadline, "Sample Latch tray was not ready");
            std::thread::sleep(Duration::from_millis(100));
        };
        // The actual tray callback opens the production QML picker and captures this form.
        focus(target).unwrap();
        menu.0.call::<_, _, ()>("Event", &(menu.1, "clicked", zbus::zvariant::Value::from(0i32), 0u32)).unwrap();
        let picker = wait_window(sample.0.id(), "Latch Quick Auto-Type");
        let deadline = Instant::now() + Duration::from_secs(5);
        while verify_target(Some(picker)).is_err() {
            assert!(Instant::now() < deadline, "Picker did not acquire keyboard focus");
            std::thread::sleep(Duration::from_millis(50));
        }
        let empty = latch_core::autotype::AutoTypeContext::default();
        latch_core::autotype::perform_autotype("GitHub", &empty, 0).unwrap();
        std::thread::sleep(Duration::from_millis(200));
        verify_target(Some(picker)).unwrap();
        latch_core::autotype::perform_autotype("{ENTER}", &empty, 0).unwrap();
        let deadline = Instant::now() + Duration::from_secs(12);
        loop {
            if let Some(status) = form_process.0.try_wait().unwrap() {
                assert!(status.success(), "The test form did not receive the selected sample login");
                break;
            }
            assert!(Instant::now() < deadline, "Picker selection did not deliver to the form: {}", fs::read_to_string(dir.path().join("latch.log")).unwrap_or_default());
            std::thread::sleep(Duration::from_millis(100));
        }
    }
}
