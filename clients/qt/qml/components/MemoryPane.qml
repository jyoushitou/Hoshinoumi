import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    color: "#f2f7fd"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Text { text: "记忆"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            Text {
                text: clientApp.memoryItems.length + " 条"
                color: "#8a9bb0"; font.pixelSize: 9
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "刷新"
                font.pixelSize: 9
                onClicked: clientApp.loadMemories()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 62; radius: 10
            color: "#ffffff"; border.color: "#dbe8ff"
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 10; spacing: 2
                Text { text: "画像摘要"; color: "#9aabc0"; font.pixelSize: 7 }
                Text {
                    Layout.fillWidth: true
                    text: clientApp.memoryProfile.summary || "暂无画像"
                    color: "#405872"; font.pixelSize: 9
                    wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight
                }
            }
        }

        Text {
            visible: clientApp.memoryLoading
            text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9
        }
        Text {
            visible: clientApp.memoryError.length > 0
            text: clientApp.memoryError; color: "#b91c1c"; font.pixelSize: 9
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 7
            model: clientApp.memoryItems
            delegate: Rectangle {
                width: ListView.view.width
                height: contentColumn.implicitHeight + 20
                radius: 10
                color: "#ffffff"
                border.color: modelData.longterm ? "#c7dcff" : "#e3ebf7"

                ColumnLayout {
                    id: contentColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 11
                    spacing: 4
                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: (modelData.source || "chat") + " · " + (modelData.created_at || "")
                            color: "#a2b2c6"; font.pixelSize: 7
                            elide: Text.ElideRight
                        }
                        Text {
                            visible: !!modelData.longterm
                            text: "长期"
                            color: "#2563eb"; font.pixelSize: 7
                            Rectangle { anchors.fill: parent; anchors.margins: -4; radius: 5; color: "#eef4ff"; z: -1 }
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: modelData.content || ""
                        color: "#314a65"; font.pixelSize: 9
                        wrapMode: Text.Wrap
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: (modelData.tags || []).join(" · ")
                            color: "#9aabc0"; font.pixelSize: 7
                            Layout.fillWidth: true
                        }
                        Button {
                            visible: modelData.id > 0
                            flat: true
                            text: modelData.longterm ? "取消长期" : "设为长期"
                            font.pixelSize: 8
                            palette.buttonText: "#2563eb"
                            onClicked: clientApp.setMemoryLongterm(modelData.id, !modelData.longterm)
                        }
                        Button {
                            flat: true
                            text: "删除"
                            font.pixelSize: 8
                            palette.buttonText: "#b91c1c"
                            onClicked: clientApp.deleteMemory(modelData.id)
                        }
                    }
                }
            }
        }
    }
}
