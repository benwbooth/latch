import QtQuick
import QtQuick.Controls.Basic

// Create a brand-new KDBX 4.x vault (Argon2id + ChaCha20).
Sheet {
    id: cvs
    property var win
    property string vaultName: "Personal Vault"
    property string vaultPath: ""
    property string keyfilePath: ""
    property bool busy: false
    property string error: ""

    title: "Create New Vault"
    width: Math.min(parent ? parent.width - 40 : 500, Math.round(480 * Theme.pt))

    function openFresh() {
        vaultName = "Personal Vault"
        vaultPath = ""
        keyfilePath = ""
        pw1.text = ""
        pw2.text = ""
        error = ""
        busy = false
        open()
    }

    function create() {
        if (!vaultPath.trim()) { error = "Choose where to save the .kdbx file."; return }
        if (!pw1.text && !keyfilePath.trim()) { error = "Enter a master password (or select a keyfile)."; return }
        if (pw1.text !== pw2.text) { error = "Master passwords do not match."; return }
        busy = true
        error = ""
        win.api("create_vault", {
            name: vaultName.trim() || "Personal Vault",
            path: vaultPath.trim(),
            password: pw1.text,
            keyfile: keyfilePath.trim()
        }, () => {
            cvs.busy = false
            pw1.text = ""
            pw2.text = ""
            win.toast.show("Created KDBX 4 vault.")
            cvs.close()
        }, e => { cvs.busy = false; cvs.error = e })
    }

    Column {
        width: parent.width; spacing: 4
        GLabel { text: "Vault Name"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        GField { width: parent.width; text: cvs.vaultName; onTextChanged: cvs.vaultName = text }
    }

    Column {
        width: parent.width; spacing: 4
        GLabel { text: "Save Location (.kdbx)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        Row {
            width: parent.width; spacing: 6
            GField {
                width: parent.width - pickBtn.width - 6
                text: cvs.vaultPath
                onTextChanged: cvs.vaultPath = text
                placeholderText: "/home/you/Documents/Passwords.kdbx"
            }
            GButton {
                id: pickBtn
                flat: false; text: "Choose…"
                onClicked: Async.call(win.lt, k => win.lt.chooseFile(k, "Create KeePass Vault", true, true), r => {
                    if (r && r.ok && r.result && r.result.path) cvs.vaultPath = r.result.path
                })
            }
        }
    }

    Column {
        width: parent.width; spacing: 4
        GLabel { text: "Master Password"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        GField { id: pw1; width: parent.width; echoMode: TextInput.Password; placeholderText: "Strong master password" }
    }

    Column {
        width: parent.width; spacing: 4
        GLabel { text: "Confirm Master Password"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        GField { id: pw2; width: parent.width; echoMode: TextInput.Password; placeholderText: "Re-enter master password"; Keys.onReturnPressed: cvs.create() }
    }

    GLabel {
        visible: cvs.error !== ""
        width: parent.width
        text: cvs.error
        color: Theme.danger
        wrapMode: Text.Wrap; elide: Text.ElideNone
        font.pixelSize: Theme.small
    }

    buttons: [
        PushButton { text: "Cancel"; onClicked: cvs.close() },
        PushButton { text: cvs.busy ? "Creating…" : "Create Vault"; primary: true; enabled: !cvs.busy; onClicked: cvs.create() }
    ]
}
