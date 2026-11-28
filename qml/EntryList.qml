import QtQuick
import QtQuick.Controls.Basic

// Middle pane: instant search bar, entry list with monochrome/color avatars,
// 2FA badges, favorite stars, and quick-copy hover actions.
Rectangle {
    id: el
    property var win
    color: Theme.content

    function avatarColor(title) {
        const palette = ["#0a84ff", "#30d158", "#bf5af2", "#ff9f0a", "#5ac8fa", "#ff375f", "#64d2ff", "#32d74b"]
        let h = 0
        const s = title || "L"
        for (let i = 0; i < s.length; i++) h = ((h << 5) - h + s.charCodeAt(i)) | 0
        return palette[Math.abs(h) % palette.length]
    }

    Column {
        anchors.fill: parent

        // Search + Add Entry header
        Item {
            width: parent.width
            height: Math.round(44 * Theme.pt)
            Row {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 6
                GField {
                    id: searchBox
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - addBtn.width - 6
                    iconName: "edit-find"
                    clearable: true
                    placeholderText: "Search vault… (Ctrl+F)"
                    text: win.searchQuery
                    onTextChanged: win.searchQuery = text
                }
                GButton {
                    id: addBtn
                    anchors.verticalCenter: parent.verticalCenter
                    flat: false
                    iconName: "list-add"
                    tip: "New Entry (Ctrl+N)"
                    onClicked: win.startNewEntry()
                }
            }
            Rectangle {
                anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                height: 1; color: Theme.separator
            }
        }

        // Entries ListView
        Item {
            width: parent.width
            height: parent.height - Math.round(44 * Theme.pt)

            KineticWheel { flickable: list }
            ListView {
                id: list
                anchors.fill: parent
                anchors.margins: 6
                clip: true
                spacing: 3
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: GScrollBar {}
                model: win.filteredEntries

                delegate: Rectangle {
                    id: row
                    required property var modelData
                    width: list.width
                    height: Math.round(52 * Theme.pt)
                    radius: Theme.radius + 2
                    readonly property bool selected: win.selectedUuid === modelData.uuid
                    color: selected ? Theme.accent : rma.containsMouse ? Theme.hover : "transparent"

                    MouseArea {
                        id: rma
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            win.editingEntry = false
                            win.selectedUuid = modelData.uuid
                        }
                    }

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 10

                        // Monogram avatar
                        Rectangle {
                            width: 32; height: 32; radius: 9
                            anchors.verticalCenter: parent.verticalCenter
                            color: row.selected ? Qt.rgba(1, 1, 1, 0.22) : el.avatarColor(modelData.title)
                            GLabel {
                                anchors.centerIn: parent
                                text: (modelData.title || "?").slice(0, 1).toUpperCase()
                                color: "#ffffff"
                                font.bold: true
                                font.pixelSize: Theme.title
                            }
                        }

                        // Title + username
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width - 32 - 10 - rightBox.width - 8
                            spacing: 2
                            Row {
                                width: parent.width
                                spacing: 5
                                GLabel {
                                    width: Math.min(implicitWidth, parent.width - (modelData.favorite ? 18 : 0) - (modelData.has_totp ? 34 : 0))
                                    text: modelData.title || "Untitled"
                                    font.weight: Font.DemiBold
                                    color: row.selected ? Theme.accentText : Theme.fg
                                }
                                GLabel {
                                    visible: modelData.favorite === true
                                    text: "★"
                                    font.pixelSize: Theme.small
                                    color: row.selected ? "#ffd60a" : "#ff9f0a"
                                }
                                Rectangle {
                                    visible: modelData.has_totp === true
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 28; height: 15; radius: 4
                                    color: row.selected ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.16)
                                    GLabel {
                                        anchors.centerIn: parent
                                        text: "2FA"
                                        font.pixelSize: 9
                                        font.bold: true
                                        color: row.selected ? "#ffffff" : Theme.accent
                                    }
                                }
                            }
                            GLabel {
                                width: parent.width
                                text: modelData.username || modelData.url || modelData.group_name
                                font.pixelSize: Theme.small
                                color: row.selected ? Qt.rgba(1, 1, 1, 0.78) : Theme.fgSecondary
                            }
                        }

                        // Quick copy password button on hover
                        Row {
                            id: rightBox
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 2
                            opacity: rma.containsMouse || row.selected ? 1 : 0
                            GButton {
                                width: 26; height: 26
                                iconName: "edit-copy"
                                iconSize: 13
                                tint: row.selected ? "#ffffff" : Theme.fg
                                tip: "Copy Password"
                                onClicked: {
                                    win.lt.copySecret(modelData.password || "", true)
                                    win.toast.show("Password copied (auto-clears in " + (win.settings.clipboard_clear_secs || 20) + "s).")
                                }
                            }
                        }
                    }
                }
            }

            EmptyState {
                visible: win.filteredEntries.length === 0
                anchors.centerIn: parent
                icon: "dialog-password"
                title: win.searchQuery ? "No matching items" : "No items here"
                detail: win.searchQuery ? "Try a different search term." : "Click + to add a login, password, or 2FA secret."
            }
        }
    }

    function focusSearch() {
        searchBox.forceActiveFocus()
        searchBox.selectAll()
    }

    // Right hairline separator
    Rectangle {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        width: 1
        color: Theme.separator
    }
}
