import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    color: "#f2f7fd"

    function uptimeText(sec) {
        sec = Math.max(0, Number(sec || 0))
        var h = Math.floor(sec / 3600)
        var m = Math.floor((sec % 3600) / 60)
        return h + "h " + m + "m"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Text { text: "信息"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            Item { Layout.fillWidth: true }
            ConnectionBadge { feature: "info"; label: "信息" }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadInfo() }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 4
            columnSpacing: 10
            rowSpacing: 10

            Rectangle {
                Layout.fillWidth: true; height: 76; radius: 10
                color: "#ffffff"; border.color: "#dbe8ff"
                ColumnLayout { anchors.centerIn: parent; spacing: 2
                    Text { text: "版本"; color: "#9aabc0"; font.pixelSize: 8; Layout.alignment: Qt.AlignHCenter }
                    Text { text: clientApp.infoData.version || "-"; color: "#1e3a5f"; font.pixelSize: 13; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                    Text { text: "schema " + (clientApp.infoData.schema || "-"); color: "#a2b2c6"; font.pixelSize: 7; Layout.alignment: Qt.AlignHCenter }
                }
            }
            Rectangle {
                Layout.fillWidth: true; height: 76; radius: 10
                color: "#ffffff"; border.color: "#dbe8ff"
                ColumnLayout { anchors.centerIn: parent; spacing: 2
                    Text { text: "运行时长"; color: "#9aabc0"; font.pixelSize: 8; Layout.alignment: Qt.AlignHCenter }
                    Text { text: uptimeText(clientApp.infoData.uptime_seconds); color: "#1e3a5f"; font.pixelSize: 13; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                }
            }
            Rectangle {
                Layout.fillWidth: true; height: 76; radius: 10
                color: "#ffffff"; border.color: "#dbe8ff"
                ColumnLayout { anchors.centerIn: parent; spacing: 2
                    Text { text: "数据库"; color: "#9aabc0"; font.pixelSize: 8; Layout.alignment: Qt.AlignHCenter }
                    Text { text: (clientApp.infoData.db.engine || "-") + " · " + (clientApp.infoData.db.tables || 0) + " 表"; color: "#1e3a5f"; font.pixelSize: 11; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                    Text { text: (clientApp.infoData.db.size_mb || 0) + " MB"; color: "#a2b2c6"; font.pixelSize: 7; Layout.alignment: Qt.AlignHCenter }
                }
            }
            Rectangle {
                Layout.fillWidth: true; height: 76; radius: 10
                color: "#ffffff"; border.color: "#dbe8ff"
                ColumnLayout { anchors.centerIn: parent; spacing: 2
                    Text { text: "QQ / NapCat"; color: "#9aabc0"; font.pixelSize: 8; Layout.alignment: Qt.AlignHCenter }
                    Text { text: clientApp.infoData.napcat.connected ? "已连接" : "未连接"; color: clientApp.infoData.napcat.connected ? "#168b63" : "#b7791f"; font.pixelSize: 11; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                    Text { text: "端口 " + (clientApp.infoData.napcat.port || 0); color: "#a2b2c6"; font.pixelSize: 7; Layout.alignment: Qt.AlignHCenter }
                }
            }
        }

        Text { text: "数据统计"; color: "#526982"; font.pixelSize: 10; font.bold: true; Layout.topMargin: 4 }
        GridLayout {
            Layout.fillWidth: true
            columns: 6
            columnSpacing: 8
            Repeater {
                model: [
                    { label: "图片", value: clientApp.infoData.stats.images || 0 },
                    { label: "对话", value: clientApp.infoData.stats.memories || 0 },
                    { label: "事件", value: clientApp.infoData.stats.events || 0 },
                    { label: "日志", value: clientApp.infoData.stats.logs || 0 },
                    { label: "关键词", value: clientApp.infoData.stats.keywords || 0 },
                    { label: "AI 回复", value: clientApp.infoData.stats.ai_responses || 0 }
                ]
                Rectangle {
                    Layout.fillWidth: true; height: 54; radius: 9
                    color: "#ffffff"; border.color: "#e3ebf7"
                    ColumnLayout { anchors.centerIn: parent; spacing: 1
                        Text { text: modelData.label; color: "#9aabc0"; font.pixelSize: 7; Layout.alignment: Qt.AlignHCenter }
                        Text { text: modelData.value; color: "#1e3a5f"; font.pixelSize: 13; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                    }
                }
            }
        }

        Text { text: "能力 / 备份"; color: "#526982"; font.pixelSize: 10; font.bold: true; Layout.topMargin: 4 }
        Rectangle {
            Layout.fillWidth: true; height: 92; radius: 10
            color: "#ffffff"; border.color: "#e3ebf7"
            RowLayout { anchors.fill: parent; anchors.margins: 14; spacing: 18
                Text { text: "DeepSeek " + (clientApp.infoData.deepseek ? "✓" : "—"); color: clientApp.infoData.deepseek ? "#168b63" : "#a2b2c6"; font.pixelSize: 9 }
                Text { text: "豆包 " + (clientApp.infoData.doubao ? "✓" : "—"); color: clientApp.infoData.doubao ? "#168b63" : "#a2b2c6"; font.pixelSize: 9 }
                Text { text: "CLIP " + (clientApp.infoData.clip ? "✓" : "—"); color: clientApp.infoData.clip ? "#168b63" : "#a2b2c6"; font.pixelSize: 9 }
                Rectangle { width: 1; height: 20; color: "#eef3fb" }
                Text { text: "备份 " + (clientApp.infoData.backup.kept || 0) + " 份 · " + (clientApp.infoData.backup.size_mb || 0) + " MB"; color: "#526982"; font.pixelSize: 9 }
                Item { Layout.fillWidth: true }
                Text { text: clientApp.infoData.backup.last_at || "暂无备份"; color: "#a2b2c6"; font.pixelSize: 7 }
            }
        }

        Text { visible: clientApp.infoLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.infoError.length > 0; text: clientApp.infoError; color: "#b91c1c"; font.pixelSize: 9 }
        Item { Layout.fillHeight: true }
    }
}
