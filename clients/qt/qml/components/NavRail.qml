import QtQuick
import QtQuick.Layouts

Rectangle {
    id: rail
    property string activeKey: "chat"
    signal pageRequested(string key)
    color: "#ffffff"
    Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: "#e3ebf7" }

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 13
        anchors.bottomMargin: 11
        spacing: 0

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 38; height: 38; radius: 12
            color: "#eef4ff"; border.color: "#dbe8ff"
            Text { anchors.centerIn: parent; text: "H"; color: "#1d4ed8"; font.pixelSize: 17; font.bold: true }
            Layout.bottomMargin: 16
        }
        Repeater {
            model: [
                { key: "chat", icon: "chat", title: "会话" },
                { key: "agent", icon: "work", title: "Agent" },
                { key: "tasks", icon: "system", title: "任务" },
                { key: "memory", icon: "memory", title: "记忆" },
                { key: "relation", icon: "relation", title: "关系" },
                { key: "savings", icon: "savings", title: "存钱" },
                { key: "weekly", icon: "weekly", title: "周计划" },
                { key: "info", icon: "info", title: "信息" },
                { key: "persona", icon: "persona", title: "人设" },
                { key: "files", icon: "data", title: "文件" },
                { key: "tools", icon: "life", title: "工具" }
            ]
            Item {
                Layout.alignment: Qt.AlignHCenter
                width: 52; height: 42
                Rectangle {
                    width: 40; height: 40; radius: 9; anchors.centerIn: parent
                    color: rail.activeKey === modelData.key ? "#eef4ff" : (hover.hovered ? "#f4f9ff" : "transparent")
                    Rectangle {
                        visible: rail.activeKey === modelData.key
                        width: 3; height: 18; radius: 2; color: "#2563eb"
                        anchors.left: parent.left; anchors.leftMargin: -6; anchors.verticalCenter: parent.verticalCenter
                    }
                    Image {
                        anchors.centerIn: parent
                        width: 17; height: 17
                        sourceSize.width: 34; sourceSize.height: 34
                        smooth: true
                        source: "qrc:/assets/nav/" + modelData.icon + (rail.activeKey === modelData.key ? "_on" : "") + ".svg"
                    }
                    HoverHandler { id: hover }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: rail.pageRequested(modelData.key) }
                }
                Text {
                    anchors.left: parent.right; anchors.leftMargin: 3; anchors.verticalCenter: parent.verticalCenter
                    text: modelData.title; color: "#7d8ca3"; font.pixelSize: 8
                    visible: false
                }
            }
        }

        Item { Layout.fillHeight: true }

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 31; height: 22; radius: 6; color: "#f0fdf7"
            Row { anchors.centerIn: parent; spacing: 3
                Rectangle { width: 5; height: 5; radius: 3; color: "#1f9d6b"; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "35"; color: "#168b63"; font.pixelSize: 7; font.family: "Consolas" }
            }
            Layout.bottomMargin: 5
        }
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 30; height: 30; radius: 8; color: "#f8fbff"; border.color: "#e3ebf7"
            Text { anchors.centerIn: parent; text: "≡"; color: "#7d8ca3"; font.pixelSize: 12 }
            Layout.bottomMargin: 5
        }
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 32; height: 32; radius: 16
            color: "#dbeafe"; border.color: "#ffffff"; border.width: 2
            gradient: Gradient {
                GradientStop { position: 0; color: "#dbeafe" }
                GradientStop { position: 1; color: "#93c5fd" }
            }
            Text { anchors.centerIn: parent; text: "J"; color: "#1e3a5f"; font.pixelSize: 11; font.bold: true }
            Rectangle { width: 8; height: 8; radius: 4; color: "#1f9d6b"; border.color: "#ffffff"; border.width: 2
                anchors.right: parent.right; anchors.rightMargin: -1; anchors.bottom: parent.bottom; anchors.bottomMargin: -1 }
            Layout.bottomMargin: 2
        }
    }
}