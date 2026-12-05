import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    color: "#f2f7fd"

    function money(cents) { return "¥ " + Number((cents || 0) / 100).toFixed(2) }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                spacing: 2
                Text { text: "存钱"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
                Text { text: "资产总览 / 账户 / 定期 / 基金"; color: "#8a9bb0"; font.pixelSize: 8 }
            }
            Item { Layout.fillWidth: true }
            ConnectionBadge { feature: "savings"; label: "存钱" }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadSavings() }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 112; radius: 12
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#3b82f6" }
                GradientStop { position: 1.0; color: "#1d4ed8" }
            }
            Rectangle {
                width: 180; height: 180; radius: 90
                color: "#ffffff"; opacity: 0.06
                anchors.right: parent.right; anchors.rightMargin: -50; anchors.verticalCenter: parent.verticalCenter
            }
            RowLayout {
                anchors.fill: parent; anchors.margins: 18
                ColumnLayout {
                    spacing: 2
                    Text { text: "总资产"; color: "#dbeafe"; font.pixelSize: 9 }
                    Text { text: money(clientApp.savingsOverview.total_cents); color: "#ffffff"; font.pixelSize: 30; font.bold: true }
                    Rectangle {
                        height: 22; radius: 11
                        width: availableLabel.implicitWidth + 20
                        color: "#22ffffff"
                        Text {
                            id: availableLabel
                            anchors.centerIn: parent
                            text: "可用 " + money(clientApp.savingsOverview.available_cents)
                            color: "#eaf2ff"; font.pixelSize: 8
                        }
                    }
                }
                Item { Layout.fillWidth: true }
                ColumnLayout {
                    spacing: 2
                    Text { text: "账户数"; color: "#dbeafe"; font.pixelSize: 8; Layout.alignment: Qt.AlignRight }
                    Text { text: clientApp.savingsAccounts.length; color: "#ffffff"; font.pixelSize: 18; font.bold: true; Layout.alignment: Qt.AlignRight }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Repeater {
                model: [
                    { label: "可用", value: clientApp.savingsOverview.available_cents || 0, dot: "#2563eb" },
                    { label: "定期", value: clientApp.savingsOverview.fixed_cents || 0, dot: "#7c3aed" },
                    { label: "基金", value: clientApp.savingsOverview.funds_cents || 0, dot: "#0891b2" },
                    { label: "冻结", value: clientApp.savingsOverview.frozen_cents || 0, dot: "#d97706" }
                ]
                Rectangle {
                    Layout.fillWidth: true
                    height: 64; radius: 10
                    color: "#ffffff"; border.color: "#dbe8ff"
                    RowLayout {
                        anchors.fill: parent; anchors.margins: 12; spacing: 8
                        Rectangle { width: 7; height: 7; radius: 4; color: modelData.dot }
                        ColumnLayout {
                            spacing: 2
                            Text { text: modelData.label; color: "#9aabc0"; font.pixelSize: 8 }
                            Text { text: money(modelData.value); color: "#1e3a5f"; font.pixelSize: 13; font.bold: true }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 2
            Text { text: "明细"; color: "#526982"; font.pixelSize: 10; font.bold: true }
            Item { Layout.fillWidth: true }
        }

        TabBar {
            id: savingsTabs
            Layout.fillWidth: true
            height: 38
            background: Rectangle { color: "#ffffff"; radius: 8; border.color: "#e3ebf7" }
            TabButton {
                text: "账户"; font.pixelSize: 8
                background: Rectangle { radius: 6; color: parent.checked ? "#eef4ff" : "transparent"; anchors.margins: 4 }
                contentItem: Text { text: parent.text; color: parent.checked ? "#2563eb" : "#607795"; font.pixelSize: 8; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }
            TabButton {
                text: "定期"; font.pixelSize: 8
                background: Rectangle { radius: 6; color: parent.checked ? "#eef4ff" : "transparent"; anchors.margins: 4 }
                contentItem: Text { text: parent.text; color: parent.checked ? "#2563eb" : "#607795"; font.pixelSize: 8; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }
            TabButton {
                text: "基金"; font.pixelSize: 8
                background: Rectangle { radius: 6; color: parent.checked ? "#eef4ff" : "transparent"; anchors.margins: 4 }
                contentItem: Text { text: parent.text; color: parent.checked ? "#2563eb" : "#607795"; font.pixelSize: 8; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }
            TabButton {
                text: "冻结"; font.pixelSize: 8
                background: Rectangle { radius: 6; color: parent.checked ? "#eef4ff" : "transparent"; anchors.margins: 4 }
                contentItem: Text { text: parent.text; color: parent.checked ? "#2563eb" : "#607795"; font.pixelSize: 8; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: savingsTabs.currentIndex

            ListView {
                clip: true; spacing: 6
                model: clientApp.savingsAccounts
                delegate: Rectangle {
                    width: ListView.view.width; height: 54; radius: 8
                    color: "#ffffff"; border.color: "#e3ebf7"
                    RowLayout {
                        anchors.fill: parent; anchors.margins: 12; spacing: 10
                        Rectangle { width: 28; height: 28; radius: 8; color: "#eef4ff"
                            Text { anchors.centerIn: parent; text: String(modelData.account || "账").slice(0, 1); color: "#2563eb"; font.pixelSize: 10; font.bold: true }
                        }
                        Text { text: modelData.account || ""; color: "#314a65"; font.pixelSize: 9; Layout.fillWidth: true }
                        Text { text: "¥ " + Number((modelData.balance_cents || 0) / 100).toFixed(2); color: "#1e3a5f"; font.pixelSize: 12; font.bold: true }
                    }
                }
            }

            ListView {
                clip: true; spacing: 6
                model: clientApp.savingsFixed
                delegate: Rectangle {
                    width: ListView.view.width; height: 64; radius: 8
                    color: "#ffffff"; border.color: "#e3ebf7"
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 10; spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: modelData.name || "定期存款"; color: "#314a65"; font.pixelSize: 9; Layout.fillWidth: true }
                            Text { text: modelData.status || ""; color: "#7c3aed"; font.pixelSize: 7 }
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
                    width: ListView.view.width; height: 64; radius: 8
                    color: "#ffffff"; border.color: "#e3ebf7"
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 10; spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: (modelData.name || "") + " " + (modelData.code || ""); color: "#314a65"; font.pixelSize: 9; Layout.fillWidth: true }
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
                    width: ListView.view.width; height: 54; radius: 8
                    color: "#ffffff"; border.color: "#e3ebf7"
                    RowLayout {
                        anchors.fill: parent; anchors.margins: 12
                        Text { text: modelData.reason || modelData.name || "冻结"; color: "#607795"; font.pixelSize: 9; Layout.fillWidth: true }
                        Text { text: "¥ " + Number((modelData.amount_cents || 0) / 100).toFixed(2); color: "#d97706"; font.pixelSize: 11; font.bold: true }
                    }
                }
            }
        }

        Text { visible: clientApp.savingsLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.savingsError.length > 0; text: clientApp.savingsError; color: "#b91c1c"; font.pixelSize: 9 }
    }
}
