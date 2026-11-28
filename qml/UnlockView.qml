import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Unlock / Open / Create Vault view (shown when locked).
Item {
    id: uv
    property var win
    property string vaultPath: ""
    property string keyfilePath: ""
    property bool busy: false
    property string error: ""
    property bool showPass: false
    property bool passwordMode: false
    property bool rememberInKeyring: win.settings.save_password_in_keyring === true
    readonly property bool compactUnlock: quickUnlockReady && !passwordMode
    readonly property bool quickUnlockReady: !!win.stateObj.quickUnlockPath && win.stateObj.quickUnlockPath === vaultPath.trim()

    readonly property var recents: (win.settings.recent_vaults || [])

    function selectRecent(r) {
        vaultPath = r.path || ""
        keyfilePath = r.keyfile || ""
        error = ""
        if (!compactUnlock) pwField.forceActiveFocus()
    }

    onVaultPathChanged: { passwordMode = false; error = ""; pwField.text = "" }
    onQuickUnlockReadyChanged: passwordMode = false

    function quickUnlock() {
        if (busy || !quickUnlockReady) return
        busy = true
        error = ""
        win.api("quick_unlock", { path: vaultPath.trim() }, () => {
            uv.busy = false
            uv.error = ""
            pwField.text = ""
        }, err => {
            uv.busy = false
            console.warn("Quick unlock failed:", err)
            uv.error = err && err.indexOf("not registered") >= 0
                ? "Quick unlock is not set up on this system yet. Enter your password to continue."
                : "Could not authenticate. Try again or enter your password."
        })
    }

    function unlock() {
        if (busy) return
        if (compactUnlock) { quickUnlock(); return }
        if (!vaultPath.trim()) {
            error = "Choose a .kdbx vault file first."
            return
        }
        if (!pwField.text && !keyfilePath.trim()) {
            error = "Enter your master password to unlock this vault for the first time in this session."
            pwField.forceActiveFocus()
            return
        }
        busy = true
        error = ""
        win.api("open_vault", {
            path: vaultPath.trim(),
            password: pwField.text,
            keyfile: keyfilePath.trim(),
            save_in_keyring: uv.rememberInKeyring
        }, () => {
            uv.busy = false
            pwField.text = ""
            uv.error = ""
        }, err => {
            uv.busy = false
            uv.error = err || "Could not unlock vault."
            pwField.selectAll()
            pwField.forceActiveFocus()
        })
    }

    Component.onCompleted: {
        const cliOpen = win.lt.env("LATCH_OPEN_VAULT")
        if (cliOpen) vaultPath = cliOpen
        else if (recents.length > 0) selectRecent(recents[0])
    }

    Connections {
        target: win
        function onSettingsChanged() {
            if (!uv.vaultPath && uv.recents.length > 0) uv.selectRecent(uv.recents[0])
        }
    }

    Flickable {
        id: scroll
        anchors.fill: parent
        contentWidth: width
        contentHeight: Math.max(height, unlockCard.height + 48)
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        GlassPanel {
            id: unlockCard
            x: (scroll.width - width) / 2
            y: Math.max(24, (scroll.height - height) / 2)
            width: Math.min(parent.width - 48, Math.round(480 * Theme.pt))
            height: cardCol.implicitHeight + 48
            radius: Theme.windowRadius
            tint: Theme.glass

            Column {
                id: cardCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 24
                spacing: 14

                // Header
                Row {
                    spacing: 14
                    anchors.horizontalCenter: parent.horizontalCenter
                    Rectangle {
                        width: 48; height: 48; radius: 13
                        gradient: Gradient {
                            GradientStop { position: 0.0; color: "#2c7bf6" }
                            GradientStop { position: 1.0; color: "#1546a3" }
                        }
                        GIcon {
                            anchors.centerIn: parent
                            name: Theme.glyph("object-locked|dialog-password")
                            tint: "#ffffff"
                            size: 24
                        }
                    }
                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 2
                        GLabel { text: uv.compactUnlock ? "Unlock " + ((uv.recents.find(r => r.path === uv.vaultPath) || {}).name || "Vault") : "Latch"; font.pixelSize: Theme.large; font.bold: true }
                        GLabel { text: uv.compactUnlock ? uv.vaultPath : "KeePass-compatible vault with native cloud sync"; color: Theme.fgSecondary; font.pixelSize: Theme.small; width: Math.min(360, unlockCard.width - 140); elide: Text.ElideMiddle }
                    }
                }

                // Recent vaults pills
                Column {
                    width: parent.width
                    spacing: 6
                    visible: !uv.compactUnlock && uv.recents.length > 0
                    GLabel { text: "Recent Vaults"; font.pixelSize: Theme.small; font.bold: true; color: Theme.fgSecondary }
                    Column {
                        width: parent.width
                        spacing: 4
                        Repeater {
                            model: uv.recents.slice(0, 4)
                            delegate: Rectangle {
                                required property var modelData
                                width: parent.width
                                height: Math.round(34 * Theme.pt)
                                radius: Theme.radius
                                readonly property bool active: uv.vaultPath === modelData.path
                                color: active ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.16)
                                     : rm.containsMouse ? Theme.hover : Theme.field
                                border.width: active ? 1 : 0
                                border.color: Theme.accent
                                Row {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10; anchors.rightMargin: 10
                                    spacing: 8
                                    GIcon {
                                        anchors.verticalCenter: parent.verticalCenter
                                        size: 15
                                        name: Theme.glyph("document-encrypted|dialog-password")
                                        tint: active ? Theme.accent : Theme.fgSecondary
                                    }
                                    Column {
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: parent.width - 28
                                        GLabel { text: modelData.name || "Vault"; font.bold: active; width: parent.width }
                                        GLabel { text: modelData.path || ""; font.pixelSize: Theme.caption; color: Theme.fgSecondary; width: parent.width }
                                    }
                                }
                                MouseArea {
                                    id: rm
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: uv.selectRecent(modelData)
                                }
                            }
                        }
                    }
                }

                // Vault file path
                Column {
                    width: parent.width
                    spacing: 5
                    visible: !uv.compactUnlock
                    GLabel { text: "Vault File (.kdbx)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    Row {
                        width: parent.width
                        spacing: 6
                        GField {
                            id: pathField
                            width: parent.width - browseBtn.width - 6
                            text: uv.vaultPath
                            onTextChanged: uv.vaultPath = text
                            placeholderText: "/path/to/Passwords.kdbx"
                            iconName: "folder"
                            clearable: true
                        }
                        GButton {
                            id: browseBtn
                            flat: false
                            text: "Browse…"
                            tip: "Open an existing .kdbx KeePass database"
                            onClicked: Async.call(win.lt, k => win.lt.chooseFile(k, "Open KeePass Vault", false, true), r => {
                                if (r && r.ok && r.result && r.result.path) uv.vaultPath = r.result.path
                            })
                        }
                    }
                }

                GLabel {
                    width: parent.width
                    visible: win.settings.quick_unlock === true && !uv.quickUnlockReady
                    text: "Unlock once with your master password or keyfile to enable quick unlock for this session."
                    wrapMode: Text.Wrap; elide: Text.ElideNone
                    font.pixelSize: Theme.small; color: Theme.fgSecondary
                }

                // Master password
                Column {
                    width: parent.width
                    spacing: 5
                    visible: !uv.compactUnlock
                    GLabel { text: "Master Password"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    Row {
                        width: parent.width
                        spacing: 6
                        GField {
                            id: pwField
                            width: parent.width - eyeBtn.width - 6
                            echoMode: uv.showPass ? TextInput.Normal : TextInput.Password
                            placeholderText: "Enter master password"
                            iconName: "object-locked|changes-prevent"
                            enabled: !uv.busy
                            Keys.onReturnPressed: uv.unlock()
                        }
                        GButton {
                            id: eyeBtn
                            flat: false
                            iconName: uv.showPass ? "view-hidden|password-show-off" : "view-visible|password-show-on"
                            tip: uv.showPass ? "Hide password" : "Show password"
                            onClicked: uv.showPass = !uv.showPass
                        }
                    }
                }

                // Optional Keyfile
                Column {
                    width: parent.width
                    spacing: 5
                    visible: !uv.compactUnlock
                    GLabel { text: "Key File (optional)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    Row {
                        width: parent.width
                        spacing: 6
                        GField {
                            width: parent.width - kfBtn.width - 6
                            text: uv.keyfilePath
                            onTextChanged: uv.keyfilePath = text
                            placeholderText: "None (optional .keyx / keyfile)"
                            iconName: "dialog-scripts|application-pgp-keys"
                            clearable: true
                        }
                        GButton {
                            id: kfBtn
                            flat: false
                            text: "Pick…"
                            tip: "Attach a KeePass keyfile"
                            onClicked: Async.call(win.lt, k => win.lt.chooseFile(k, "Select Key File", false, false), r => {
                                if (r && r.ok && r.result && r.result.path) uv.keyfilePath = r.result.path
                            })
                        }
                    }
                }

                Row {
                    visible: !uv.compactUnlock && win.stateObj.keyringSupported === true
                    spacing: 8
                    GSwitch {
                        checked: uv.rememberInKeyring
                        onToggled: uv.rememberInKeyring = checked
                    }
                    GLabel {
                        text: "Save password in login keychain"
                        font.pixelSize: Theme.small
                        color: Theme.fgSecondary
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                // Error line
                GLabel {
                    visible: uv.error !== ""
                    width: parent.width
                    text: uv.error
                    color: Theme.danger
                    wrapMode: Text.Wrap
                    elide: Text.ElideNone
                    font.pixelSize: Theme.small
                }

                // Unlock action
                Row {
                    width: parent.width
                    spacing: 8
                    PushButton {
                        text: uv.busy ? "Unlocking…" : "Unlock"
                        primary: true
                        focus: uv.compactUnlock
                        enabled: !uv.busy && uv.vaultPath.trim() !== "" && (uv.compactUnlock || pwField.text.length > 0 || uv.keyfilePath.trim() !== "")
                        width: parent.width
                        onClicked: uv.unlock()
                    }
                }

                GButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: !uv.compactUnlock && win.settings.save_password_in_keyring === true && win.stateObj.keyringSupported === true && uv.vaultPath.trim() !== ""
                    enabled: !uv.busy
                    iconName: "dialog-password|object-unlocked"
                    text: "Unlock from Login Keychain"
                    flat: true
                    onClicked: {
                        uv.busy = true
                        uv.error = ""
                        win.api("unlock_from_keyring", {
                            path: uv.vaultPath.trim(),
                            keyfile: uv.keyfilePath.trim()
                        }, () => {
                            uv.busy = false
                            pwField.text = ""
                        }, err => {
                            uv.busy = false
                            uv.error = err || "Could not unlock from login keychain."
                        })
                    }
                }

                GButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: uv.quickUnlockReady
                    enabled: !uv.busy
                    text: uv.passwordMode ? "Use Quick Unlock" : "Enter Password"
                    flat: true
                    onClicked: {
                        uv.passwordMode = !uv.passwordMode
                        uv.error = ""
                        if (uv.passwordMode) pwField.forceActiveFocus()
                    }
                }

                Rectangle { visible: !uv.compactUnlock; width: parent.width; height: 1; color: Theme.separator }

                // Secondary actions: Create New, Open from Cloud (Hearth/rclone), Sample
                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 8
                    visible: !uv.compactUnlock
                    GButton {
                        flat: false
                        iconName: "document-new"
                        text: "New Vault…"
                        tip: "Create a new KDBX 4 (Argon2id + ChaCha20) vault"
                        onClicked: win.createVaultSheet.openFresh()
                    }
                    GButton {
                        flat: false
                        iconName: "folder-cloud"
                        text: "Open from Cloud…"
                        tip: "Download & sync an existing vault from Hearth Cloud Drives / rclone"
                        onClicked: win.cloudSyncSheet.openPullMode()
                    }
                    GButton {
                        flat: true
                        text: "Try Sample"
                        tip: "Preview Latch with realistic sample entries"
                        onClicked: win.api("open_sample", {}, () => {})
                    }
                }
            }
        }
    }
}
