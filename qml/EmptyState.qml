import QtQuick

// Clean reusable empty state placeholder (icon + title + detail).
Item {
    id: es
    property string icon: "dialog-password"
    property string title: ""
    property string detail: ""
    width: Math.min(parent ? parent.width - 40 : 320, Math.round(320 * Theme.pt))
    height: col.implicitHeight

    Column {
        id: col
        width: parent.width
        spacing: 8
        GIcon {
            anchors.horizontalCenter: parent.horizontalCenter
            name: Theme.glyph(es.icon)
            tint: Theme.fgTertiary
            size: 36
        }
        GLabel {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: es.title
            font.pixelSize: Theme.title
            font.weight: Font.DemiBold
            color: Theme.fgSecondary
        }
        GLabel {
            visible: es.detail !== ""
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            elide: Text.ElideNone
            font.pixelSize: Theme.small
            color: Theme.fgTertiary
            text: es.detail
        }
    }
}
