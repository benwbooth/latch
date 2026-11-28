import QtQuick
import QtQuick.Controls.Basic

// Browser Integration Sheet: install native messaging manifests for Latch
// Browser and KeePassXC-Browser, and manage paired browser associations.
Sheet {
    id: bs
    property var win
    property var browsers: []
    property string proxyPath: ""
    property string socketPath: ""

    title: "Browser Integration"
    width: Math.min(parent ? parent.width - 40 : 600, Math.round(560 * Theme.pt))

    function openSheet() {
        open()
        refresh()
    }

    function refresh() {
        win.api("browser_status", {}, r => {
            bs.browsers = r.browsers || []
            bs.proxyPath = r.proxyPath || ""
            bs.socketPath = r.socketPath || ""
        })
    }

    GLabel {
        width: parent.width
        wrapMode: Text.Wrap
        elide: Text.ElideNone
        color: Theme.fgSecondary
        font.pixelSize: Theme.small
        text: "Latch speaks the encrypted KeePassXC-Browser NaCl (X25519 + XSalsa20-Poly1305) protocol. Enable your browsers below to install the Native Messaging manifest for both Latch Browser (bundled in extension/) and KeePassXC-Browser."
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
                height: 36
                radius: Theme.radius
                color: Theme.field
                Row {
                    anchors.fill: parent
                    anchors.leftMargin: 10; anchors.rightMargin: 10
                    spacing: 10
                    GLabel {
                        width: parent.width - 210
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.name + (modelData.detected ? "" : " (not found)")
                        color: modelData.detected ? Theme.fg : Theme.fgTertiary
                    }
                    Row {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 6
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
                        spacing: 6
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
            text: "No browsers paired with this vault yet. Click \"Pair with Latch\" in the Latch Browser extension."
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
        text: "Proxy: " + bs.proxyPath
    }

    buttons: [
        PushButton { text: "Done"; primary: true; onClicked: bs.close() }
    ]
}
