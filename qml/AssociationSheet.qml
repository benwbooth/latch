import QtQuick
import QtQuick.Controls.Basic

// Security confirmation sheet when a browser extension requests pairing
// (`associate` action in KeePassXC-Browser protocol).
Sheet {
    id: as_
    property var win
    property string token: ""
    property string fingerprint: ""

    title: "Pair Browser Extension?"
    message: "A browser extension is requesting access to query credentials from your unlocked Latch vault."
    closePolicy: Popup.NoAutoClose

    function prompt(req) {
        token = req.token || ""
        fingerprint = req.fingerprint || ""
        labelField.text = "My Browser"
        open()
        Qt.callLater(() => labelField.forceActiveFocus())
    }

    function reply(approved) {
        win.api("browser_confirm_reply", {
            token: token,
            approved: approved,
            label: labelField.text.trim() || "Browser"
        }, () => {})
        close()
    }

    Rectangle {
        width: parent.width
        height: 36
        radius: Theme.radius
        color: Theme.field
        GLabel {
            anchors.centerIn: parent
            font.family: Theme.mono
            font.pixelSize: Theme.small
            color: Theme.fgSecondary
            text: "Public Key ID: " + as_.fingerprint + "…"
        }
    }

    Column {
        width: parent.width; spacing: 4
        GLabel { text: "Connection Name"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        GField { id: labelField; width: parent.width; placeholderText: "e.g. Firefox Work, Brave Personal"; Keys.onReturnPressed: as_.reply(true) }
    }

    buttons: [
        PushButton { text: "Deny"; destructive: true; onClicked: as_.reply(false) },
        PushButton { text: "Allow Pairing"; primary: true; onClicked: as_.reply(true) }
    ]
}
