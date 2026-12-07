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
    Accessible.role: Accessible.Button
    Accessible.name: text
    scale: control.down ? 0.94 : (control.hovered ? 1.04 : 1.0)
    transformOrigin: Item.Center

    Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }

    background: Rectangle {
        radius: 5
        color: control.down ? "#dbeafe" : (control.hovered ? "#eef4ff" : "transparent")
        border.color: control.selected ? "#c7dcff" : "transparent"
        Behavior on color { ColorAnimation { duration: 120; easing.type: Easing.OutCubic } }
    }
    contentItem: Text {
        text: control.text
        color: control.selected ? "#2563eb" : (control.hovered ? "#2563eb" : "#607795")
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        Behavior on color { ColorAnimation { duration: 120; easing.type: Easing.OutCubic } }
    }
}
