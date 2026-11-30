import QtQuick

Rectangle {
    id: handle
    implicitWidth: 5
    implicitHeight: 5
    color: "transparent"

    Rectangle {
        anchors.centerIn: parent
        width: 1
        height: parent.height
        color: hover.hovered ? "#93b7fa" : "#e3ebf7"
    }

    HoverHandler { id: hover }
}
