import QtQuick
import QtQuick.Controls.Basic

// Right pane: full entry detail view + inline editor, live TOTP code with
// countdown bar, password strength meter, Auto-Type trigger, custom fields,
// and entry history restore.
Rectangle {
    id: ed
    property var win
    color: Theme.window

    readonly property var entry: win.selectedEntry
    property bool showPassword: false
    property var liveTotp: null

    // Editable draft fields when win.editingEntry is true
    property string draftUuid: ""
    property string draftGroupUuid: ""
    property string draftTitle: ""
    property string draftUsername: ""
    property string draftPassword: ""
    property string draftUrl: ""
    property string draftNotes: ""
    property string draftTotpUri: ""
    property string draftTagsText: ""
    property string draftAutoTypeSeq: ""
    property bool draftAutoTypeEnabled: true
    property bool draftFavorite: false
    property var draftCustomFields: []

    onEntryChanged: {
        showPassword = false
        liveTotp = entry ? entry.totp : null
    }

    function beginEdit(e) {
        if (e) {
            draftUuid = e.uuid || ""
            draftGroupUuid = e.group_uuid || ""
            draftTitle = e.title || ""
            draftUsername = e.username || ""
            draftPassword = e.password || ""
            draftUrl = e.url || ""
            draftNotes = e.notes || ""
            draftTotpUri = e.totp_uri || ""
            draftTagsText = (e.tags || []).filter(t => t.toLowerCase() !== "favorite").join(", ")
            draftAutoTypeSeq = e.autotype_sequence || ""
            draftAutoTypeEnabled = e.autotype_enabled !== false
            draftFavorite = e.favorite === true
            draftCustomFields = (e.custom_fields || []).map(cf => ({ key: cf.key, value: cf.value, protected: !!cf.protected }))
        } else {
            draftUuid = ""
            draftGroupUuid = (win.filterKind === "group" && win.filterGroupUuid) ? win.filterGroupUuid : ""
            draftTitle = ""
            draftUsername = ""
            draftPassword = ""
            draftUrl = ""
            draftNotes = ""
            draftTotpUri = ""
            draftTagsText = ""
            draftAutoTypeSeq = ""
            draftAutoTypeEnabled = true
            draftFavorite = false
            draftCustomFields = []
        }
        win.editingEntry = true
    }

    function saveEdit() {
        if (!draftTitle.trim()) {
            win.toast.show("Give this item a title first.")
            return
        }
        const tags = draftTagsText.split(",").map(s => s.trim()).filter(s => s.length > 0)
        const payload = {
            uuid: draftUuid || null,
            group_uuid: draftGroupUuid || null,
            title: draftTitle.trim(),
            username: draftUsername,
            password: draftPassword,
            url: draftUrl.trim(),
            notes: draftNotes,
            totp_uri: draftTotpUri.trim(),
            tags: tags,
            favorite: draftFavorite,
            autotype_enabled: draftAutoTypeEnabled,
            autotype_sequence: draftAutoTypeSeq.trim(),
            custom_fields: draftCustomFields
        }
        const cmd = draftUuid ? "update_entry" : "create_entry"
        win.api(cmd, payload, res => {
            win.editingEntry = false
            if (res && res.uuid) win.selectedUuid = res.uuid
            win.toast.show(draftUuid ? "Saved changes." : "Created entry.")
        })
    }

    // Live 1-second TOTP countdown timer when viewing an entry with 2FA.
    Timer {
        interval: 1000
        repeat: true
        running: win.unlocked && !win.editingEntry && !!ed.entry && ed.entry.has_totp === true
        onTriggered: {
            if (!ed.entry) return
            win.api("get_totp", { uuid: ed.entry.uuid }, r => { if (r) ed.liveTotp = r }, () => {})
        }
    }

    function strengthColor(score) {
        if (score >= 4) return "#30d158"
        if (score === 3) return "#34c759"
        if (score === 2) return "#ffd60a"
        if (score === 1) return "#ff9f0a"
        return "#ff453a"
    }

    function formatTotp(code) {
        if (!code) return ""
        if (code.length === 6) return code.slice(0, 3) + " " + code.slice(3)
        return code
    }

    component FieldCard: Rectangle {
        property string label: ""
        default property alias body: inner.data
        width: parent ? parent.width : 400
        height: innerCol.implicitHeight + 20
        radius: Theme.glassRadius - 2
        color: Theme.field
        border.width: 1
        border.color: Theme.separator
        Column {
            id: innerCol
            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
            anchors.margins: 10
            spacing: 4
            GLabel {
                visible: label !== ""
                text: label
                font.pixelSize: Theme.caption
                font.bold: true
                color: Theme.fgSecondary
            }
            Column { id: inner; width: parent.width; spacing: 6 }
        }
    }

    // Empty state
    EmptyState {
        visible: !ed.entry && !win.editingEntry
        anchors.centerIn: parent
        icon: "object-locked|changes-prevent"
        title: "Select an Item"
        detail: "Pick an entry from the list or press Ctrl+N to create a new login."
    }

    // Detail View (read mode)
    Item {
        visible: !!ed.entry && !win.editingEntry
        anchors.fill: parent

        KineticWheel { flickable: detailFlick }
        Flickable {
            id: detailFlick
            anchors.fill: parent
            contentHeight: detailCol.implicitHeight + 40
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: GScrollBar {}

            Column {
                id: detailCol
                width: detailFlick.width - 40
                x: 20; y: 18
                spacing: 12

                // Title and metadata have their own full-width line above the actions.
                Column {
                    width: parent.width
                    spacing: 10

                    Column {
                        id: titleCol
                        width: parent.width
                        spacing: 3

                        Item {
                            width: parent.width
                            height: titleLbl.implicitHeight
                            GLabel {
                                id: titleLbl
                                anchors.left: parent.left
                                anchors.right: favStar.visible ? favStar.left : parent.right
                                anchors.rightMargin: favStar.visible ? 6 : 0
                                text: ed.entry ? ed.entry.title : ""
                                font.pixelSize: Theme.large
                                font.bold: true
                                wrapMode: Text.Wrap
                                elide: Text.ElideNone
                            }
                            GLabel {
                                id: favStar
                                visible: ed.entry && ed.entry.favorite === true
                                anchors.right: parent.right
                                anchors.verticalCenter: titleLbl.verticalCenter
                                text: "★"
                                font.pixelSize: Theme.title
                                color: "#ff9f0a"
                            }
                        }
                        GLabel {
                            width: parent.width
                            text: {
                                if (!ed.entry) return ""
                                const parts = []
                                if (ed.entry.group_name && ed.entry.group_name.trim() !== "") parts.push(ed.entry.group_name.trim())
                                if (ed.entry.modified) parts.push("Updated " + ed.entry.modified)
                                return parts.join(" · ")
                            }
                            font.pixelSize: Theme.small
                            color: Theme.fgSecondary
                            wrapMode: Text.Wrap
                            elide: Text.ElideNone
                        }
                    }

                    Flow {
                        id: actionRow
                        width: parent.width
                        spacing: 6


                        GButton {
                            flat: false
                            iconName: "input-keyboard"
                            text: "Auto-Type"
                            tip: "Type username & password into the active window via RemoteDesktop API"
                            onClicked: {
                                if (!ed.entry) return
                                win.performAutoType(ed.entry.uuid, "default")
                            }
                        }
                        GButton {
                            flat: false
                            iconName: "document-edit"
                            text: "Edit"
                            tip: "Edit this item (Ctrl+E)"
                            onClicked: ed.beginEdit(ed.entry)
                        }
                        GButton {
                            flat: false
                            visible: ed.entry && ed.entry.in_recycle_bin
                            iconName: "edit-undo"
                            text: "Restore"
                            onClicked: win.api("restore_entry", { uuid: ed.entry.uuid }, () => win.toast.show("Entry restored."))
                        }
                        GButton {
                            flat: false
                            iconName: "edit-delete"
                            tint: Theme.danger
                            tip: ed.entry && ed.entry.in_recycle_bin ? "Delete permanently" : "Move to Recycle Bin"
                            onClicked: {
                                if (!ed.entry) return
                                const perm = ed.entry.in_recycle_bin === true
                                win.confirmSheet(
                                    perm ? "Delete permanently?" : "Move to Recycle Bin?",
                                    perm ? "This entry will be permanently erased from the vault." : "You can restore it from the Recycle Bin later.",
                                    perm ? "Delete Forever" : "Move to Trash",
                                    () => win.api("delete_entry", { uuid: ed.entry.uuid, permanent: perm }, () => {
                                        win.selectedUuid = ""
                                        win.toast.show(perm ? "Deleted permanently." : "Moved to Recycle Bin.")
                                    })
                                )
                            }
                        }
                    }
                }

                // Username card
                FieldCard {
                    visible: ed.entry && ed.entry.username !== ""
                    label: "USERNAME"
                    Row {
                        width: parent.width
                        spacing: 8
                        GLabel {
                            width: parent.width - 36
                            anchors.verticalCenter: parent.verticalCenter
                            text: ed.entry ? ed.entry.username : ""
                            font.pixelSize: Theme.title
                        }
                        GButton {
                            width: 28; height: 28
                            iconName: "edit-copy"
                            tip: "Copy Username (Ctrl+B)"
                            onClicked: {
                                win.lt.copySecret(ed.entry.username, false)
                                win.toast.show("Username copied.")
                            }
                        }
                    }
                }

                // Password card with reveal + strength bar
                FieldCard {
                    label: "PASSWORD"
                    Row {
                        width: parent.width
                        spacing: 6
                        GLabel {
                            width: parent.width - 70
                            anchors.verticalCenter: parent.verticalCenter
                            font.family: Theme.mono
                            font.pixelSize: Theme.title
                            text: !ed.entry ? "" : ed.showPassword ? ed.entry.password : "••••••••••••••••"
                        }
                        GButton {
                            width: 28; height: 28
                            iconName: ed.showPassword ? "view-hidden|password-show-off" : "view-visible|password-show-on"
                            tip: ed.showPassword ? "Hide password" : "Reveal password"
                            onClicked: ed.showPassword = !ed.showPassword
                        }
                        GButton {
                            width: 28; height: 28
                            iconName: "edit-copy"
                            tip: "Copy Password (Ctrl+C — auto-clears & excluded from clipboard history)"
                            onClicked: {
                                win.lt.copySecret(ed.entry.password, true)
                                win.toast.show("Password copied (clears in " + (win.settings.clipboard_clear_secs || 20) + "s).")
                            }
                        }
                    }
                    // Strength meter
                    Row {
                        visible: ed.entry && ed.entry.password !== ""
                        width: parent.width
                        spacing: 8
                        readonly property var st: (ed.entry && ed.entry.password_strength) ? ed.entry.password_strength : ({ score: 0, label: "", entropy_bits: 0 })
                        Rectangle {
                            width: 110; height: 5; radius: 2.5
                            anchors.verticalCenter: parent.verticalCenter
                            color: Theme.separator
                            Rectangle {
                                width: parent.width * Math.min(1, ((parent.parent.st.score || 0) + 1) / 5.0)
                                height: parent.height; radius: 2.5
                                color: ed.strengthColor(parent.parent.st.score || 0)
                            }
                        }
                        GLabel {
                            text: (parent.st.label || "") + " · " + Math.round(parent.st.entropy_bits || 0) + " bits"
                            font.pixelSize: Theme.caption
                            color: ed.strengthColor(parent.st.score || 0)
                        }
                    }
                }

                // Live 2FA / TOTP card
                FieldCard {
                    visible: ed.entry && ed.entry.has_totp === true
                    label: "ONE-TIME PASSWORD (2FA / TOTP)"
                    Row {
                        width: parent.width
                        spacing: 10
                        GLabel {
                            anchors.verticalCenter: parent.verticalCenter
                            font.family: Theme.mono
                            font.pixelSize: Math.round(22 * Theme.pt)
                            font.bold: true
                            color: Theme.accent
                            text: ed.formatTotp((ed.liveTotp || {}).code || "")
                        }
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width - 170
                            spacing: 4
                            GLabel {
                                font.pixelSize: Theme.caption
                                color: Theme.fgSecondary
                                text: "Refreshes in " + ((ed.liveTotp || {}).remaining || 30) + "s"
                            }
                            Rectangle {
                                width: Math.min(parent.width, 130); height: 4; radius: 2
                                color: Theme.separator
                                Rectangle {
                                    readonly property real frac: ((ed.liveTotp || {}).remaining || 30) / Math.max(1, ((ed.liveTotp || {}).period || 30))
                                    width: parent.width * frac
                                    height: parent.height; radius: 2
                                    color: frac < 0.2 ? Theme.danger : Theme.accent
                                }
                            }
                        }
                        GButton {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 28; height: 28
                            iconName: "edit-copy"
                            tip: "Copy 2FA Code (Ctrl+T)"
                            onClicked: {
                                const code = (ed.liveTotp || {}).code || ""
                                if (code) {
                                    win.lt.copySecret(code, true)
                                    win.toast.show("2FA code copied.")
                                }
                            }
                        }
                    }
                }

                // URL card
                FieldCard {
                    visible: ed.entry && ed.entry.url !== ""
                    label: "WEBSITE"
                    Row {
                        width: parent.width
                        spacing: 6
                        GLabel {
                            width: parent.width - 68
                            anchors.verticalCenter: parent.verticalCenter
                            text: ed.entry ? ed.entry.url : ""
                            color: Theme.accent
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: win.lt.openUrl(ed.entry.url)
                            }
                        }
                        GButton {
                            width: 28; height: 28
                            iconName: "internet-web-browser|globe"
                            tip: "Open in browser"
                            onClicked: win.lt.openUrl(ed.entry.url)
                        }
                        GButton {
                            width: 28; height: 28
                            iconName: "edit-copy"
                            tip: "Copy URL"
                            onClicked: { win.lt.copySecret(ed.entry.url, false); win.toast.show("URL copied.") }
                        }
                    }
                }

                // Notes card
                FieldCard {
                    visible: ed.entry && ed.entry.notes !== ""
                    label: "NOTES"
                    GLabel {
                        width: parent.width
                        text: ed.entry ? ed.entry.notes : ""
                        wrapMode: Text.Wrap
                        elide: Text.ElideNone
                    }
                }

                // Custom Fields
                FieldCard {
                    visible: ed.entry && (ed.entry.custom_fields || []).length > 0
                    label: "CUSTOM FIELDS"
                    Repeater {
                        model: ed.entry ? (ed.entry.custom_fields || []) : []
                        delegate: Row {
                            required property var modelData
                            width: parent.width
                            spacing: 8
                            GLabel { width: 130; text: modelData.key; color: Theme.fgSecondary; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                            GLabel { width: parent.width - 174; text: modelData.protected ? "••••••••" : modelData.value; font.family: Theme.mono; anchors.verticalCenter: parent.verticalCenter }
                            GButton {
                                width: 26; height: 26
                                iconName: "edit-copy"
                                tip: "Copy " + modelData.key
                                onClicked: { win.lt.copySecret(modelData.value, !!modelData.protected); win.toast.show("Copied " + modelData.key + ".") }
                            }
                        }
                    }
                }

                // Tags
                Row {
                    visible: ed.entry && (ed.entry.tags || []).length > 0
                    spacing: 6
                    Repeater {
                        model: ed.entry ? (ed.entry.tags || []) : []
                        delegate: Rectangle {
                            required property var modelData
                            width: tl.implicitWidth + 16; height: 22; radius: 11
                            color: Theme.field
                            border.width: 1; border.color: Theme.separator
                            GLabel { id: tl; anchors.centerIn: parent; text: "#" + modelData; font.pixelSize: Theme.caption; color: Theme.fgSecondary }
                        }
                    }
                }

                // History (preserves every previous edit & cloud merge version)
                FieldCard {
                    visible: ed.entry && (ed.entry.history || []).length > 0
                    label: "VERSION HISTORY (" + (ed.entry ? (ed.entry.history || []).length : 0) + " SAVED)"
                    Repeater {
                        model: ed.entry ? (ed.entry.history || []) : []
                        delegate: Rectangle {
                            id: hrow
                            required property var modelData
                            property bool revealOld: false
                            width: parent.width
                            height: 34
                            radius: Theme.radius
                            color: Qt.rgba(Theme.fg.r, Theme.fg.g, Theme.fg.b, 0.04)
                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: 8; anchors.rightMargin: 6
                                spacing: 6
                                Column {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: parent.width - 138
                                    GLabel {
                                        width: parent.width
                                        text: (modelData.modified || "Previous") + " · " + (modelData.username || modelData.title)
                                        font.pixelSize: Theme.small
                                    }
                                    GLabel {
                                        width: parent.width
                                        font.family: Theme.mono
                                        font.pixelSize: Theme.caption
                                        color: Theme.fgSecondary
                                        text: hrow.revealOld ? (modelData.password || "(empty)") : "••••••••••••"
                                    }
                                }
                                GButton {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 24; height: 24
                                    iconName: hrow.revealOld ? "view-hidden|password-show-off" : "view-visible|password-show-on"
                                    iconSize: 13
                                    tip: hrow.revealOld ? "Hide old password" : "Reveal old password"
                                    onClicked: hrow.revealOld = !hrow.revealOld
                                }
                                GButton {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 24; height: 24
                                    iconName: "edit-copy"
                                    iconSize: 13
                                    tip: "Copy old password"
                                    onClicked: {
                                        win.lt.copySecret(modelData.password || "", true)
                                        win.toast.show("Copied previous password.")
                                    }
                                }
                                GButton {
                                    anchors.verticalCenter: parent.verticalCenter
                                    flat: false; height: 22; text: "Restore"
                                    tip: "Restore this previous version (current version is kept in history)"
                                    onClicked: win.api("restore_history", { uuid: ed.entry.uuid, index: modelData.index }, () => win.toast.show("Restored historical version."))
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Inline Editor (create / edit mode)
    Item {
        visible: win.editingEntry
        anchors.fill: parent

        KineticWheel { flickable: editFlick }
        Flickable {
            id: editFlick
            anchors.fill: parent
            contentHeight: editCol.implicitHeight + 48
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: GScrollBar {}

            Column {
                id: editCol
                width: editFlick.width - 40
                x: 20; y: 18
                spacing: 12

                Row {
                    width: parent.width
                    spacing: 8
                    GLabel {
                        width: parent.width - 170
                        anchors.verticalCenter: parent.verticalCenter
                        text: ed.draftUuid ? "Edit Item" : "New Item"
                        font.pixelSize: Theme.large
                        font.bold: true
                    }
                    PushButton { text: "Cancel"; onClicked: win.editingEntry = false }
                    PushButton { text: "Save"; primary: true; onClicked: ed.saveEdit() }
                }

                Column {
                    width: parent.width; spacing: 4
                    GLabel { text: "Title"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    GField { width: parent.width; text: ed.draftTitle; onTextChanged: ed.draftTitle = text; placeholderText: "e.g. GitHub, Fastmail, Bank" }
                }

                Column {
                    width: parent.width; spacing: 4
                    GLabel { text: "Username or Email"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    GField { width: parent.width; text: ed.draftUsername; onTextChanged: ed.draftUsername = text; placeholderText: "user@example.com" }
                }

                Column {
                    width: parent.width; spacing: 4
                    GLabel { text: "Password"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    Row {
                        width: parent.width; spacing: 6
                        GField {
                            width: parent.width - genInlineBtn.width - 6
                            font.family: Theme.mono
                            text: ed.draftPassword
                            onTextChanged: ed.draftPassword = text
                            placeholderText: "Password"
                        }
                        GButton {
                            id: genInlineBtn
                            flat: false
                            iconName: "view-refresh"
                            text: "Generate…"
                            tip: "Open Password & Passphrase Generator"
                            onClicked: win.generatorSheet.openForApply(pw => { ed.draftPassword = pw })
                        }
                    }
                }

                Column {
                    width: parent.width; spacing: 4
                    GLabel { text: "Website URL"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    GField { width: parent.width; text: ed.draftUrl; onTextChanged: ed.draftUrl = text; placeholderText: "https://example.com/login" }
                }

                Column {
                    width: parent.width; spacing: 4
                    GLabel { text: "2FA / TOTP Secret or otpauth:// URI"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    GField { width: parent.width; font.family: Theme.mono; text: ed.draftTotpUri; onTextChanged: ed.draftTotpUri = text; placeholderText: "otpauth://totp/... or Base32 secret" }
                }

                Column {
                    width: parent.width; spacing: 4
                    GLabel { text: "Tags (comma-separated)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    GField { width: parent.width; text: ed.draftTagsText; onTextChanged: ed.draftTagsText = text; placeholderText: "dev, 2fa, work" }
                }

                Row {
                    spacing: 18
                    Row {
                        spacing: 8
                        GSwitch { checked: ed.draftFavorite; onToggled: ed.draftFavorite = checked }
                        GLabel { text: "Favorite"; anchors.verticalCenter: parent.verticalCenter }
                    }
                    Row {
                        spacing: 8
                        GSwitch { checked: ed.draftAutoTypeEnabled; onToggled: ed.draftAutoTypeEnabled = checked }
                        GLabel { text: "Enable Auto-Type"; anchors.verticalCenter: parent.verticalCenter }
                    }
                }

                Column {
                    width: parent.width; spacing: 4
                    GLabel { text: "Custom Auto-Type Sequence (blank = default {USERNAME}{TAB}{PASSWORD}{ENTER})"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    GField { width: parent.width; font.family: Theme.mono; text: ed.draftAutoTypeSeq; onTextChanged: ed.draftAutoTypeSeq = text; placeholderText: "{USERNAME}{TAB}{PASSWORD}{ENTER}" }
                }

                Column {
                    width: parent.width; spacing: 4
                    GLabel { text: "Notes"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    Rectangle {
                        width: parent.width
                        height: 100
                        radius: Theme.radius
                        color: Theme.field
                        TextArea {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: ed.draftNotes
                            onTextChanged: ed.draftNotes = text
                            font.family: Theme.family
                            font.pixelSize: Theme.body
                            renderType: Text.NativeRendering
                            color: Theme.fg
                            wrapMode: TextEdit.Wrap
                            background: null
                        }
                    }
                }
            }
        }
    }
}
