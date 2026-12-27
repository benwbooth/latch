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
    // Latch's global shortcuts as the desktop assigned them ([{id, description, trigger}]).
    property var shortcuts: []
    property bool hearth: false

    title: "Global Hotkeys & Auto-Type"
    width: Math.min(parent ? parent.width - 40 : 560, Math.round(520 * Theme.pt))

    function openSheet() {
        error = ""
        seqDraft = win.settings.default_autotype_sequence || "{USERNAME}{TAB}{PASSWORD}{ENTER}"
        loadShortcuts()
        open()
    }

    function loadShortcuts() {
        win.api("global_shortcuts", {}, r => { shortcuts = r.shortcuts || []; hearth = r.hearth === true }, () => {})
    }

    // The desktop may change a key while the sheet is open (Hearth's settings).
    Timer { interval: 2000; repeat: true; running: ats.visible; onTriggered: ats.loadShortcuts() }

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
        GLabel { text: "Global Shortcuts"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        Repeater {
            model: ats.shortcuts
            delegate: Row {
                required property var modelData
                width: parent.width
                spacing: 8
                GLabel {
                    width: parent.width - keyLabel.width - 8
                    text: modelData.description.replace(/^Latch: /, "").replace(/^(.)/, c => c.toUpperCase())
                }
                GLabel {
                    id: keyLabel
                    text: modelData.trigger || "Not set"
                    color: modelData.trigger ? Theme.fg : Theme.fgTertiary
                    font.family: modelData.trigger ? Theme.mono : font.family
                }
            }
        }
        GLabel {
            width: parent.width
            font.pixelSize: Theme.caption
            color: Theme.fgTertiary
            wrapMode: Text.Wrap; elide: Text.ElideNone
            text: (ats.shortcuts.length === 0
                   ? "This desktop doesn't offer global shortcuts to apps. "
                   : "Each shortcut opens the picker with the best entry for the focused window already selected (the one you used there last, or one matching the page); press Enter to type it. ")
                  + (ats.hearth
                     ? "Assign keys in Hearth Settings › Keyboard Shortcuts › App shortcuts."
                     : "Assign keys in your desktop's keyboard shortcut settings, or bind keys to `latch --autotype`, `latch --type login|user|pass` and `latch --lock`.")
        }
        PushButton {
            visible: ats.hearth
            text: "Change Shortcuts…"
            tip: "Open Hearth Settings › Keyboard Shortcuts"
            onClicked: win.api("open_shortcut_settings", {}, r => {
                if (!r.opened) ats.error = "Hearth Settings could not be opened."
            }, e => { ats.error = e })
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
                default_autotype_sequence: ats.seqDraft
            }, () => { win.toast.show("Auto-Type settings saved."); ats.close() })
        }
    ]
}
