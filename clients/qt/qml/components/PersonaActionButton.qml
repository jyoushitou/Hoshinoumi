import QtQuick
import QtQuick.Controls

Button {
    id: control
    property bool selected: false
    flat: true
    padding: 6
    leftPadding: 8
    rightPadding: 8
    implicitWidth: Math.max(44, contentItem.implicitWidth + 16)
    implicitHeight: 24
    font.pixelSize: 7

    background: Rectangle {
        radius: 5
        color: control.hovered ? "#eef4ff" : "transparent"
        border.color: control.selected ? "#c7dcff" : "transparent"
    }
    contentItem: Text {
        text: control.text
        color: control.selected ? "#2563eb" : "#607795"
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
