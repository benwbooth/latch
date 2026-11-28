import QtQuick
import QtQuick.Controls.Basic

// Auto-Type & Global Hotkeys Sheet (Linux xdg-desktop-portal RemoteDesktop +
// GlobalShortcuts, plus macOS/Windows native typing).
Sheet {
    id: ats
    property var win
    property bool busy: false
    property string error: ""
    property string seqDraft: ""
    property string hotkeyDraft: ""
    property string lockHotkeyDraft: ""

    title: "Global Hotkeys & Auto-Type"
    width: Math.min(parent ? parent.width - 40 : 560, Math.round(520 * Theme.pt))

    function openSheet() {
        error = ""
        seqDraft = win.settings.default_autotype_sequence || "{USERNAME}{TAB}{PASSWORD}{ENTER}"
        hotkeyDraft = win.settings.global_autotype_hotkey || "Super+P"
        lockHotkeyDraft = win.settings.global_lock_hotkey || "Super+K"
        open()
    }

    GLabel {
        width: parent.width
        wrapMode: Text.Wrap
        elide: Text.ElideNone
        color: Theme.fgSecondary
        font.pixelSize: Theme.small
        text: "Trigger Quick Auto-Type from anywhere to pick an entry and type its username & password directly into the active window. On Linux Wayland (arbor, Hyprland, KDE, GNOME), Latch uses the xdg-desktop-portal RemoteDesktop API with a one-time restore token."
    }

    // RemoteDesktop portal status card
    Rectangle {
        width: parent.width
        height: 54
        radius: Theme.radius
        color: Theme.field
        border.width: 1; border.color: Theme.separator
        Row {
            anchors.fill: parent
            anchors.leftMargin: 12; anchors.rightMargin: 10
            spacing: 10
            Rectangle {
                width: 10; height: 10; radius: 5
                anchors.verticalCenter: parent.verticalCenter
                color: win.portalAuthorized ? Theme.good : "#ff9f0a"
            }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - authBtn.width - 28
                GLabel {
                    font.bold: true
                    text: win.portalAuthorized ? "RemoteDesktop Portal Authorized" : "RemoteDesktop Permission Needed"
                }
                GLabel {
                    font.pixelSize: Theme.caption
                    color: Theme.fgSecondary
                    text: win.portalAuthorized ? "Restore token saved securely in ~/.cache/latch" : "Approve once to enable Wayland Auto-Type"
                }
            }
            GButton {
                id: authBtn
                flat: false
                anchors.verticalCenter: parent.verticalCenter
                text: ats.busy ? "Waiting…" : (win.portalAuthorized ? "Re-verify" : "Authorize…")
                enabled: !ats.busy
                onClicked: {
                    ats.busy = true; ats.error = ""
                    win.api("autotype_authorize", {}, () => {
                        ats.busy = false
                        win.toast.show("RemoteDesktop portal authorized.")
                    }, e => { ats.busy = false; ats.error = e })
                }
            }
        }
    }

    Column {
        width: parent.width; spacing: 4
        GLabel { text: "Default Auto-Type Sequence"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        GField {
            width: parent.width
            font.family: Theme.mono
            text: ats.seqDraft
            onTextChanged: ats.seqDraft = text
        }
        GLabel {
            width: parent.width
            font.pixelSize: Theme.caption
            color: Theme.fgTertiary
            wrapMode: Text.Wrap; elide: Text.ElideNone
            text: "Tokens: {USERNAME} {PASSWORD} {TOTP} {TAB} {ENTER} {SPACE} {CLEARFIELD} {DELAY 150} {S:FieldName}"
        }
    }

    Column {
        width: parent.width; spacing: 4
        GLabel { text: "Global Auto-Type Shortcut"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        GField {
            width: parent.width
            text: ats.hotkeyDraft
            onTextChanged: ats.hotkeyDraft = text
            placeholderText: "Super+P"
        }
        GLabel {
            width: parent.width
            font.pixelSize: Theme.caption
            color: Theme.fgTertiary
            wrapMode: Text.Wrap; elide: Text.ElideNone
            text: "Compositor bind (arbor / Hyprland): bind your key to `latch --autotype` and `latch --lock`."
        }
    }

    Column {
        width: parent.width; spacing: 4
        GLabel { text: "Global Lock Shortcut"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        GField {
            width: parent.width
            text: ats.lockHotkeyDraft
            onTextChanged: ats.lockHotkeyDraft = text
            placeholderText: "Super+K"
        }
    }

    GLabel {
        visible: ats.error !== ""
        width: parent.width
        text: ats.error
        color: Theme.danger
        wrapMode: Text.Wrap; elide: Text.ElideNone
        font.pixelSize: Theme.small
    }

    buttons: [
        PushButton { text: "Cancel"; onClicked: ats.close() },
        PushButton {
            text: "Save"
            primary: true
            onClicked: win.api("update_settings", {
                default_autotype_sequence: ats.seqDraft,
                global_autotype_hotkey: ats.hotkeyDraft,
                global_lock_hotkey: ats.lockHotkeyDraft
            }, () => { win.toast.show("Auto-Type settings saved."); ats.close() })
        }
    ]
}
