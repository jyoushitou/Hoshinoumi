import QtQuick
import QtQuick.Window

Window {
    id: ghost
    width: 310
    height: 92
    visible: false
    color: "transparent"
    transientParent: null
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowTransparentForInput | Qt.WindowDoesNotAcceptFocus

    property string label: "状态卡 · 松手成为独立窗口"

    function showAt(screenX, screenY) {
        x = Math.max(0, screenX)
        y = Math.max(0, screenY)
        card.opacity = 0
        show()
        raise()
        fade.restart()
    }
    function follow(screenX, screenY) {
        x = Math.max(0, screenX)
        y = Math.max(0, screenY)
    }
    function hideGhost() { visible = false }

    Rectangle {
        id: card
        anchors.fill: parent
        radius: 10
        color: "#f8fbff"
        border.color: "#93b7fa"
        opacity: 0.94
        Row {
            anchors.fill: parent; anchors.margins: 10; spacing: 8
            Rectangle { width: 32; height: 32; radius: 9; color: "#dbeafe"
                Text { anchors.centerIn: parent; text: "友"; color: "#1d4ed8"; font.pixelSize: 11; font.bold: true }
            }
            Column {
                spacing: 2
                Text { width: 250; text: ghost.label; color: "#1e3a5f"; font.pixelSize: 9; font.bold: true; elide: Text.ElideRight }
                Text { text: "拖动中，松手后创建悬浮窗"; color: "#8a9bb0"; font.pixelSize: 7 }
            }
        }
    }
    NumberAnimation { id: fade; target: card; property: "opacity"; from: 0; to: 0.94; duration: 120 }
}
