import QtQuick
import QtQuick.Controls.Basic

Sheet {
    id: ngs
    property var win
    title: "New Group"

    function openFresh() {
        nameField.text = ""
        open()
        Qt.callLater(() => nameField.forceActiveFocus())
    }

    function submit() {
        const n = nameField.text.trim()
        if (!n) return
        win.api("create_group", { name: n }, () => {
            win.toast.show("Created group \"" + n + "\".")
            ngs.close()
        })
    }

    GField {
        id: nameField
        width: parent.width
        placeholderText: "e.g. Work, Finance, Servers"
        Keys.onReturnPressed: ngs.submit()
    }

    buttons: [
        PushButton { text: "Cancel"; onClicked: ngs.close() },
        PushButton { text: "Create"; primary: true; onClicked: ngs.submit() }
    ]
}
