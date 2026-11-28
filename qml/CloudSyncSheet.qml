import QtQuick
import QtQuick.Controls.Basic

// Native Cloud Sync Sheet: integrates directly with Hearth Hub's Cloud Drives
// (`hearth-accounts` / `hearth-rclone`) and any configured rclone remote.
// Supports both linking an open vault AND pulling a remote `.kdbx` vault to open.
Sheet {
    id: cs
    property var win
    property bool pullMode: false
    property var remotes: []
    property bool rcloneAvailable: true
    property bool hearthAvailable: false
    property string selectedRemote: ""
    property string selectedDisplayName: ""
    property string remoteSubpath: ""
    property string remoteFilePath: "Vaults/Passwords.kdbx"
    property var remoteItems: []
    property bool loading: false
    property bool syncing: false
    property string error: ""
    property bool syncOnSave: true

    title: pullMode ? "Open Vault from Cloud" : "Cloud Sync (Hearth Hub · rclone)"
    width: Math.min(parent ? parent.width - 40 : 620, Math.round(580 * Theme.pt))

    function openManage() {
        pullMode = false
        error = ""
        if (win.cloudLink) {
            selectedRemote = win.cloudLink.remote || ""
            selectedDisplayName = win.cloudLink.display_name || win.cloudLink.remote || ""
            remoteFilePath = win.cloudLink.remote_path || "Vaults/Passwords.kdbx"
            syncOnSave = win.cloudLink.sync_on_save !== false
        } else {
            selectedRemote = ""
            selectedDisplayName = ""
            remoteFilePath = "Vaults/" + ((win.vaultName || "Passwords") + ".kdbx").replace(/\s+/g, "_")
            syncOnSave = true
        }
        remoteSubpath = ""
        remoteItems = []
        open()
        loadRemotes()
    }

    function openPullMode() {
        pullMode = true
        error = ""
        selectedRemote = ""
        remoteSubpath = ""
        remoteFilePath = ""
        remoteItems = []
        open()
        loadRemotes()
    }

    function loadRemotes() {
        loading = true
        win.api("rclone_remotes", {}, r => {
            cs.loading = false
            cs.rcloneAvailable = r.available !== false
            cs.hearthAvailable = r.hearthAvailable === true
            cs.remotes = r.remotes || []
            if (!cs.selectedRemote && cs.remotes.length > 0) {
                cs.pickRemote(cs.remotes[0])
            } else if (cs.selectedRemote) {
                const match = cs.remotes.find(x => x.name === cs.selectedRemote)
                if (match) cs.selectedDisplayName = match.display_name || match.name
                cs.browse(cs.selectedRemote, cs.remoteSubpath)
            }
        }, e => { cs.loading = false; cs.error = e })
    }

    function pickRemote(r) {
        selectedRemote = r.name
        selectedDisplayName = r.display_name || r.name
        remoteSubpath = ""
        browse(r.name, "")
    }

    function browse(remote, path) {
        if (!remote) return
        loading = true
        error = ""
        win.api("rclone_list", { remote: remote, path: path }, r => {
            cs.loading = false
            cs.remoteSubpath = path
            cs.remoteItems = r.items || []
        }, e => { cs.loading = false; cs.error = e })
    }

    function linkAndSync() {
        if (!selectedRemote) { error = "Pick a cloud drive first."; return }
        if (!remoteFilePath.trim()) { error = "Enter a remote .kdbx path."; return }
        syncing = true
        error = ""
        win.api("cloud_link", {
            remote: selectedRemote,
            display_name: selectedDisplayName || selectedRemote,
            remote_path: remoteFilePath.trim(),
            interval_secs: 300,
            sync_on_save: syncOnSave
        }, r => {
            cs.syncing = false
            win.toast.show(r.message || "Cloud sync enabled.")
            cs.close()
        }, e => { cs.syncing = false; cs.error = e })
    }

    function pullSelected() {
        if (!selectedRemote || !remoteFilePath.trim()) {
            error = "Choose a .kdbx file from the cloud folder list."
            return
        }
        syncing = true
        error = ""
        win.api("cloud_pull_vault", {
            remote: selectedRemote,
            display_name: selectedDisplayName || selectedRemote,
            remote_path: remoteFilePath.trim()
        }, r => {
            cs.syncing = false
            if (r && r.localPath) {
                win.toast.show("Downloaded cloud vault. Enter your master password to unlock.")
                cs.close()
                win.preselectVaultPath(r.localPath)
            }
        }, e => { cs.syncing = false; cs.error = e })
    }

    // Periodically refresh remotes while open in case user adds one in Hearth Settings.
    Timer {
        interval: 3500
        repeat: true
        running: cs.visible && !cs.syncing
        onTriggered: win.api("rclone_remotes", {}, r => {
            if (r && r.remotes && JSON.stringify(r.remotes) !== JSON.stringify(cs.remotes)) {
                cs.remotes = r.remotes
                if (!cs.selectedRemote && cs.remotes.length > 0) cs.pickRemote(cs.remotes[0])
            }
        }, () => {})
    }

    GLabel {
        width: parent.width
        wrapMode: Text.Wrap
        elide: Text.ElideNone
        color: Theme.fgSecondary
        font.pixelSize: Theme.small
        text: cs.pullMode
            ? "Pick a cloud drive from Hearth Hub (rclone) and select a .kdbx file. Latch downloads it locally and keeps it synced with entry-level KDBX merging."
            : "Your encrypted .kdbx vault syncs directly through Hearth Hub's rclone cloud drives (Google Drive, OneDrive, Dropbox, S3, SFTP, WebDAV…). Conflicts merge cleanly at the entry level."
    }

    // Hearth Cloud Drives bar
    Row {
        width: parent.width
        spacing: 8
        GButton {
            flat: false
            iconName: "list-add"
            text: cs.hearthAvailable ? "Add Cloud Drive in Hearth…" : "Refresh rclone Remotes"
            tip: cs.hearthAvailable ? "Opens Hearth Settings › Accounts › Cloud Drives" : "Re-scan rclone.conf remotes"
            onClicked: {
                if (cs.hearthAvailable) {
                    win.api("hearth_open_cloud_drives", { add: true }, () => {})
                } else {
                    cs.loadRemotes()
                }
            }
        }
        GButton {
            visible: cs.hearthAvailable
            flat: false
            iconName: "preferences-system"
            text: "Manage in Hearth"
            onClicked: win.api("hearth_open_cloud_drives", { add: false }, () => {})
        }
        GButton {
            visible: !cs.pullMode && !!win.cloudLink
            flat: false
            iconName: "view-refresh"
            text: "Sync Now"
            enabled: !cs.syncing
            onClicked: win.syncNow()
        }
    }

    // Remote picker list
    Column {
        width: parent.width
        spacing: 5
        GLabel { text: "Cloud Drives (Hearth Google Drive & rclone)"; font.pixelSize: Theme.small; font.bold: true; color: Theme.fgSecondary }
        Rectangle {
            width: parent.width
            height: cs.remotes.length === 0 ? 54 : Math.min(116, cs.remotes.length * 36 + 8)
            radius: Theme.radius
            color: Theme.field
            border.width: 1; border.color: Theme.separator

            GLabel {
                visible: cs.remotes.length === 0
                anchors.centerIn: parent
                color: Theme.fgSecondary
                font.pixelSize: Theme.small
                text: cs.rcloneAvailable
                    ? "No cloud drives found yet. Add Google Drive or an rclone drive in Hearth Settings › Accounts."
                    : "rclone is not installed on PATH."
            }

            ListView {
                visible: cs.remotes.length > 0
                anchors.fill: parent
                anchors.margins: 4
                clip: true
                spacing: 2
                model: cs.remotes
                delegate: Rectangle {
                    required property var modelData
                    width: parent.width
                    height: 32
                    radius: 6
                    readonly property bool sel: cs.selectedRemote === modelData.name
                    color: sel ? Theme.accent : rma.containsMouse ? Theme.hover : "transparent"
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 8; anchors.rightMargin: 8
                        spacing: 8
                        GIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            size: 15
                            name: Theme.glyph(modelData.backend === "hearth-google" ? "folder-gdrive|folder-cloud" : "folder-cloud")
                            tint: sel ? Theme.accentText : Theme.fgSecondary
                        }
                        GLabel {
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.display_name || modelData.name
                            font.bold: sel
                            color: sel ? Theme.accentText : Theme.fg
                        }
                        GLabel {
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.summary || modelData.type
                            font.pixelSize: Theme.caption
                            color: sel ? Qt.rgba(1, 1, 1, 0.78) : Theme.fgTertiary
                        }
                    }
                    MouseArea {
                        id: rma
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: cs.pickRemote(modelData)
                    }
                }
            }
        }
    }

    // Remote browser (folders + .kdbx files)
    Column {
        visible: cs.selectedRemote !== ""
        width: parent.width
        spacing: 5
        Row {
            width: parent.width
            spacing: 6
            GLabel {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - upBtn.width - 6
                font.pixelSize: Theme.small
                color: Theme.fgSecondary
                text: (cs.selectedDisplayName || cs.selectedRemote) + " / " + cs.remoteSubpath
            }
            GButton {
                id: upBtn
                visible: cs.remoteSubpath !== ""
                flat: false; height: 22; text: "↑ Up"
                onClicked: {
                    const parts = cs.remoteSubpath.split("/").filter(Boolean)
                    parts.pop()
                    cs.browse(cs.selectedRemote, parts.join("/"))
                }
            }
        }
        Rectangle {
            width: parent.width
            height: Math.round(140 * Theme.pt)
            radius: Theme.radius
            color: Theme.field
            border.width: 1; border.color: Theme.separator

            BusyDots { anchors.centerIn: parent; running: cs.loading }
            GLabel {
                visible: !cs.loading && cs.remoteItems.length === 0
                anchors.centerIn: parent
                color: Theme.fgTertiary
                font.pixelSize: Theme.small
                text: "No folders or .kdbx files in this directory."
            }
            ListView {
                visible: !cs.loading && cs.remoteItems.length > 0
                anchors.fill: parent
                anchors.margins: 4
                clip: true
                spacing: 2
                ScrollBar.vertical: GScrollBar {}
                model: cs.remoteItems
                delegate: Rectangle {
                    required property var modelData
                    width: parent.width
                    height: 28
                    radius: 6
                    readonly property bool sel: !modelData.is_dir && cs.remoteFilePath === modelData.path
                    color: sel ? Theme.accent : ima.containsMouse ? Theme.hover : "transparent"
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 8; anchors.rightMargin: 8
                        spacing: 8
                        GIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            size: 14
                            name: Theme.glyph(modelData.is_dir ? "folder" : "document-encrypted|dialog-password")
                            tint: sel ? Theme.accentText : Theme.fgSecondary
                        }
                        GLabel {
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.name
                            color: sel ? Theme.accentText : Theme.fg
                        }
                    }
                    MouseArea {
                        id: ima
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (modelData.is_dir) cs.browse(cs.selectedRemote, modelData.path)
                            else cs.remoteFilePath = modelData.path
                        }
                    }
                }
            }
        }
    }

    // Remote file path field
    Column {
        visible: cs.selectedRemote !== ""
        width: parent.width
        spacing: 4
        GLabel { text: "Remote Vault Path"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        GField {
            width: parent.width
            text: cs.remoteFilePath
            onTextChanged: cs.remoteFilePath = text
            placeholderText: "Vaults/Passwords.kdbx"
        }
    }

    Row {
        visible: !cs.pullMode && cs.selectedRemote !== ""
        spacing: 8
        GSwitch { checked: cs.syncOnSave; onToggled: cs.syncOnSave = checked }
        GLabel { text: "Automatically sync to cloud after every save"; anchors.verticalCenter: parent.verticalCenter }
    }

    GLabel {
        visible: cs.error !== ""
        width: parent.width
        text: cs.error
        color: Theme.danger
        wrapMode: Text.Wrap
        elide: Text.ElideNone
        font.pixelSize: Theme.small
    }

    buttons: [
        PushButton {
            visible: !cs.pullMode && !!win.cloudLink
            destructive: true
            text: "Unlink Cloud"
            onClicked: win.api("cloud_unlink", {}, () => { win.toast.show("Cloud sync unlinked."); cs.close() })
        },
        PushButton { text: "Cancel"; onClicked: cs.close() },
        PushButton {
            text: cs.syncing ? "Syncing…" : (cs.pullMode ? "Download & Open" : "Link & Sync Now")
            primary: true
            enabled: !cs.syncing && cs.selectedRemote !== "" && cs.remoteFilePath.trim() !== ""
            onClicked: cs.pullMode ? cs.pullSelected() : cs.linkAndSync()
        }
    ]
}
