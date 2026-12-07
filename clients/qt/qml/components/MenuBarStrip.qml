import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: strip
    height: 28
    color: "#f8fbff"
    signal actionRequested(string action)
    property var menuItems: []
    property real menuX: 0

    property var menus: [
        { label: "会话(C)", items: [["home", "主页"], ["chat", "Chat"], ["logout", "退出登录"]] },
        { label: "查看(V)", items: [["toggleLeft", "显示/隐藏侧栏"], ["toggleRight", "显示/隐藏资料栏"], ["dual", "双栏模式"], ["compact", "紧凑模式"]] },
        { label: "运行(R)", items: [["tasks", "定时任务"], ["logs", "运行日志"], ["info", "运行信息"]] },
        { label: "工具(T)", items: [["commands", "命令"], ["files", "文件"], ["settings", "设置"]] },
        { label: "数据(D)", items: [["memory", "记忆"], ["relation", "关系"], ["savings", "存钱"], ["weekly", "周计划"], ["persona", "人设"]] },
        { label: "帮助(H)", items: [["settings", "设置 / 关于"], ["logs", "查看日志"]] }
    ]

    function openMenu(items, button) {
        strip.menuItems = items
        var p = button.mapToItem(strip, 0, 0)
        strip.menuX = Math.min(Math.max(0, p.x), strip.width - 220)
        dropdown.open()
    }

    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: "#e3ebf7" }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 12
        spacing: 2
        Repeater {
            model: strip.menus
            Rectangle {
                width: label.implicitWidth + 14
                height: 22
                radius: 4
                color: hover.hovered || dropdown.opened && strip.menuItems === modelData.items ? "#e8f1ff" : "transparent"
                Text {
                    id: label
                    anchors.centerIn: parent
                    text: modelData.label
                    color: "#526982"
                    font.pixelSize: 9
                }
                HoverHandler { id: hover }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: strip.openMenu(modelData.items, parent)
                }
            }
        }
        Item { Layout.fillWidth: true }
        Text { text: "DEVICE " + clientApp.deviceId.substring(0, 8); color: "#a2b2c6"; font.pixelSize: 7; font.family: "Consolas" }
        Rectangle { width: 1; height: 11; color: "#e3ebf7" }
        Text { text: "LOCAL WORKSPACE"; color: "#b2bfce"; font.pixelSize: 7; font.family: "Consolas"; font.letterSpacing: 1 }
    }

    Popup {
        id: dropdown
        x: strip.menuX
        y: strip.height
        width: 210
        padding: 5
        background: Rectangle { radius: 8; color: "#ffffff"; border.color: "#dbe8ff" }
        contentItem: Column {
            spacing: 1
            Repeater {
                model: strip.menuItems
                Rectangle {
                    width: 200; height: 29; radius: 5
                    color: itemHover.hovered ? "#eef4ff" : "transparent"
                    Text { anchors.leftMargin: 10; anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter; text: modelData[1]; color: "#526982"; font.pixelSize: 8 }
                    HoverHandler { id: itemHover }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: { strip.actionRequested(modelData[0]); dropdown.close() }
                    }
                }
            }
        }
    }
}
