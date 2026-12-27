import QtQuick
import QtQuick.Controls.Basic

// Standard macOS-style right-click context menu for any selectable or editable
// text control (TextField, TextArea, TextEdit, TextInput).
MacMenu {
    id: menu
    property var target: null
    property var win: null
    property bool readOnly: target ? target.readOnly === true : false
    property bool masked: false
    property bool secretCopy: false
    property string copyAllLabel: "Copy All"
    property string copyAllValue: ""
    property string openUrl: ""

    dark: Theme.dark
    accent: Theme.accent
    iconUrl: (n, px) => Theme.iconUrl(n)
    popupType: Popup.Item

    function copyText(value, label) {
        if (!value) return
        if (win && win.lt) {
            win.lt.copySecret(value, secretCopy)
            if (win.toast && label) win.toast.show(label)
        } else if (target) {
            const prevStart = target.selectionStart
            const prevEnd = target.selectionEnd
            if (value === target.selectedText) {
                target.copy()
            } else {
                target.selectAll()
                target.copy()
                target.select(prevStart, prevEnd)
            }
        }
    }

    MacMenuItem {
        visible: !menu.readOnly
        height: visible ? implicitHeight : 0
        text: "Undo"
        icon.name: "edit-undo"
        shortcutText: "Ctrl+Z"
        enabled: !!menu.target && menu.target.canUndo === true
        onTriggered: if (menu.target) menu.target.undo()
    }
    MacMenuItem {
        visible: !menu.readOnly
        height: visible ? implicitHeight : 0
        text: "Redo"
        icon.name: "edit-redo"
        shortcutText: "Ctrl+Shift+Z"
        enabled: !!menu.target && menu.target.canRedo === true
        onTriggered: if (menu.target) menu.target.redo()
    }
    MacMenuSeparator {
        visible: !menu.readOnly
        height: visible ? implicitHeight : 0
    }
    MacMenuItem {
        visible: !menu.readOnly
        height: visible ? implicitHeight : 0
        text: "Cut"
        icon.name: "edit-cut"
        shortcutText: "Ctrl+X"
        enabled: !menu.masked && !!menu.target && (menu.target.selectedText || "") !== ""
        onTriggered: {
            if (!menu.target) return
            if (menu.win && menu.win.lt) {
                // Through Latch, so it stays out of clipboard history.
                const start = menu.target.selectionStart, end = menu.target.selectionEnd
                menu.copyText(menu.target.selectedText || "", "")
                menu.target.remove(start, end)
            } else {
                menu.target.cut()
            }
        }
    }
    MacMenuItem {
        text: "Copy"
        icon.name: "edit-copy"
        shortcutText: "Ctrl+C"
        enabled: !menu.masked && !!menu.target && (menu.target.selectedText || "") !== ""
        onTriggered: {
            if (!menu.target) return
            const sel = menu.target.selectedText || ""
            if (menu.win && menu.win.lt) {
                menu.copyText(sel, "Copied selection.")
            } else {
                menu.target.copy()
            }
        }
    }
    MacMenuItem {
        visible: menu.readOnly || menu.copyAllValue !== ""
        height: visible ? implicitHeight : 0
        text: menu.copyAllLabel
        icon.name: "edit-copy"
        enabled: (menu.copyAllValue || (menu.target ? (menu.target.text || "") : "")) !== ""
        onTriggered: {
            const val = menu.copyAllValue || (menu.target ? (menu.target.text || "") : "")
            menu.copyText(val, "Copied.")
        }
    }
    MacMenuItem {
        visible: !menu.readOnly
        height: visible ? implicitHeight : 0
        text: "Paste"
        icon.name: "edit-paste"
        shortcutText: "Ctrl+V"
        enabled: !!menu.target && menu.target.canPaste === true
        onTriggered: if (menu.target) menu.target.paste()
    }
    MacMenuItem {
        visible: !menu.readOnly
        height: visible ? implicitHeight : 0
        text: "Delete"
        icon.name: "edit-delete"
        enabled: !!menu.target && (menu.target.selectedText || "") !== ""
        onTriggered: {
            if (menu.target) menu.target.remove(menu.target.selectionStart, menu.target.selectionEnd)
        }
    }
    MacMenuSeparator {
        visible: menu.openUrl !== ""
        height: visible ? implicitHeight : 0
    }
    MacMenuItem {
        visible: menu.openUrl !== ""
        height: visible ? implicitHeight : 0
        text: "Open in Browser"
        icon.name: "internet-web-browser|globe"
        onTriggered: if (menu.win && menu.win.lt && menu.openUrl) menu.win.lt.openUrl(menu.openUrl)
    }
    MacMenuSeparator {}
    MacMenuItem {
        text: "Select All"
        icon.name: "edit-select-all"
        shortcutText: "Ctrl+A"
        enabled: !menu.masked && !!menu.target && (menu.target.text || "") !== ""
        onTriggered: {
            if (!menu.target) return
            menu.target.forceActiveFocus()
            menu.target.selectAll()
        }
    }
}
