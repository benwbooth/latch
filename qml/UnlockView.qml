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
    property bool rememberForSession: false
    readonly property bool quickUnlockReady: !!win.stateObj.quickUnlockPath && win.stateObj.quickUnlockPath === vaultPath.trim()

    readonly property var recents: (win.settings.recent_vaults || [])

    function selectRecent(r) {
        vaultPath = r.path || ""
        keyfilePath = r.keyfile || ""
        error = ""
        pwField.forceActiveFocus()
    }

    function quickUnlock(method) {
        if (busy || !quickUnlockReady) return
        busy = true
        error = method === "fingerprint" ? "Touch your fingerprint reader…" : "Complete system authentication…"
        win.api("quick_unlock", { path: vaultPath.trim(), method: method }, () => {
            uv.busy = false
            uv.error = ""
            pwField.text = ""
        }, err => {
            uv.busy = false
            uv.error = err || "Authentication failed."
        })
    }

    function unlock() {
        if (busy) return
        if (!vaultPath.trim()) {
            error = "Choose a .kdbx vault file first."
            return
        }
        busy = true
        error = ""
        win.api("open_vault", {
            path: vaultPath.trim(),
            password: pwField.text,
            keyfile: keyfilePath.trim(),
            remember_for_session: rememberForSession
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
                        GLabel { text: "Latch"; font.pixelSize: Theme.large; font.bold: true }
                        GLabel { text: "KeePass-compatible vault with native cloud sync"; color: Theme.fgSecondary; font.pixelSize: Theme.small }
                    }
                }

                // Recent vaults pills
                Column {
                    width: parent.width
                    spacing: 6
                    visible: uv.recents.length > 0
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

                // Master password
                Column {
                    width: parent.width
                    spacing: 5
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

                Column {
                    width: parent.width
                    spacing: 6
                    visible: win.stateObj.systemAuthSupported === true
                    Row {
                        spacing: 8
                        GSwitch { checked: uv.rememberForSession; enabled: !uv.busy; onToggled: uv.rememberForSession = checked }
                        GLabel { text: "Enable quick unlock for this session"; anchors.verticalCenter: parent.verticalCenter }
                    }
                    GLabel {
                        width: parent.width
                        text: "Keeps master credentials in memory until Latch exits or another vault is opened. After locking, use fingerprint or system authentication."
                        wrapMode: Text.Wrap; elide: Text.ElideNone
                        font.pixelSize: Theme.caption; color: Theme.fgSecondary
                    }
                }

                Row {
                    width: parent.width
                    spacing: 8
                    visible: uv.quickUnlockReady
                    GButton {
                        text: "Fingerprint"
                        enabled: !uv.busy
                        onClicked: uv.quickUnlock("fingerprint")
                    }
                    GButton {
                        text: "System Authentication"
                        enabled: !uv.busy
                        onClicked: uv.quickUnlock("polkit")
                    }
                }

                // Unlock action
                Row {
                    width: parent.width
                    spacing: 8
                    PushButton {
                        text: uv.busy ? "Unlocking…" : "Unlock Vault"
                        primary: true
                        enabled: !uv.busy && uv.vaultPath.trim() !== ""
                        width: parent.width
                        onClicked: uv.unlock()
                    }
                }

                GButton {
                    visible: uv.quickUnlockReady
                    enabled: !uv.busy
                    text: "Forget Quick Unlock"
                    onClicked: win.api("forget_quick_unlock", {}, () => { uv.rememberForSession = false })
                }

                Rectangle { width: parent.width; height: 1; color: Theme.separator }

                // Secondary actions: Create New, Open from Cloud (Hearth/rclone), Sample
                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 8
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
