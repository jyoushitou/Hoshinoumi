import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Rectangle {
    id: pane
    property string activeKey: "chat"
    property string activeGroup: "chat"
    signal pageRequested(string key)
    property var groupPages: {
        var map = {
            chat: [["chat", "主页"], ["chat", "Chat"], ["code", "Code"], ["agent", "Agent"], ["shell", "Shell"], ["persona", "人设"]],
            work: [["tasks", "任务"], ["logs", "运行日志"], ["files", "文件"]],
            data: [["memory", "记忆"], ["files", "文件"], ["relation", "关系"], ["savings", "存钱"], ["weekly", "周计划"]],
            life: [["persona", "人设"], ["savings", "存钱"], ["weekly", "周计划"], ["info", "信息"]],
            system: [["commands", "命令"], ["info", "信息"], ["logs", "运行日志"], ["settings", "设置"]]
        }
        return map[activeGroup] || map.chat
    }
    property string groupTitle: activeGroup === "chat" ? "对话" : (activeGroup === "work" ? "工作" : (activeGroup === "data" ? "数据" : (activeGroup === "life" ? "生活" : "系统")))
    color: "#f8fbff"
    Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: "#e3ebf7" }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

    ScrollView {
        id: sideScroll
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: ScrollBar {
            id: sideScrollBar
            policy: ScrollBar.AlwaysOn
            width: 5
            contentItem: Rectangle {
                implicitWidth: 4
                radius: 2
                color: sideScrollBar.pressed ? "#2563eb" : "#c7d7ee"
            }
            background: Rectangle { color: "transparent" }
        }
        contentWidth: availableWidth

    ColumnLayout {
        id: sideColumn
        width: sideScroll.availableWidth
        spacing: 0

        Item {
            Layout.fillWidth: true; height: 62
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 16; anchors.rightMargin: 12
                ColumnLayout {
                    spacing: 1
                    Text { text: "HOSHINOUMI"; color: "#1e3a5f"; font.pixelSize: 11; font.bold: true; font.letterSpacing: 1.8 }
                    Text { text: "AGENT CONSOLE"; color: "#9aabc0"; font.pixelSize: 7; font.letterSpacing: 1.2 }
                }
                Item { Layout.fillWidth: true }
                Rectangle { width: 54; height: 21; radius: 10; color: "#ffffff"; border.color: "#dbe8ff"; Text { anchors.centerIn: parent; text: "QT 0.1"; color: "#526982"; font.pixelSize: 8 } }
            }
        }

        RowLayout {
            Layout.leftMargin: 16; Layout.rightMargin: 16; Layout.fillWidth: true
            Layout.topMargin: 2
            Text { text: pane.groupTitle; color: "#9aabc0"; font.pixelSize: 7; font.letterSpacing: 1.2 }
            Item { Layout.fillWidth: true }
            Text { text: pane.groupPages.length + " 个页面"; color: "#a2b2c6"; font.pixelSize: 7 }
        }

        ColumnLayout {
            Layout.leftMargin: 8; Layout.rightMargin: 8; Layout.fillWidth: true
            spacing: 1
            Repeater {
                model: pane.groupPages
                Rectangle {
                    Layout.fillWidth: true
                    height: 29; radius: 6
                    color: pane.activeKey === modelData[0] ? "#eef4ff" : (pageHover.hovered ? "#f4f9ff" : "transparent")
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 8; spacing: 7
                        Text {
                            text: modelData[1]
                            color: pane.activeKey === modelData[0] ? "#1d4ed8" : "#607795"
                            font.pixelSize: 8
                            font.bold: pane.activeKey === modelData[0]
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            visible: modelData[1] === "Agent" || modelData[1] === "Shell"
                            text: "预览"; color: "#b7791f"; font.pixelSize: 6
                            Rectangle { anchors.fill: parent; anchors.margins: -3; radius: 4; color: "#fff8e6"; z: -1 }
                        }
                    }
                    HoverHandler { id: pageHover }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: pane.pageRequested(modelData[0]) }
                }
            }
        }

        Item { height: 5 }

        RowLayout {
            Layout.leftMargin: 16; Layout.rightMargin: 16; Layout.fillWidth: true
            Text { text: "运行中"; color: "#9aabc0"; font.pixelSize: 8; font.letterSpacing: 1.2 }
            Item { Layout.fillWidth: true }
            Rectangle { width: 16; height: 14; radius: 7; color: "#eef4ff"; Text { anchors.centerIn: parent; text: "1"; color: "#2563eb"; font.pixelSize: 7 } }
            Layout.bottomMargin: 5
        }

        Rectangle {
            Layout.leftMargin: 8; Layout.rightMargin: 8; Layout.fillWidth: true; height: 48; radius: 10
            color: "#e7f0ff"; border.color: "#c7dcff"
            RowLayout {
                anchors.fill: parent; anchors.margins: 8; spacing: 8
                Rectangle { width: 30; height: 30; radius: 9; color: "#dbeafe"; Text { anchors.centerIn: parent; text: "A"; color: "#1d4ed8"; font.pixelSize: 13; font.bold: true } }
                ColumnLayout { spacing: 2; Layout.fillWidth: true
                    Text { text: "Agent 运行 #128"; color: "#1e3a5f"; font.pixelSize: 10; font.bold: true }
                    Text { text: "第 3 / 8 步 · 检索工具"; color: "#7d8ca3"; font.pixelSize: 8 }
                }
                Text { text: "运行"; color: "#168b63"; font.pixelSize: 7; font.bold: true }
            }
        }

        Item { height: 10 }

        RowLayout {
            Layout.leftMargin: 16; Layout.rightMargin: 16; Layout.fillWidth: true
            Text { text: "最近会话"; color: "#9aabc0"; font.pixelSize: 8; font.letterSpacing: 1.2 }
            Item { Layout.fillWidth: true }
            Text { text: "+"; color: "#2563eb"; font.pixelSize: 12 }
            Layout.bottomMargin: 4
        }

        Column {
            Layout.leftMargin: 8; Layout.rightMargin: 8
            Layout.fillWidth: true
            height: 45 * clientApp.conversations.length
            spacing: 0
            Repeater {
                model: clientApp.conversations
                delegate: Item {
                    width: parent.width
                    height: 45
                    Rectangle {
                        anchors.fill: parent; radius: 9
                        color: clientApp.activeTarget === modelData.target_id ? "#eef4ff" : (hover.hovered ? "#f8fbff" : "transparent")
                        RowLayout { anchors.fill: parent; anchors.margins: 7; spacing: 8
                            Rectangle { width: 30; height: 30; radius: 9; color: modelData.type === "group" ? "#eef4ff" : "#dbeafe"
                                Text { anchors.centerIn: parent; text: String(modelData.name || "?").slice(0, 1); color: "#1d4ed8"; font.pixelSize: 11; font.bold: true }
                            }
                            ColumnLayout { spacing: 1; Layout.fillWidth: true
                                Text { text: String(modelData.name || modelData.target_id); color: "#1e3a5f"; font.pixelSize: 10; font.bold: true; elide: Text.ElideRight; Layout.fillWidth: true }
                                Text { text: String(modelData.last_message || (modelData.type === "group" ? "群聊" : "私聊")); color: "#8a9bb0"; font.pixelSize: 8; elide: Text.ElideRight; Layout.fillWidth: true }
                            }
                            ColumnLayout { spacing: 2
                                Text { text: String(modelData.updated_at || "").slice(11, 16); color: "#9aabc0"; font.pixelSize: 7 }
                                Rectangle { visible: Number(modelData.unread || 0) > 0; width: 15; height: 14; radius: 7; color: "#2563eb"
                                    Text { anchors.centerIn: parent; text: String(modelData.unread); color: "#ffffff"; font.pixelSize: 7; font.bold: true }
                                }
                            }
                        }
                        HoverHandler { id: hover }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.selectConversation(String(modelData.target_id)) }
                    }
                }
            }
        }

        Text {
            visible: clientApp.conversationsLoading
            Layout.alignment: Qt.AlignHCenter
            text: "加载会话…"; color: "#9aabc0"; font.pixelSize: 8
            Layout.topMargin: 6
        }
        Text {
            visible: !clientApp.conversationsLoading && clientApp.conversations.length === 0
            Layout.alignment: Qt.AlignHCenter
            text: clientApp.conversationsError.length ? clientApp.conversationsError : "暂无会话"
            color: clientApp.conversationsError.length ? "#b91c1c" : "#9aabc0"
            font.pixelSize: 8; Layout.topMargin: 6
        }


    }

    }

            Rectangle {
            Layout.leftMargin: 12; Layout.rightMargin: 12; Layout.fillWidth: true; height: 46; radius: 9
            color: "#ffffff"; border.color: "#e3ebf7"
            ColumnLayout { anchors.fill: parent; anchors.margins: 7; spacing: 1
                RowLayout { spacing: 4
                    Rectangle { width: 5; height: 5; radius: 3; color: "#1f9d6b" }
                    Text { text: "本地后端已连接"; color: "#168b63"; font.pixelSize: 8 }
                    Item { Layout.fillWidth: true }
                    Text { text: "24ms"; color: "#9aabc0"; font.pixelSize: 7; font.family: "Consolas" }
                }
                Text { text: "127.0.0.1:27005 · schema 35"; color: "#9aabc0"; font.pixelSize: 7; font.family: "Consolas" }
            }
        }
        Item { height: 9 }

    }
}
