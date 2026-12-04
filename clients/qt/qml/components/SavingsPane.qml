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
            Text { text: "存钱"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            Item { Layout.fillWidth: true }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadSavings() }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 118; radius: 12
            color: "#2563eb"
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 18; spacing: 3
                Text { text: "总资产"; color: "#dbeafe"; font.pixelSize: 9 }
                Text {
                    text: "¥ " + Number((clientApp.savingsOverview.total_cents || 0) / 100).toFixed(2)
                    color: "#ffffff"; font.pixelSize: 34; font.bold: true
                }
                Text {
                    text: "可用 ¥ " + Number((clientApp.savingsOverview.available_cents || 0) / 100).toFixed(2)
                    color: "#dbeafe"; font.pixelSize: 8
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Repeater {
                model: [
                    { label: "可用", value: clientApp.savingsOverview.available_cents || 0 },
                    { label: "定期", value: clientApp.savingsOverview.fixed_cents || 0 },
                    { label: "基金", value: clientApp.savingsOverview.funds_cents || 0 },
                    { label: "冻结", value: clientApp.savingsOverview.frozen_cents || 0 }
                ]
                Rectangle {
                    Layout.fillWidth: true
                    height: 66; radius: 10
                    color: "#ffffff"; border.color: "#dbe8ff"
                    ColumnLayout {
                        anchors.centerIn: parent; spacing: 2
                        Text { text: modelData.label; color: "#9aabc0"; font.pixelSize: 8; Layout.alignment: Qt.AlignHCenter }
                        Text {
                            text: "¥ " + Number(modelData.value / 100).toFixed(2)
                            color: "#1e3a5f"; font.pixelSize: 13; font.bold: true
                            Layout.alignment: Qt.AlignHCenter
                        }
                    }
                }
            }
        }

        Text { visible: clientApp.savingsLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.savingsError.length > 0; text: clientApp.savingsError; color: "#b91c1c"; font.pixelSize: 9 }

        Text { text: "目标"; color: "#526982"; font.pixelSize: 11; font.bold: true; Layout.topMargin: 4 }
        Rectangle {
            Layout.fillWidth: true
            height: 90; radius: 10
            color: "#ffffff"; border.color: "#e3ebf7"
            Text {
                anchors.centerIn: parent
                text: clientApp.savingsGoals.length === 0 ? "还没有存钱目标" : ""
                color: "#a2b2c6"; font.pixelSize: 9
            }
            ListView {
                anchors.fill: parent; anchors.margins: 8
                model: clientApp.savingsGoals
                delegate: Text { text: modelData.name || modelData.title || ""; color: "#314a65"; font.pixelSize: 9 }
            }
        }
        Item { Layout.fillHeight: true }
    }
}
