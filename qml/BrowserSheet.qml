import QtQuick
import QtQuick.Controls.Basic

// Browser Integration Sheet: install Latch Browser extension, toggle native
// messaging manifests per browser, and manage paired vault associations.
Sheet {
    id: bs
    property var win
    property var browsers: []
    property string proxyPath: ""
    property string socketPath: ""
    property string extensionPath: ""
    property string installHint: ""

    title: "Browser Integration"
    width: Math.min(parent ? parent.width - 40 : 640, Math.round(580 * Theme.pt))

    function openSheet() {
        installHint = ""
        open()
        refresh()
    }

    function refresh() {
        win.api("browser_status", {}, r => {
            bs.browsers = r.browsers || []
            bs.proxyPath = r.proxyPath || ""
            bs.socketPath = r.socketPath || ""
            bs.extensionPath = r.extensionPath || ""
        })
    }

    function installExtension(browserId) {
        win.api("browser_install_extension", { browser: browserId, kind: "latch" }, r => {
            bs.browsers = r.browsers || bs.browsers
            if (r.extension_path) {
                win.lt.copySecret(r.extension_path, false)
            }
            bs.installHint = r.instructions || ""
            win.toast.show(r.instructions || "Opened Latch Browser install guide.")
        })
    }

    Row {
        width: parent.width
        spacing: 10
        GLabel {
            width: parent.width - (openFolderBtn.visible ? openFolderBtn.width + 10 : 0)
            anchors.verticalCenter: parent.verticalCenter
            wrapMode: Text.Wrap
            elide: Text.ElideNone
            color: Theme.fgSecondary
            font.pixelSize: Theme.small
            text: "Click Install next to a browser to enable Latch’s native host, copy the extension path, and open the setup guide in that browser."
        }
        GButton {
            id: openFolderBtn
            flat: false
            visible: bs.extensionPath !== ""
            anchors.verticalCenter: parent.verticalCenter
            iconName: "folder-open"
            text: "Extension Folder"
            onClicked: win.lt.openUrl("file://" + bs.extensionPath)
        }
    }

    Rectangle {
        visible: bs.installHint !== ""
        width: parent.width
        height: hintLbl.implicitHeight + 16
        radius: Theme.radius
        color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.12)
        border.width: 1
        border.color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.3)
        GLabel {
            id: hintLbl
            x: 10; y: 8
            width: parent.width - 20
            wrapMode: Text.Wrap
            elide: Text.ElideNone
            font.pixelSize: Theme.small
            color: Theme.accent
            text: bs.installHint
        }
    }

    // Detected Browsers list
    Column {
        width: parent.width
        spacing: 6
        GLabel { text: "Browsers"; font.pixelSize: Theme.small; font.bold: true; color: Theme.fgSecondary }
        Repeater {
            model: bs.browsers
            delegate: Rectangle {
                required property var modelData
                width: parent.width
                height: 38
                radius: Theme.radius
                color: Theme.field
                Row {
                    anchors.fill: parent
                    anchors.leftMargin: 10; anchors.rightMargin: 8
                    spacing: 8
                    GLabel {
                        width: parent.width - 270
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.name + (modelData.detected ? "" : " (not found)")
                        color: modelData.detected ? Theme.fg : Theme.fgTertiary
                        elide: Text.ElideRight
                    }
                    GButton {
                        flat: false
                        height: 24
                        anchors.verticalCenter: parent.verticalCenter
                        text: "Install"
                        tip: "Install Latch native host and open setup guide in " + modelData.name
                        onClicked: bs.installExtension(modelData.id)
                    }
                    Row {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 5
                        GSwitch {
                            checked: modelData.installed === true
                            onToggled: win.api("browser_install", {
                                browser: modelData.id,
                                latch: checked,
                                keepassxc_compat: modelData.keepassxc_compat_installed === true
                            }, r => { bs.browsers = r.browsers || []; win.toast.show("Updated " + modelData.name + " manifest.") })
                        }
                        GLabel { text: "Latch"; font.pixelSize: Theme.small; anchors.verticalCenter: parent.verticalCenter }
                    }
                    Row {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 5
                        GSwitch {
                            checked: modelData.keepassxc_compat_installed === true
                            onToggled: win.api("browser_install", {
                                browser: modelData.id,
                                latch: modelData.installed === true,
                                keepassxc_compat: checked
                            }, r => { bs.browsers = r.browsers || []; win.toast.show("Updated KeePassXC compat for " + modelData.name + ".") })
                        }
                        GLabel { text: "KPXC"; font.pixelSize: Theme.small; anchors.verticalCenter: parent.verticalCenter }
                    }
                }
            }
        }
    }

    // Paired browser associations saved in vault
    Column {
        visible: win.unlocked
        width: parent.width
        spacing: 6
        GLabel { text: "Paired Browsers (" + (win.associations || []).length + ")"; font.pixelSize: Theme.small; font.bold: true; color: Theme.fgSecondary }
        GLabel {
            visible: (win.associations || []).length === 0
            text: "No browsers paired with this vault yet. Click “Pair with Latch” in the Latch Browser popup."
            font.pixelSize: Theme.small
            color: Theme.fgTertiary
            wrapMode: Text.Wrap
            elide: Text.ElideNone
            width: parent.width
        }
        Repeater {
            model: win.associations || []
            delegate: Rectangle {
                required property var modelData
                width: parent.width
                height: 32
                radius: Theme.radius
                color: Theme.field
                Row {
                    anchors.fill: parent
                    anchors.leftMargin: 10; anchors.rightMargin: 8
                    GLabel {
                        width: parent.width - 70
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.id + " · " + (modelData.key || "").slice(0, 14) + "…"
                    }
                    GButton {
                        flat: false; height: 22; text: "Revoke"; tint: Theme.danger
                        anchors.verticalCenter: parent.verticalCenter
                        onClicked: win.api("browser_revoke", { id: modelData.id }, () => win.toast.show("Revoked " + modelData.id + "."))
                    }
                }
            }
        }
    }

    GLabel {
        width: parent.width
        font.pixelSize: Theme.caption
        font.family: Theme.mono
        color: Theme.fgTertiary
        elide: Text.ElideMiddle
        text: "Proxy: " + bs.proxyPath
    }

    buttons: [
        PushButton { text: "Done"; primary: true; onClicked: bs.close() }
    ]
}
