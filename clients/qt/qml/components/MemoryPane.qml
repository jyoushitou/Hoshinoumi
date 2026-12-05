import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    color: "#f2f7fd"

    property bool recentOnly: false
    property var visibleMemories: {
        var src = clientApp.memoryItems || []
        if (!recentOnly) return src
        var cutoff = Date.now() - 7 * 86400000
        var out = []
        for (var i = 0; i < src.length; ++i) {
            var d = new Date(String(src[i].created_at || "").replace(" ", "T"))
            if (isNaN(d.getTime()) || d.getTime() >= cutoff) out.push(src[i])
        }
        return out
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Text { text: "记忆"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            Text { text: (clientApp.memoryStats.total || clientApp.memoryItems.length) + " 条"; color: "#8a9bb0"; font.pixelSize: 9 }
            Item { Layout.fillWidth: true }
            ConnectionBadge { feature: "memory"; label: "记忆" }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadMemories() }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Repeater {
                model: [
                    { label: "记忆总数", value: clientApp.memoryStats.total || clientApp.memoryItems.length, sub: "全部条目" },
                    { label: "长期记忆", value: clientApp.memoryStats.longterm || 0, sub: "已写入" },
                    { label: "会话 target", value: clientApp.memoryStats.targets || 0, sub: "记忆来源" }
                ]
                Rectangle {
                    Layout.fillWidth: true
                    height: 70; radius: 10
                    color: "#ffffff"; border.color: "#dbe8ff"
                    ColumnLayout {
                        anchors.centerIn: parent; spacing: 2
                        Text { text: modelData.label; color: "#9aabc0"; font.pixelSize: 8; Layout.alignment: Qt.AlignHCenter }
                        Text { text: modelData.value; color: "#1e3a5f"; font.pixelSize: 18; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                        Text { text: modelData.sub; color: "#a2b2c6"; font.pixelSize: 7; Layout.alignment: Qt.AlignHCenter }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 2
            Text { text: "最近记忆"; color: "#526982"; font.pixelSize: 10; font.bold: true }
            Item { Layout.fillWidth: true }
            Button {
                flat: true
                text: recentOnly ? "最近 7 天" : "全部"
                font.pixelSize: 8
                palette.buttonText: "#2563eb"
                onClicked: recentOnly = !recentOnly
            }
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: width
            contentHeight: memoryGrid.height
            ScrollBar.vertical: ScrollBar {}

            GridLayout {
                id: memoryGrid
                width: parent.width
                columns: 2
                columnSpacing: 8
                rowSpacing: 8

                Repeater {
                    model: visibleMemories
                    delegate: Rectangle {
                        Layout.fillWidth: true
                        height: cardColumn.implicitHeight + 20
                        radius: 9
                        color: "#ffffff"
                        border.color: modelData.longterm ? "#c7dcff" : "#e3ebf7"

                        ColumnLayout {
                            id: cardColumn
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 10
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
                                color: "#526982"; font.pixelSize: 9
                                wrapMode: Text.Wrap
                                maximumLineCount: 4
                                elide: Text.ElideRight
                            }

                            Flow {
                                Layout.fillWidth: true
                                spacing: 4
                                Repeater {
                                    model: modelData.tags || []
                                    Rectangle {
                                        height: 16; radius: 5
                                        width: tagLabel.implicitWidth + 10
                                        color: "#f3efff"; border.color: "#e4dcff"
                                        Text { id: tagLabel; anchors.centerIn: parent; text: modelData; color: "#6d4fd6"; font.pixelSize: 7 }
                                    }
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                Item { Layout.fillWidth: true }
                                Button {
                                    visible: modelData.id > 0
                                    flat: true
                                    text: modelData.longterm ? "取消长期" : "设为长期"
                                    font.pixelSize: 7
                                    palette.buttonText: "#2563eb"
                                    onClicked: clientApp.setMemoryLongterm(modelData.id, !modelData.longterm)
                                }
                                Button {
                                    flat: true
                                    text: "删除"
                                    font.pixelSize: 7
                                    palette.buttonText: "#b91c1c"
                                    onClicked: clientApp.deleteMemory(modelData.id)
                                }
                            }
                        }
                    }
                }
            }
        }

        Text {
            visible: !clientApp.memoryLoading && visibleMemories.length === 0
            Layout.alignment: Qt.AlignHCenter
            text: recentOnly ? "最近 7 天没有记忆" : "还没有记忆"
            color: "#a2b2c6"; font.pixelSize: 9
        }
        Text { visible: clientApp.memoryLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.memoryError.length > 0; text: clientApp.memoryError; color: "#b91c1c"; font.pixelSize: 9 }
    }
}
