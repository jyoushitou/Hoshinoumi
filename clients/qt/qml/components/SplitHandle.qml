import QtQuick
import QtQuick.Controls

Rectangle {
    id: handle
    implicitWidth: 9
    implicitHeight: 9
    color: "transparent"

    Rectangle {
        anchors.centerIn: parent
        width: 1
        height: parent.height
        color: hover.hovered ? "#93b7fa" : "#e3ebf7"
    }

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        width: 9
        height: 34
        radius: 4
        color: hover.hovered ? "#93b7fa" : "#e8f1ff"
        opacity: hover.hovered ? 1 : 0.75
        Text {
            anchors.centerIn: parent
            text: "⋮"
            color: hover.hovered ? "#ffffff" : "#6f93c8"
            font.pixelSize: 9
            font.family: "Consolas"
        }
    }

    HoverHandler { id: hover }
}
