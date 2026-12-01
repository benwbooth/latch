import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Window

// Spotlight-style floating glass Quick Auto-Type picker triggered by global
// hotkey, `latch --autotype`, or the system tray. Pressing Return hides this
// window and types `{USERNAME}{TAB}{PASSWORD}{ENTER}` directly into the
// previously focused app via Linux xdg-desktop-portal RemoteDesktop API
// (or native OS typing on macOS / Windows).
Window {
    id: qat
    property var win
    property string query: ""
    property int selectedIndex: 0
    property bool typing: false
    property bool targetReady: false
    property string error: ""
    // What Enter types: "default" (user Tab password Enter) or, when the
    // request asked for it, "pass" (password Enter only).
    property string defaultMode: "default"
    // Search waiting for the vault to unlock (null when none).
    property var pendingSearch: null
    transientParent: null

    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    color: "transparent"
    width: Math.round(520 * Theme.pt)
    height: Math.min(520, 118 + Math.min(6, matches.length) * 48 + (error ? errorLabel.implicitHeight + 8 : 0))
    visible: false
    title: "Latch Quick Auto-Type"
    onActiveChanged: if (active && visible) searchField.forceActiveFocus()

    readonly property var matches: {
        const q = query.trim().toLowerCase()
        const all = (win ? win.entries : []).filter(e => !e.in_recycle_bin)
        if (!q) return all.slice(0, 12)
        const toks = q.split(/\s+/).filter(Boolean)
        return all.filter(e => {
            const hay = ((e.title || "") + " " + (e.username || "") + " " + (e.url || "") + " " + (e.tags || []).join(" ")).toLowerCase()
            return toks.every(t => hay.indexOf(t) >= 0)
        }).slice(0, 12)
    }

    function openWith(initialSearch, mode) {
        if (typing) return
        defaultMode = mode || "default"
        if (!win.unlocked) {
            // Remember the field to type into before Latch's own window
            // takes focus, then unlock; resumePending opens the picker.
            pendingSearch = initialSearch || ""
            targetReady = false
            win.api("autotype_capture_target", {}, () => { targetReady = true; win.quickUnlockNow() },
                    e => { error = e; win.quickUnlockNow() })
            return
        }
        if (visible && active) { searchField.forceActiveFocus(); return }
        targetReady = false
        win.api("autotype_capture_target", {}, () => { targetReady = true; showPicker(initialSearch) }, e => {
            showPicker(initialSearch)
            error = e
        })
    }

    function resumePending() {
        if (pendingSearch === null) return
        const search = pendingSearch
        pendingSearch = null
        const err = error
        showPicker(search)
        if (err) error = err
    }

    function showPicker(initialSearch) {
        error = ""
        query = initialSearch || ""
        selectedIndex = 0
        searchField.text = query
        x = (Screen.width - width) / 2
        y = Math.round(Screen.height * 0.22)
        visible = true
        raise()
        requestActivate()
        Qt.callLater(() => {
            win.api("autotype_focus_picker", {}, () => searchField.forceActiveFocus(), e => { if (!error) error = e })
        })
    }

    function runSelected(mode) {
        if (typing || matches.length === 0) return
        if (!targetReady) {
            error = "Focus the destination login field, then press the global auto-type shortcut."
            return
        }
        const idx = Math.max(0, Math.min(selectedIndex, matches.length - 1))
        const item = matches[idx]
        typing = true
        visible = false
        win.api("autotype_restore_target", {}, () => {
            win.performAutoType(item.uuid, mode || "default", () => { typing = false }, showFailure, true)
        }, showFailure)
    }

    function showFailure(message) {
        typing = false
        visible = true
        error = message || "Auto-Type failed. Try again."
        win.api("autotype_focus_picker", {}, () => searchField.forceActiveFocus(), () => {})
    }

    function cancel() {
        visible = false
        win.api("autotype_restore_target", {}, () => {}, () => {})
    }

    GlassPanel {
        anchors.fill: parent
        radius: Theme.windowRadius
        tint: Theme.glassMenu

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            GField {
                id: searchField
                width: parent.width
                iconName: "edit-find"
                placeholderText: qat.defaultMode === "pass"
                                 ? "Type to pick an entry… (Enter: Password only, Esc: Close)"
                                 : "Type to pick an entry… (Enter: Auto-Type, Ctrl+P: Password only, Esc: Close)"
                onTextChanged: { qat.query = text; qat.selectedIndex = 0 }
                Keys.onEscapePressed: qat.cancel()
                Keys.onDownPressed: if (qat.selectedIndex + 1 < qat.matches.length) qat.selectedIndex++
                Keys.onUpPressed: if (qat.selectedIndex > 0) qat.selectedIndex--
                Keys.onReturnPressed: qat.runSelected(qat.defaultMode)
                Keys.onPressed: ev => {
                    if ((ev.modifiers & Qt.ControlModifier) && ev.key === Qt.Key_P) {
                        qat.runSelected("pass"); ev.accepted = true
                    } else if ((ev.modifiers & Qt.ControlModifier) && ev.key === Qt.Key_U) {
                        qat.runSelected("user"); ev.accepted = true
                    } else if ((ev.modifiers & Qt.ControlModifier) && ev.key === Qt.Key_T) {
                        qat.runSelected("totp"); ev.accepted = true
                    }
                }
            }

            GLabel {
                id: errorLabel
                width: parent.width
                visible: qat.error !== ""
                text: qat.error
                color: Theme.danger
                wrapMode: Text.Wrap
                elide: Text.ElideNone
            }

            ListView {
                width: parent.width
                height: Math.max(44, parent.height - 62 - (qat.error ? errorLabel.implicitHeight + 8 : 0))
                clip: true
                spacing: 3
                model: qat.matches
                currentIndex: qat.selectedIndex
                delegate: Rectangle {
                    required property var modelData
                    required property int index
                    width: parent.width
                    height: 44
                    radius: Theme.radius
                    readonly property bool sel: index === qat.selectedIndex
                    color: sel ? Theme.accent : qma.containsMouse ? Theme.hover : "transparent"

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 10; anchors.rightMargin: 10
                        spacing: 10
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width - 110
                            GLabel {
                                width: parent.width
                                text: modelData.title || "Untitled"
                                font.bold: sel
                                color: sel ? Theme.accentText : Theme.fg
                            }
                            GLabel {
                                width: parent.width
                                text: modelData.username || modelData.url || ""
                                font.pixelSize: Theme.small
                                color: sel ? Qt.rgba(1, 1, 1, 0.78) : Theme.fgSecondary
                            }
                        }
                        GLabel {
                            anchors.verticalCenter: parent.verticalCenter
                            text: sel ? "↵ Auto-Type" : ""
                            font.pixelSize: Theme.caption
                            color: Qt.rgba(1, 1, 1, 0.85)
                        }
                    }
                    MouseArea {
                        id: qma
                        anchors.fill: parent
                        hoverEnabled: true
                        onEntered: qat.selectedIndex = index
                        onClicked: { qat.selectedIndex = index; qat.runSelected(qat.defaultMode) }
                    }
                }
            }

            GLabel {
                width: parent.width
                font.pixelSize: Theme.caption
                color: Theme.fgTertiary
                text: qat.defaultMode === "pass"
                      ? "Enter: Password only  ·  Ctrl+U: User  ·  Ctrl+T: 2FA  ·  Esc: Cancel"
                      : "Enter: User + Pass  ·  Ctrl+U: User  ·  Ctrl+P: Password  ·  Ctrl+T: 2FA  ·  Esc: Cancel"
            }
        }
    }
}
