import QtQuick
import QtQuick.Controls.Basic

// Glass sidebar: smart categories, hierarchical groups tree, recycle bin, and
// bottom Hearth / rclone Cloud Sync status card.
Rectangle {
    id: sb
    property var win
    color: Theme.sidebar

    // Flatten groups tree into indented rows for crisp ListView rendering.
    readonly property var flatGroups: {
        const out = []
        function walk(g, depth) {
            if (!g) return
            if (depth > 0) out.push({ uuid: g.uuid, name: g.name, depth: depth - 1, count: g.entry_count || 0, isRecycle: !!g.is_recycle_bin })
            const ch = g.children || []
            for (let i = 0; i < ch.length; i++) walk(ch[i], depth + 1)
        }
        walk(win.groupsTree, 0)
        return out
    }

    readonly property int allCount: win.entries.filter(e => !e.in_recycle_bin).length
    readonly property int favCount: win.entries.filter(e => !e.in_recycle_bin && e.favorite).length
    readonly property int totpCount: win.entries.filter(e => !e.in_recycle_bin && e.has_totp).length
    readonly property int weakCount: win.entries.filter(e => !e.in_recycle_bin && (e.password_strength || {}).score <= 1).length

    component NavRow: Rectangle {
        id: nr
        property string icon: ""
        property string label: ""
        property int count: 0
        property int indent: 0
        property bool active: false
        property bool accentDot: false
        property color dotColor: Theme.accent
        signal hit()
        width: parent ? parent.width : 200
        height: Theme.sidebarRow
        radius: Theme.radius
        color: active ? Theme.accent : ma.containsMouse ? Theme.hover : "transparent"

        Row {
            anchors.fill: parent
            anchors.leftMargin: 10 + nr.indent * 14
            anchors.rightMargin: 10
            spacing: 8
            GIcon {
                anchors.verticalCenter: parent.verticalCenter
                size: 15
                name: Theme.glyph(nr.icon)
                tint: nr.active ? Theme.accentText : Theme.fgSecondary
            }
            GLabel {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - 48
                text: nr.label
                color: nr.active ? Theme.accentText : Theme.fg
                font.weight: nr.active ? Font.DemiBold : Font.Normal
            }
            GLabel {
                anchors.verticalCenter: parent.verticalCenter
                visible: nr.count > 0
                text: String(nr.count)
                font.pixelSize: Theme.small
                color: nr.active ? Qt.rgba(1, 1, 1, 0.8) : Theme.fgTertiary
            }
        }
        MouseArea {
            id: ma
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: nr.hit()
        }
    }

    Item {
        anchors.fill: parent
        anchors.margins: 10

        // Top smart categories + GROUPS header
        Column {
            id: topBlock
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            spacing: 8

            Column {
                width: parent.width
                spacing: 2
                GLabel {
                    x: 8; bottomPadding: 2
                    text: "VAULT"
                    font.pixelSize: Theme.caption
                    font.bold: true
                    color: Theme.fgTertiary
                }
                NavRow {
                    icon: "view-list-icons|folder-bookmark"
                    label: "All Items"
                    count: sb.allCount
                    active: win.filterKind === "all"
                    onHit: { win.filterKind = "all"; win.filterGroupUuid = "" }
                }
                NavRow {
                    icon: "starred|emblem-favorite"
                    label: "Favorites"
                    count: sb.favCount
                    active: win.filterKind === "favorites"
                    onHit: { win.filterKind = "favorites"; win.filterGroupUuid = "" }
                }
                NavRow {
                    icon: "clock|preferences-system-time"
                    label: "2FA Codes"
                    count: sb.totpCount
                    active: win.filterKind === "totp"
                    onHit: { win.filterKind = "totp"; win.filterGroupUuid = "" }
                }
                NavRow {
                    icon: "security-low|dialog-warning"
                    label: "Weak Passwords"
                    count: sb.weakCount
                    active: win.filterKind === "weak"
                    onHit: { win.filterKind = "weak"; win.filterGroupUuid = "" }
                }
            }

            Item {
                width: parent.width
                height: 22
                GLabel {
                    x: 8
                    anchors.verticalCenter: parent.verticalCenter
                    text: "GROUPS"
                    font.pixelSize: Theme.caption
                    font.bold: true
                    color: Theme.fgTertiary
                }
                GButton {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 22; height: 22
                    iconName: "list-add"
                    iconSize: 13
                    tip: "Create a new group"
                    onClicked: win.newGroupSheet.openFresh()
                }
            }
        }

        // Scrollable groups list filling exact middle space
        Item {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: topBlock.bottom
            anchors.topMargin: 4
            anchors.bottom: syncCard.top
            anchors.bottomMargin: 10
            KineticWheel { flickable: glist }
            ListView {
                id: glist
                anchors.fill: parent
                clip: true
                spacing: 2
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: GScrollBar {}
                model: sb.flatGroups
                delegate: NavRow {
                    required property var modelData
                    width: glist.width
                    icon: modelData.isRecycle ? "user-trash" : "folder"
                    label: modelData.name
                    count: modelData.count
                    indent: modelData.depth
                    active: win.filterKind === "group" && win.filterGroupUuid === modelData.uuid
                    onHit: { win.filterKind = "group"; win.filterGroupUuid = modelData.uuid }
                }
            }
        }

        // Bottom Cloud Sync status card (Hearth Hub / rclone)
        Rectangle {
            id: syncCard
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: syncCol.implicitHeight + 18
            radius: Theme.glassRadius - 2
            color: Theme.field
            border.width: 1
            border.color: Theme.separator

            Column {
                id: syncCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 9
                spacing: 6

                Row {
                    width: parent.width
                    spacing: 6
                    Rectangle {
                        width: 8; height: 8; radius: 4
                        anchors.verticalCenter: parent.verticalCenter
                        color: win.syncStatus === "error" ? Theme.danger
                             : win.syncStatus === "syncing" ? Theme.accent
                             : win.cloudLink ? Theme.good : Theme.fgTertiary
                    }
                    GLabel {
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 44
                        font.pixelSize: Theme.small
                        font.bold: true
                        text: win.cloudLink ? ((win.cloudLink.display_name || win.cloudLink.remote) + " Sync") : "Cloud Sync Off"
                    }
                    GButton {
                        visible: !!win.cloudLink
                        width: 22; height: 22
                        iconName: "view-refresh"
                        iconSize: 13
                        tip: "Sync vault with cloud now"
                        onClicked: win.syncNow()
                    }
                }
                GLabel {
                    width: parent.width
                    font.pixelSize: Theme.caption
                    color: Theme.fgSecondary
                    text: win.cloudLink
                        ? (win.syncStatus === "syncing" ? "Syncing…" : (win.cloudLink.remote_path || "Linked"))
                        : "Connect a Hearth / rclone drive"
                }
                GButton {
                    width: parent.width
                    flat: false
                    height: Math.round(24 * Theme.pt)
                    iconName: "folder-cloud"
                    iconSize: 13
                    text: win.cloudLink ? "Cloud Settings…" : "Set Up Cloud Sync…"
                    tip: "Configure native rclone cloud sync via Hearth Hub"
                    onClicked: win.cloudSyncSheet.openManage()
                }
            }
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
