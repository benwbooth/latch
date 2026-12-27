import QtQuick
import QtQuick.Controls.Basic

// General & Security Settings Sheet.
Sheet {
    id: ss
    property var win
    property string appearance: "auto"
    property int autoLockMins: 10
    property int clipClearSecs: 20
    property bool lockOnScreen: true
    property bool lockOnSleep: true
    property bool quickUnlock: false
    property bool saveInKeyring: false
    property bool closeToTray: true
    property bool lockOnClose: true
    property bool minimizeToTray: true

    title: "Latch Settings"
    width: Math.min(parent ? parent.width - 40 : 520, Math.round(480 * Theme.pt))

    function openSheet() {
        const s = win.settings || {}
        appearance = s.appearance || "auto"
        autoLockMins = Math.round((s.auto_lock_secs !== undefined ? s.auto_lock_secs : 600) / 60)
        clipClearSecs = s.clipboard_clear_secs !== undefined ? s.clipboard_clear_secs : 20
        lockOnScreen = s.lock_on_screen_lock !== false
        lockOnSleep = s.lock_on_sleep !== false
        quickUnlock = s.quick_unlock === true
        saveInKeyring = s.save_password_in_keyring === true
        closeToTray = s.close_to_tray !== false
        lockOnClose = s.lock_on_close !== false
        minimizeToTray = s.minimize_to_tray !== false
        open()
    }

    Column {
        width: parent.width; spacing: 6
        GLabel { text: "Appearance"; font.pixelSize: Theme.small; font.bold: true; color: Theme.fgSecondary }
        Segmented {
            readonly property var opts: ["auto", "dark", "light"]
            model: [{ text: "Follow Hearth" }, { text: "Dark" }, { text: "Light" }]
            current: Math.max(0, opts.indexOf(ss.appearance))
            onPicked: i => ss.appearance = opts[i]
        }
    }

    Row {
        width: parent.width; spacing: 10
        GLabel { text: "Auto-lock after inactivity: " + (ss.autoLockMins === 0 ? "Never" : ss.autoLockMins + " min"); width: 220; anchors.verticalCenter: parent.verticalCenter }
        Slider {
            width: parent.width - 230
            from: 0; to: 60; stepSize: 1
            value: ss.autoLockMins
            onMoved: ss.autoLockMins = Math.round(value)
        }
    }

    Row {
        width: parent.width; spacing: 10
        GLabel { text: "Clear secret clipboard after: " + (ss.clipClearSecs === 0 ? "Never" : ss.clipClearSecs + " s"); width: 220; anchors.verticalCenter: parent.verticalCenter }
        Slider {
            width: parent.width - 230
            from: 0; to: 120; stepSize: 5
            value: ss.clipClearSecs
            onMoved: ss.clipClearSecs = Math.round(value)
        }
    }

    Column {
        width: parent.width
        spacing: 6
        visible: win.stateObj.systemAuthSupported === true
        Row {
            spacing: 8
            GSwitch { checked: ss.quickUnlock; onToggled: ss.quickUnlock = checked }
            GLabel { text: "Enable quick unlock"; anchors.verticalCenter: parent.verticalCenter }
        }
        GLabel {
            width: parent.width
            text: "Use system authentication, including fingerprint, to unlock again. Keeps vault credentials in memory until Latch exits or another vault is opened."
            wrapMode: Text.Wrap; elide: Text.ElideNone
            font.pixelSize: Theme.caption; color: Theme.fgSecondary
        }
    }

    Column {
        width: parent.width
        spacing: 6
        visible: win.stateObj.keyringSupported === true
        Row {
            width: parent.width
            spacing: 8
            GSwitch { checked: ss.saveInKeyring; onToggled: ss.saveInKeyring = checked }
            GLabel { text: "Save vault password in login keychain"; anchors.verticalCenter: parent.verticalCenter }
        }
        GLabel {
            width: parent.width
            text: "Stores your vault password in your OS login keychain so quick unlock is ready as soon as Latch launches. Turning this off deletes saved passwords from the keychain."
            wrapMode: Text.Wrap; elide: Text.ElideNone
            font.pixelSize: Theme.caption; color: Theme.fgSecondary
        }
        GButton {
            visible: ss.saveInKeyring
            flat: false
            height: 24
            text: "Forget Saved Keychain Passwords"
            tint: Theme.danger
            onClicked: win.api("forget_keyring_passwords", {}, () => win.toast.show("Cleared saved vault passwords from login keychain."))
        }
    }

    Row { spacing: 8; GSwitch { checked: ss.lockOnScreen; onToggled: ss.lockOnScreen = checked } GLabel { text: "Lock vault when screen locks"; anchors.verticalCenter: parent.verticalCenter } }
    Row { spacing: 8; GSwitch { checked: ss.lockOnSleep; onToggled: ss.lockOnSleep = checked } GLabel { text: "Lock vault when system suspends"; anchors.verticalCenter: parent.verticalCenter } }
    Row { spacing: 8; GSwitch { checked: ss.lockOnClose; onToggled: ss.lockOnClose = checked } GLabel { text: "Lock vault when window closes"; anchors.verticalCenter: parent.verticalCenter } }
    Row { spacing: 8; GSwitch { checked: ss.closeToTray; onToggled: ss.closeToTray = checked } GLabel { text: "Close window to system tray icon"; anchors.verticalCenter: parent.verticalCenter } }
    Row { spacing: 8; GSwitch { checked: ss.minimizeToTray; onToggled: ss.minimizeToTray = checked } GLabel { text: "Minimize window to system tray icon"; anchors.verticalCenter: parent.verticalCenter } }

    Rectangle {
        width: parent.width
        height: secLbl.implicitHeight + 16
        radius: Theme.radius
        color: Theme.field
        GLabel {
            id: secLbl
            anchors.fill: parent; anchors.margins: 8
            font.pixelSize: Theme.caption
            color: Theme.fgSecondary
            wrapMode: Text.Wrap; elide: Text.ElideNone
            text: "Security: KDBX 4.x (Argon2id 64 MiB + ChaCha20), zeroized secret memory, PR_SET_DUMPABLE=0, atomic 0600 saves, clipboard history exclusion (x-kde-passwordManagerHint=secret)."
        }
    }

    buttons: [
        PushButton { text: "Cancel"; onClicked: ss.close() },
        PushButton {
            text: "Save"
            primary: true
            onClicked: win.api("update_settings", {
                quick_unlock: ss.quickUnlock,
                save_password_in_keyring: ss.saveInKeyring,
                appearance: ss.appearance,
                auto_lock_secs: ss.autoLockMins * 60,
                clipboard_clear_secs: ss.clipClearSecs,
                lock_on_screen_lock: ss.lockOnScreen,
                lock_on_sleep: ss.lockOnSleep,
                close_to_tray: ss.closeToTray,
                lock_on_close: ss.lockOnClose,
                minimize_to_tray: ss.minimizeToTray
            }, () => { win.toast.show("Settings saved."); ss.close() })
        }
    ]
}
