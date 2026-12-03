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
                    // Up/Down/Page keys move through the results while you keep typing.
                    Keys.onPressed: event => {
                        win.copyKey(event, searchBox)
                        if (!event.accepted) el.navKey(event, false)
                    }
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
                model: el.shownEntries
                activeFocusOnTab: true
                keyNavigationEnabled: false   // navKey moves the selection, not currentIndex
                Keys.onPressed: event => el.navKey(event, true)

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
                            // Out of the search box, so Delete and the copy keys act on the entry.
                            list.forceActiveFocus()
                        }
                    }

                    TapHandler {
                        acceptedButtons: Qt.RightButton
                        onTapped: point => {
                            win.editingEntry = false
                            win.selectedUuid = modelData.uuid
                            entryMenu.entry = modelData
                            entryMenu.popup(row, point.position.x, point.position.y)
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
                                tip: "Copy Password (Ctrl+C)"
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

    // Arrow-key navigation, shared by the list and the search box. Home/End
    // only in the list: in the search box they move the text cursor.
    function step(delta) {
        const list_ = win.filteredEntries || []
        if (list_.length === 0) return
        let i = list_.findIndex(e => e.uuid === win.selectedUuid)
        i = i < 0 ? (delta > 0 ? 0 : list_.length - 1)
                  : Math.max(0, Math.min(list_.length - 1, i + delta))
        win.editingEntry = false
        win.selectedUuid = list_[i].uuid
        list.positionViewAtIndex(i, ListView.Contain)
    }
    function navKey(event, inList) {
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)) return
        const page = Math.max(1, Math.floor(list.height / Math.round(55 * Theme.pt)) - 1)
        const n = (win.filteredEntries || []).length
        switch (event.key) {
            case Qt.Key_Up: step(-1); break
            case Qt.Key_Down: step(1); break
            case Qt.Key_PageUp: step(-page); break
            case Qt.Key_PageDown: step(page); break
            case Qt.Key_Home: if (!inList) return; step(-n); break
            case Qt.Key_End: if (!inList) return; step(n); break
            default: return
        }
        event.accepted = true
    }
    // The list has the keyboard once the vault opens, so arrows work at once.
    Connections {
        target: win
        function onUnlockedChanged() { if (win.unlocked) Qt.callLater(() => list.forceActiveFocus()) }
    }
    Component.onCompleted: {
        shownEntries = win.filteredEntries
        if (win.unlocked) Qt.callLater(() => list.forceActiveFocus())
    }

    // Every state update brings a new entries array, and a ListView given a
    // new model scrolls back to the top. Keep the scroll position unless the
    // search or filter changed (then the top is the right place).
    property var shownEntries: []
    property string shownFilter: ""
    Connections {
        target: win
        function onFilteredEntriesChanged() {
            const filter = [win.searchQuery, win.filterKind, win.filterGroupUuid].join("\u0001")
            const keep = filter === el.shownFilter
            const y = list.contentY
            el.shownFilter = filter
            el.shownEntries = win.filteredEntries
            if (!keep) return
            list.forceLayout()
            list.contentY = Math.max(list.originY, Math.min(y, list.originY + list.contentHeight - list.height))
            const i = (el.shownEntries || []).findIndex(e => e.uuid === win.selectedUuid)
            if (i >= 0) list.positionViewAtIndex(i, ListView.Contain)
        }
    }

    function focusSearch() {
        searchBox.forceActiveFocus()
        searchBox.selectAll()
    }

    MacMenu {
        id: entryMenu
        property var entry: null
        dark: Theme.dark
        accent: Theme.accent
        iconUrl: (n, px) => Theme.iconUrl(n)
        popupType: Popup.Item

        MacMenuItem {
            text: "Copy Username"
            icon.name: "edit-copy"
            shortcutText: "Ctrl+B"
            enabled: !!entryMenu.entry && (entryMenu.entry.username || "") !== ""
            onTriggered: {
                win.lt.copySecret(entryMenu.entry.username, false)
                win.toast.show("Username copied.")
            }
        }
        MacMenuItem {
            text: "Copy Password"
            icon.name: "edit-copy"
            shortcutText: "Ctrl+C"
            enabled: !!entryMenu.entry && (entryMenu.entry.password || "") !== ""
            onTriggered: {
                win.lt.copySecret(entryMenu.entry.password, true)
                win.toast.show("Password copied (clears in " + (win.settings.clipboard_clear_secs || 20) + "s).")
            }
        }
        MacMenuItem {
            visible: !!entryMenu.entry && entryMenu.entry.has_totp === true
            height: visible ? implicitHeight : 0
            text: "Copy 2FA Code"
            icon.name: "clock"
            shortcutText: "Ctrl+T"
            onTriggered: {
                win.api("get_totp", { uuid: entryMenu.entry.uuid }, res => {
                    if (res && res.code) {
                        win.lt.copySecret(res.code, true)
                        win.toast.show("2FA code copied.")
                    }
                })
            }
        }
        MacMenuItem {
            visible: !!entryMenu.entry && (entryMenu.entry.url || "") !== ""
            height: visible ? implicitHeight : 0
            text: "Copy Website URL"
            icon.name: "edit-copy"
            shortcutText: "Ctrl+U"
            onTriggered: {
                win.lt.copySecret(entryMenu.entry.url, false)
                win.toast.show("URL copied.")
            }
        }
        MacMenuItem {
            visible: !!entryMenu.entry && (entryMenu.entry.notes || "") !== ""
            height: visible ? implicitHeight : 0
            text: "Copy Notes"
            icon.name: "edit-copy"
            onTriggered: {
                win.lt.copySecret(entryMenu.entry.notes, true)
                win.toast.show("Notes copied.")
            }
        }
        MacMenuItem {
            visible: !!entryMenu.entry && (entryMenu.entry.url || "") !== ""
            height: visible ? implicitHeight : 0
            text: "Open Website"
            icon.name: "internet-web-browser|globe"
            onTriggered: win.lt.openUrl(entryMenu.entry.url)
        }
        MacMenuSeparator {}
        MacMenuItem {
            text: "Auto-Type"
            icon.name: "input-keyboard"
            enabled: !!entryMenu.entry
            onTriggered: win.performAutoType(entryMenu.entry.uuid, "default")
        }
        MacMenuItem {
            text: "Edit Entry"
            icon.name: "document-edit"
            shortcutText: "Ctrl+E"
            enabled: !!entryMenu.entry
            onTriggered: win.menuAction("edit_entry")
        }
        MacMenuSeparator {}
        MacMenuItem {
            visible: !!entryMenu.entry && entryMenu.entry.in_recycle_bin === true
            height: visible ? implicitHeight : 0
            text: "Restore from Trash"
            icon.name: "edit-undo"
            onTriggered: win.api("restore_entry", { uuid: entryMenu.entry.uuid }, () => win.toast.show("Restored from Recycle Bin."))
        }
        MacMenuItem {
            text: (entryMenu.entry && entryMenu.entry.in_recycle_bin) ? "Delete Permanently…" : "Move to Recycle Bin"
            icon.name: "edit-delete|user-trash"
            shortcutText: "Del"
            enabled: !!entryMenu.entry
            onTriggered: win.deleteEntry(entryMenu.entry, false)
        }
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
