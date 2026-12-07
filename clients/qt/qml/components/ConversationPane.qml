import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: pane
    property string activeKey: "chat"
    property string activeGroup: "chat"
    property int subnavHeight: 86
    signal pageRequested(string key)
    signal settingsRequested()
    property var groupPages: {
        var map = {
            chat: [["home", "主页"], ["chat", "Chat"], ["code", "Code"], ["agent", "Agent"], ["shell", "Shell"], ["persona", "人设"]],
            work: [["tasks", "任务"], ["logs", "运行日志"], ["files", "文件"]],
            data: [["memory", "记忆"], ["files", "文件"], ["relation", "关系"], ["savings", "存钱"], ["weekly", "周计划"]],
            life: [["persona", "人设"], ["savings", "存钱"], ["weekly", "周计划"], ["info", "信息"]],
            system: [["commands", "命令"], ["info", "信息"], ["logs", "运行日志"], ["settings", "设置"]]
        }
        return map[activeGroup] || map.chat
    }
    function previewText(value) {
        var t = String(value || "").replace(/\s+/g, " ").trim()
        return t.length > 10 ? t.slice(0, 10) + "…" : t
    }
    property string groupTitle: activeGroup === "chat" ? "对话" : (activeGroup === "work" ? "工作" : (activeGroup === "data" ? "数据" : (activeGroup === "life" ? "生活" : "系统")))
    color: "#f8fbff"
    Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: "#e3ebf7" }

    ColumnLayout {
        anchors.fill: parent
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
            Text { text: pane.groupTitle; color: "#9aabc0"; font.pixelSize: 7; font.letterSpacing: 1.2 }
            Item { Layout.fillWidth: true }
            Text { text: pane.groupPages.length + " 个页面"; color: "#a2b2c6"; font.pixelSize: 7 }
            Layout.bottomMargin: 4
        }

        ListView {
            id: subnavList
            Layout.fillWidth: true
            Layout.preferredHeight: pane.subnavHeight
            Layout.minimumHeight: Math.min(pane.subnavHeight, 80)
            clip: true
            spacing: 1
            model: pane.groupPages
            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
                width: 5
                contentItem: Rectangle { implicitWidth: 4; radius: 2; color: "#c7d7ee" }
                background: Rectangle { color: "transparent" }
            }
            delegate: Rectangle {
                width: ListView.view.width
                height: 29; radius: 6
                color: pane.activeKey === modelData[0] ? "#eef4ff" : (pageHover.hovered ? "#f4f9ff" : "transparent")
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 12; spacing: 7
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
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: pane.pageRequested(modelData[0])
                }
            }
        }

        // 设计稿的 side-splitter：上下拖动调整子导航高度
        Item {
            Layout.fillWidth: true
            height: 13
            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.leftMargin: 10; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; height: 1; color: splitHover.hovered ? "#93b7fa" : "#e3ebf7" }
            Rectangle {
                anchors.centerIn: parent
                width: 34; height: 9; radius: 5
                color: splitHover.hovered ? "#93b7fa" : "#e8f1ff"
                Text { anchors.centerIn: parent; text: "⋯"; color: splitHover.hovered ? "#ffffff" : "#6f93c8"; font.pixelSize: 8; font.family: "Consolas" }
            }
            HoverHandler { id: splitHover }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.SizeVerCursor
                property real startSceneY
                property int startHeight
                preventStealing: true
                onPressed: function(mouse) { startSceneY = mapToItem(null, mouse.x, mouse.y).y; startHeight = pane.subnavHeight }
                onPositionChanged: function(mouse) {
                    if (!pressed) return
                    var nowY = mapToItem(null, mouse.x, mouse.y).y
                    pane.subnavHeight = Math.max(80, Math.min(380, startHeight + (nowY - startSceneY)))
                }
            }
        }

        RowLayout {
            Layout.leftMargin: 16; Layout.rightMargin: 16; Layout.fillWidth: true
            Text { text: "最近会话"; color: "#9aabc0"; font.pixelSize: 8; font.letterSpacing: 1.2 }
            Item { Layout.fillWidth: true }
            Text { text: "+"; color: "#2563eb"; font.pixelSize: 12 }
            Layout.bottomMargin: 4
        }

        ListView {
            Layout.leftMargin: 8; Layout.rightMargin: 8
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 0
            model: clientApp.conversations
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            delegate: Item {
                width: ListView.view.width; height: 45
                Rectangle {
                    anchors.fill: parent; radius: 9
                    color: clientApp.activeTarget === modelData.target_id ? "#eef4ff" : (hover.hovered ? "#f8fbff" : "transparent")
                    RowLayout { anchors.fill: parent; anchors.margins: 7; spacing: 8
                        Rectangle { width: 30; height: 30; radius: 9; color: modelData.type === "group" ? "#eef4ff" : "#dbeafe"
                            Text { anchors.centerIn: parent; text: String(modelData.name || "?").slice(0, 1); color: "#1d4ed8"; font.pixelSize: 11; font.bold: true }
                        }
                        ColumnLayout { spacing: 1; Layout.fillWidth: true
                            Text { text: String(modelData.name || modelData.target_id); color: "#1e3a5f"; font.pixelSize: 10; font.bold: true; elide: Text.ElideRight; maximumLineCount: 1; Layout.fillWidth: true }
                            Text { text: pane.previewText(modelData.last_message || (modelData.type === "group" ? "群聊" : "私聊")); color: "#8a9bb0"; font.pixelSize: 8; elide: Text.ElideRight; maximumLineCount: 1; wrapMode: Text.NoWrap; Layout.fillWidth: true }
                        }
                        ColumnLayout { spacing: 2
                            Text { text: String(modelData.updated_at || "").slice(11, 16); color: "#9aabc0"; font.pixelSize: 7 }
                            Rectangle { visible: Number(modelData.unread || 0) > 0; width: 15; height: 14; radius: 7; color: "#2563eb"
                                Text { anchors.centerIn: parent; text: String(modelData.unread); color: "#ffffff"; font.pixelSize: 7; font.bold: true }
                            }
                        }
                    }
                    HoverHandler { id: hover }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            pane.pageRequested("chat")
                            clientApp.selectConversation(String(modelData.target_id))
                        }
                    }
                }
            }
        }

        Text {
            visible: clientApp.conversationsLoading
            Layout.alignment: Qt.AlignHCenter
            text: "加载会话…"; color: "#9aabc0"; font.pixelSize: 8
        }
        Text {
            visible: !clientApp.conversationsLoading && clientApp.conversations.length === 0
            Layout.alignment: Qt.AlignHCenter
            text: clientApp.conversationsError.length ? clientApp.conversationsError : "暂无会话"
            color: clientApp.conversationsError.length ? "#b91c1c" : "#9aabc0"
            font.pixelSize: 8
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
