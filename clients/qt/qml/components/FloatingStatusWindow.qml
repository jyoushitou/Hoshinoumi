import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Window {
    id: win
    width: 300
    height: 250
    visible: false
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool

    function openAt(sceneX, sceneY) {
        x = Math.max(20, sceneX - 40)
        y = Math.max(20, sceneY - 20)
        clientApp.loadRelation()
        show(); raise(); requestActivate()
    }

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: "#ffffff"; border.color: "#c7dcff"
        ColumnLayout {
            anchors.fill: parent; anchors.margins: 12; spacing: 7
            RowLayout {
                Layout.fillWidth: true
                Rectangle { width: 34; height: 34; radius: 10; color: "#dbeafe"
                    Text { anchors.centerIn: parent; text: "友"; color: "#1d4ed8"; font.pixelSize: 12; font.bold: true } }
                ColumnLayout { spacing: 1
                    Text { text: "友利奈绪"; color: "#1e3a5f"; font.pixelSize: 11; font.bold: true }
                    Text { text: "关系 · " + (clientApp.relationData.tier || "未知"); color: "#8a9bb0"; font.pixelSize: 7 }
                }
                Item { Layout.fillWidth: true }
                Rectangle { width: 20; height: 20; radius: 5; color: "transparent"
                    Text { anchors.centerIn: parent; text: "×"; color: "#8a9bb0"; font.pixelSize: 13 }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: win.hide() }
                }
            }
            Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
            RowLayout { Text { text: "好感度"; color: "#9aabc0"; font.pixelSize: 8 } Item { Layout.fillWidth: true } Text { text: Number(clientApp.relationData.affinity || 0).toFixed(2); color: "#2563eb"; font.pixelSize: 9; font.family: "Consolas" } }
            RowLayout { Text { text: "心情"; color: "#9aabc0"; font.pixelSize: 8 } Item { Layout.fillWidth: true } Text { text: "平静"; color: "#526982"; font.pixelSize: 8 } }
            RowLayout { Text { text: "精力"; color: "#9aabc0"; font.pixelSize: 8 } Item { Layout.fillWidth: true } Text { text: "0.70"; color: "#526982"; font.pixelSize: 8; font.family: "Consolas" } }
            Item { Layout.fillHeight: true }
            Text { Layout.fillWidth: true; text: "独立状态卡 · 置顶"; color: "#a2b2c6"; font.pixelSize: 7; horizontalAlignment: Text.AlignRight }
        }
        MouseArea {
            anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom
            width: Math.max(0, parent.width - 30)
            z: 5
            onPressed: win.startSystemMove()
        }
    }
}
