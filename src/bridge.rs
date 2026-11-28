//! Rust <-> QML cxx-qt bridge for Latch.

#[cxx_qt::bridge]
pub mod ffi {
    unsafe extern "C++" {
        include!("cxx-qt-lib/qstring.h");
        type QString = cxx_qt_lib::QString;
    }

    unsafe extern "C++" {
        include!("native_helpers.h");
        fn latch_create_app();
        fn latch_run(url: &QString, import_path: &QString) -> i32;
        fn latch_set_icon_theme(dark: bool);
        fn latch_grab_windows(path: &QString);
        fn latch_copy_text(text: &QString, is_secret: bool);
        fn latch_clear_clipboard_if_matches(expected: &QString);
        fn latch_quit();
    }

    extern "RustQt" {
        #[qobject]
        #[qml_element]
        /// Full reactive app snapshot as JSON (unlocked, vault, groups, entries, settings, sync).
        #[qproperty(QString, state_json, cxx_name = "stateJson")]
        #[qproperty(bool, unlocked)]
        #[qproperty(QString, vault_name, cxx_name = "vaultName")]
        #[qproperty(QString, sync_status, cxx_name = "syncStatus")]
        type Latch = super::LatchRust;
    }

    impl cxx_qt::Threading for Latch {}

    #[auto_cxx_name]
    extern "RustQt" {
        /// Async response for a call(key, cmd, argsJson).
        #[qsignal]
        fn async_reply(self: Pin<&mut Latch>, key: QString, json: QString);
        /// Live notification or toast event JSON.
        #[qsignal]
        fn event(self: Pin<&mut Latch>, json: QString);
        /// Single-instance activation request JSON ({autotype?, lock?, open?}).
        #[qsignal]
        fn activate_requested(self: Pin<&mut Latch>, json: QString);
        /// Open the Spotlight-style Quick Auto-Type picker window.
        #[qsignal]
        fn quick_autotype_requested(self: Pin<&mut Latch>, search: QString);
        /// Browser extension pairing confirmation request JSON ({token, fingerprint, idKey}).
        #[qsignal]
        fn association_requested(self: Pin<&mut Latch>, json: QString);

        #[qinvokable]
        fn start(self: Pin<&mut Latch>);
        #[qinvokable]
        fn call(self: &Latch, key: &QString, cmd: &QString, args_json: &QString);
        #[qinvokable]
        fn copy_secret(self: &Latch, text: &QString, is_secret: bool);
        #[qinvokable]
        fn touch_activity(self: &Latch);
        #[qinvokable]
        fn open_url(self: &Latch, url: &QString);
        #[qinvokable]
        fn choose_file(self: &Latch, key: &QString, title: &QString, save_mode: bool, filter_kdbx: bool);
        #[qinvokable]
        fn env(self: &Latch, name: &QString) -> QString;
        #[qinvokable]
        fn set_icon_theme(self: &Latch, dark: bool);
        #[qinvokable]
        fn grab_windows(self: &Latch, path: &QString);
        #[qinvokable]
        fn quit_app(self: &Latch);
    }
}

pub use crate::controller::LatchRust;
