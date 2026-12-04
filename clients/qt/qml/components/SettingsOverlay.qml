import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: overlay
    property bool open: false
    signal closeRequested()
    visible: open
    color: "#0f234680"

    Rectangle {
        width: 500
        height: settingsColumn.height + 32
        anchors.centerIn: parent
        radius: 13
        color: "#ffffff"
        border.color: "#dbe8ff"

        ColumnLayout {
            id: settingsColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 18
            spacing: 9

            RowLayout {
                Text { text: "设置"; color: "#1e3a5f"; font.pixelSize: 16; font.bold: true }
                Item { Layout.fillWidth: true }
                Rectangle {
                    width: 22; height: 22; radius: 6
                    color: closeHover.hovered ? "#f1f5fb" : "transparent"
                    Text { anchors.centerIn: parent; text: "×"; color: "#8a9bb0"; font.pixelSize: 16 }
                    HoverHandler { id: closeHover }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: overlay.closeRequested() }
                }
            }
            Text { text: "连接、设备和本地密钥状态"; color: "#8a9bb0"; font.pixelSize: 8; Layout.bottomMargin: 4 }

            Text { text: "后端地址"; color: "#8a9bb0"; font.pixelSize: 8 }
            TextField {
                id: backendField
                Layout.fillWidth: true
                text: clientApp.backendBase
                font.pixelSize: 10
                color: "#314a65"
                selectByMouse: true
                background: Rectangle { radius: 7; color: "#f8fbff"; border.color: "#dbe8ff" }
            }
            Text { text: "修改后端地址后会清除当前 token，需要重新登录。"; color: "#a2b2c6"; font.pixelSize: 7 }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 3
                Text { text: "开机自启"; color: "#526982"; font.pixelSize: 9 }
                Item { Layout.fillWidth: true }
                Switch {
                    checked: clientApp.autoStart
                    onToggled: clientApp.setAutoStart(checked)
                }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb"; Layout.topMargin: 3 }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 18
                rowSpacing: 5
                Text { text: "设备"; color: "#9aabc0"; font.pixelSize: 8 }
                Text { text: clientApp.deviceId; color: "#405872"; font.pixelSize: 8; font.family: "Consolas"; Layout.fillWidth: true; elide: Text.ElideMiddle }
                Text { text: "域名解析"; color: "#9aabc0"; font.pixelSize: 8 }
                Text { text: clientApp.backendResolved.length ? clientApp.backendResolved : (clientApp.backendDnsError.length ? clientApp.backendDnsError : "解析中…"); color: "#405872"; font.pixelSize: 8; Layout.fillWidth: true; elide: Text.ElideMiddle }
                Text { text: "平台"; color: "#9aabc0"; font.pixelSize: 8 }
                Text { text: clientApp.platform; color: "#405872"; font.pixelSize: 8 }
                Text { text: "Qt"; color: "#9aabc0"; font.pixelSize: 8 }
                Text { text: clientApp.qtVersion; color: "#405872"; font.pixelSize: 8; font.family: "Consolas" }
                Text { text: "实时"; color: "#9aabc0"; font.pixelSize: 8 }
                Text { text: clientApp.realtimeState; color: "#405872"; font.pixelSize: 8 }
                Text { text: "密钥"; color: "#9aabc0"; font.pixelSize: 8 }
                Text { text: clientApp.secretBackend; color: "#405872"; font.pixelSize: 8 }
                Text { text: "设置文件"; color: "#9aabc0"; font.pixelSize: 8 }
                Text { text: clientApp.settingsPath; color: "#8a9bb0"; font.pixelSize: 7; font.family: "Consolas"; Layout.fillWidth: true; elide: Text.ElideMiddle }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 7
                spacing: 7
                Rectangle {
                    width: 94; height: 31; radius: 7
                    color: refreshHover.hovered ? "#eef4ff" : "#f8fbff"
                    border.color: "#dbe8ff"
                    Text { anchors.centerIn: parent; text: "刷新状态"; color: "#2563eb"; font.pixelSize: 8 }
                    HoverHandler { id: refreshHover }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.refreshBackend() }
                }
                Item { Layout.fillWidth: true }
                Rectangle {
                    width: 94; height: 31; radius: 7
                    color: logoutHover.hovered ? "#fff5f5" : "#ffffff"
                    border.color: logoutHover.hovered ? "#fecaca" : "#e3ebf7"
                    Text { anchors.centerIn: parent; text: "退出登录"; color: logoutHover.hovered ? "#b91c1c" : "#8a9bb0"; font.pixelSize: 8 }
                    HoverHandler { id: logoutHover }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: { clientApp.logout(); overlay.closeRequested() }
                    }
                }
                Rectangle {
                    width: 80; height: 31; radius: 7
                    color: "#2563eb"
                    Text { anchors.centerIn: parent; text: "保存"; color: "#ffffff"; font.pixelSize: 8; font.bold: true }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            clientApp.backendBase = backendField.text.trim()
                            overlay.closeRequested()
                        }
                    }
                }
            }
        }
    }
}
