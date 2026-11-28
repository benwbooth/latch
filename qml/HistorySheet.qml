import QtQuick
import QtQuick.Controls.Basic

Popup {
    id: history
    property var win
    property var entry: null
    property int selectedVersion: 0
    property var revealed: ({})
    readonly property var versions: entry ? (entry.history || []).slice().reverse() : []
    readonly property var version: versions[selectedVersion] || ({})
    readonly property var fields: (version.fields || []).concat(version.metadata || [])
    Connections {
        target: history.win
        function onUnlockedChanged() { if (!history.win.unlocked) history.close() }
    }
    parent: Overlay.overlay
    modal: true
    focus: true
    width: Math.min(parent ? parent.width - 40 : 1000, 1100)
    height: Math.min(parent ? parent.height - 40 : 760, 850)
    anchors.centerIn: Overlay.overlay
    padding: 20
    closePolicy: Popup.CloseOnEscape
    background: GlassPanel { tint: Theme.glassMenu; radius: Theme.windowRadius }
    onSelectedVersionChanged: { revealed = ({}); details.contentY = 0 }
    onClosed: { entry = null; revealed = ({}) }

    function openEntry(value) {
        entry = value
        selectedVersion = 0
        revealed = ({})
        open()
    }

    contentItem: Rectangle {
        color: Theme.window
        Column {
            id: heading
            width: parent.width
            spacing: 4
            GLabel { width: parent.width; text: "Version History — " + (history.entry ? history.entry.title : ""); font.pixelSize: Theme.large; font.bold: true; wrapMode: Text.Wrap; elide: Text.ElideNone }
            GLabel { text: "Select a saved version to inspect every field."; color: Theme.fgSecondary }
        }
        Item {
            id: body
            anchors.top: heading.bottom; anchors.topMargin: 16
            anchors.left: parent.left; anchors.right: parent.right
            anchors.bottom: footer.top; anchors.bottomMargin: 16
            ListView {
                id: versionList
                width: Math.min(240, parent.width * 0.3)
                height: parent.height
                spacing: 6
                clip: true
                model: history.versions
                ScrollBar.vertical: GScrollBar {}
                delegate: Rectangle {
                    required property var modelData
                    required property int index
                    width: versionList.width
                    height: versionText.implicitHeight + 20
                    radius: Theme.radius
                    color: history.selectedVersion === index ? Theme.accent : Theme.field
                    Column {
                        id: versionText
                        x: 10; y: 10; width: parent.width - 20; spacing: 4
                        GLabel { width: parent.width; text: modelData.modified || "Previous version"; font.bold: true; wrapMode: Text.Wrap; elide: Text.ElideNone }
                        GLabel { width: parent.width; text: modelData.title || "Untitled"; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small }
                    }
                    MouseArea { anchors.fill: parent; onClicked: history.selectedVersion = index }
                }
            }
            Flickable {
                id: details
                anchors.left: versionList.right; anchors.leftMargin: 16
                anchors.right: parent.right
                height: parent.height
                contentHeight: fieldColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: GScrollBar {}
                Column {
                    id: fieldColumn
                    width: details.width - 12
                    spacing: 10
                    Repeater {
                        model: history.fields
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: fieldColumn.width
                            height: fieldContent.implicitHeight + 20
                            radius: Theme.radius
                            color: Theme.field
                            Column {
                                id: fieldContent
                                x: 10; y: 10; width: parent.width - 20; spacing: 6
                                Row {
                                    width: parent.width; spacing: 6
                                    GLabel { width: parent.width - copy.width - (reveal.visible ? reveal.width + 6 : 0) - 6; text: modelData.key; font.bold: true; wrapMode: Text.Wrap; elide: Text.ElideNone }
                                    GButton {
                                        id: reveal
                                        visible: modelData.protected === true
                                        text: history.revealed[index] ? "Hide" : "Show"
                                        onClicked: {
                                            const next = Object.assign({}, history.revealed)
                                            next[index] = !next[index]
                                            history.revealed = next
                                        }
                                    }
                                    GButton { id: copy; text: "Copy"; onClicked: win.lt.copySecret(modelData.value || "", modelData.protected === true) }
                                }
                                TextArea {
                                    id: histVal
                                    width: parent.width
                                    height: Math.max(24, contentHeight)
                                    padding: 0
                                    readOnly: true
                                    selectByMouse: true
                                    persistentSelection: true
                                    wrapMode: TextEdit.Wrap
                                    renderType: Text.NativeRendering
                                    color: Theme.fg
                                    selectionColor: Theme.accent
                                    selectedTextColor: Theme.accentText
                                    font.family: Theme.mono
                                    font.pixelSize: Theme.body
                                    textFormat: TextEdit.PlainText
                                    text: modelData.protected && !history.revealed[index] ? "••••••••••••" : (modelData.value || "(empty)")
                                    background: null
                                    TapHandler {
                                        acceptedButtons: Qt.RightButton
                                        onTapped: point => histMenu.popup(histVal, point.position.x, point.position.y)
                                    }
                                    TextContextMenu {
                                        id: histMenu
                                        target: histVal
                                        win: history.win
                                        masked: modelData.protected === true && !history.revealed[index]
                                        secretCopy: modelData.protected === true
                                        copyAllLabel: "Copy " + modelData.key
                                        copyAllValue: modelData.value || ""
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        Row {
            id: footer
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            spacing: 10
            PushButton {
                text: "Restore This Version"
                enabled: history.versions.length > 0
                onClicked: win.confirmSheet("Restore saved version?", "Your current entry will also be kept in history.", "Restore", () => {
                    win.api("restore_history", {uuid: history.entry.uuid, index: history.version.index}, () => {
                        win.toast.show("Restored historical version.")
                        history.close()
                    })
                })
            }
            PushButton { text: "Done"; primary: true; onClicked: history.close() }
        }
    }
}
