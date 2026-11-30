import QtQuick
import QtQuick.Layouts

Rectangle {
    id: strip
    height: 28
    color: "#f8fbff"

    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: "#e3ebf7" }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 12
        spacing: 2
        Repeater {
            model: ["会话(C)", "查看(V)", "运行(R)", "工具(T)", "数据(D)", "帮助(H)"]
            Rectangle {
                width: label.implicitWidth + 14
                height: 22
                radius: 4
                color: hover.hovered ? "#e8f1ff" : "transparent"
                Text {
                    id: label
                    anchors.centerIn: parent
                    text: modelData
                    color: "#526982"
                    font.pixelSize: 9
                }
                HoverHandler { id: hover }
            }
        }
        Item { Layout.fillWidth: true }
        Text {
            text: "DEVICE " + clientApp.deviceId.substring(0, 8)
            color: "#a2b2c6"
            font.pixelSize: 7
            font.family: "Consolas"
        }
        Rectangle { width: 1; height: 11; color: "#e3ebf7" }
        Text {
            text: "LOCAL WORKSPACE"
            color: "#b2bfce"
            font.pixelSize: 7
            font.family: "Consolas"
            font.letterSpacing: 1
        }
    }
}
