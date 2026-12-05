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
            ConnectionBadge { feature: "savings"; label: "存钱" }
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

        TabBar {
            id: savingsTabs
            Layout.fillWidth: true
            TabButton { text: "账户" }
            TabButton { text: "定期" }
            TabButton { text: "基金" }
            TabButton { text: "冻结" }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: savingsTabs.currentIndex

            ListView {
                clip: true; spacing: 6
                model: clientApp.savingsAccounts
                delegate: Rectangle {
                    width: ListView.view.width; height: 52; radius: 9
                    color: "#ffffff"; border.color: "#e3ebf7"
                    RowLayout {
                        anchors.fill: parent; anchors.margins: 12
                        Text { text: modelData.account || ""; color: "#314a65"; font.pixelSize: 10; Layout.fillWidth: true }
                        Text { text: "¥ " + Number((modelData.balance_cents || 0) / 100).toFixed(2); color: "#1e3a5f"; font.pixelSize: 12; font.bold: true }
                    }
                }
            }

            ListView {
                clip: true; spacing: 6
                model: clientApp.savingsFixed
                delegate: Rectangle {
                    width: ListView.view.width; height: 62; radius: 9
                    color: "#ffffff"; border.color: "#e3ebf7"
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 10; spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: modelData.name || "定期存款"; color: "#314a65"; font.pixelSize: 10; Layout.fillWidth: true }
                            Text { text: modelData.status || ""; color: "#2563eb"; font.pixelSize: 8 }
                        }
                        Text {
                            text: "本金 ¥ " + Number((modelData.principal_cents || 0) / 100).toFixed(2)
                                  + " · 利率 " + Number((modelData.rate_bps || 0) / 100).toFixed(2) + "%"
                                  + " · 到期 " + (modelData.matures_at || "")
                            color: "#8a9bb0"; font.pixelSize: 8
                        }
                    }
                }
            }

            ListView {
                clip: true; spacing: 6
                model: clientApp.savingsFunds
                delegate: Rectangle {
                    width: ListView.view.width; height: 62; radius: 9
                    color: "#ffffff"; border.color: "#e3ebf7"
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 10; spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: (modelData.name || "") + " " + (modelData.code || ""); color: "#314a65"; font.pixelSize: 10; Layout.fillWidth: true }
                            Text { text: "¥ " + Number((modelData.value_cents || 0) / 100).toFixed(2); color: "#1e3a5f"; font.pixelSize: 11; font.bold: true }
                        }
                        Text { text: "份额 " + Number(modelData.shares || 0).toFixed(2) + " · " + (modelData.kind || "fund"); color: "#8a9bb0"; font.pixelSize: 8 }
                    }
                }
            }

            ListView {
                clip: true; spacing: 6
                model: clientApp.savingsFrozen
                delegate: Rectangle {
                    width: ListView.view.width; height: 52; radius: 9
                    color: "#ffffff"; border.color: "#e3ebf7"
                    Text {
                        anchors.fill: parent; anchors.margins: 12
                        text: (modelData.reason || modelData.name || "冻结") + "  ¥ " + Number((modelData.amount_cents || 0) / 100).toFixed(2)
                        color: "#314a65"; font.pixelSize: 9
                    }
                }
            }
        }
    }
}
