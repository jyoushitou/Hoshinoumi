import QtQuick

Item {
    id: root
    width: 310
    height: 92
    property string label: "状态卡 · 松手成为独立窗口"

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: "#f8fbff"
        border.color: "#93b7fa"
        Row {
            anchors.fill: parent; anchors.margins: 10; spacing: 8
            Rectangle { width: 32; height: 32; radius: 9; color: "#dbeafe"
                Text { anchors.centerIn: parent; text: "友"; color: "#1d4ed8"; font.pixelSize: 11; font.bold: true }
            }
            Column {
                spacing: 2
                Text { width: 250; text: root.label; color: "#1e3a5f"; font.pixelSize: 9; font.bold: true; elide: Text.ElideRight }
                Text { text: "拖动中，松手后创建悬浮窗"; color: "#8a9bb0"; font.pixelSize: 7 }
            }
        }
    }
}
