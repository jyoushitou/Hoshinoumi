import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    color: "#f2f7fd"

    function money(cents) { return "¥ " + Number((cents || 0) / 100).toFixed(2) }

    Popup {
        id: addDialog
        modal: true
        width: 420
        height: 360
        x: (parent.width - width) / 2
        y: (parent.height - height) / 2
        padding: 0
        background: Rectangle { radius: 10; color: "#f8fbff"; border.color: "#c7dcff" }
        contentItem: ColumnLayout {
            anchors.fill: parent; anchors.margins: 16; spacing: 7
            RowLayout {
                Layout.fillWidth: true
                Text { text: "记一笔"; color: "#1e3a5f"; font.pixelSize: 14; font.bold: true }
                Item { Layout.fillWidth: true }
                PersonaActionButton { text: "关闭"; onClicked: addDialog.close() }
            }
            Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
            Text { text: "类型"; color: "#8a9bb0"; font.pixelSize: 8 }
            ComboBox {
                id: addKind
                Layout.fillWidth: true
                model: ["expense", "income", "saving"]
                font.pixelSize: 8
                background: Rectangle { radius: 6; color: "#ffffff"; border.color: "#dbe8ff" }
            }
            Text { text: "账户"; color: "#8a9bb0"; font.pixelSize: 8 }
            TextField {
                id: addAccount
                Layout.fillWidth: true
                placeholderText: "银行卡 / 微信 / 支付宝 / 现金"
                font.pixelSize: 9
                color: "#314a65"
                background: Rectangle { radius: 6; color: "#ffffff"; border.color: addAccount.activeFocus ? "#93b7fa" : "#dbe8ff" }
            }
            Text { text: "金额（元）"; color: "#8a9bb0"; font.pixelSize: 8 }
            TextField {
                id: addAmount
                Layout.fillWidth: true
                placeholderText: "例如 25.50"
                font.pixelSize: 9
                color: "#314a65"
                validator: DoubleValidator { bottom: 0.01; decimals: 2 }
                background: Rectangle { radius: 6; color: "#ffffff"; border.color: addAmount.activeFocus ? "#93b7fa" : "#dbe8ff" }
            }
            RowLayout {
                Layout.fillWidth: true
                TextField { id: addCategory; Layout.fillWidth: true; placeholderText: "分类（可选）"; font.pixelSize: 8; background: Rectangle { radius: 6; color: "#ffffff"; border.color: "#dbe8ff" } }
                TextField { id: addNote; Layout.fillWidth: true; placeholderText: "备注（可选）"; font.pixelSize: 8; background: Rectangle { radius: 6; color: "#ffffff"; border.color: "#dbe8ff" } }
            }
            Item { Layout.fillHeight: true }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button {
                    text: "保存"
                    Layout.preferredWidth: 70; Layout.preferredHeight: 28
                    enabled: addAccount.text.trim().length > 0 && addAmount.text.trim().length > 0
                    background: Rectangle { radius: 6; color: parent.enabled ? "#2563eb" : "#a9c6f5" }
                    contentItem: Text { text: "保存"; color: "#ffffff"; font.pixelSize: 8; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: {
                        clientApp.addSavingsEntry(addKind.currentText, addAccount.text, addAmount.text, addCategory.text, addNote.text)
                        addAccount.text = ""; addAmount.text = ""; addCategory.text = ""; addNote.text = ""
                        addDialog.close()
                    }
                }
            }
        }
    }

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
            PersonaActionButton { text: "记一笔"; onClicked: addDialog.open() }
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
                    { label: "可用余额", value: clientApp.savingsOverview.available_cents || 0, dot: "#2563eb" },
                    { label: "冻结 / 预留", value: clientApp.savingsOverview.frozen_cents || 0, dot: "#d97706" },
                    { label: "定期存款", value: clientApp.savingsOverview.fixed_cents || 0, dot: "#7c3aed" },
                    { label: "总资产", value: clientApp.savingsOverview.total_cents || 0, dot: "#0891b2" }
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

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 214
            radius: 10
            color: "#ffffff"; border.color: "#e3ebf7"
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 14; spacing: 6
                RowLayout {
                    Layout.fillWidth: true
                    Text { text: "每月流水"; color: "#314a65"; font.pixelSize: 10; font.bold: true }
                    Text { text: "近 6 月"; color: "#a2b2c6"; font.pixelSize: 7 }
                    Item { Layout.fillWidth: true }
                    Text { text: "收入 / 支出 / 结余"; color: "#a2b2c6"; font.pixelSize: 7 }
                }
                Canvas {
                    id: flowCanvas
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    property var rows: clientApp.savingsMonthly
                    onRowsChanged: requestPaint()
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)
                        var pad = 18
                        var plotW = width - pad * 2
                        var plotH = height - 30
                        if (!rows || rows.length === 0) {
                            ctx.fillStyle = "#a2b2c6"
                            ctx.font = "10px sans-serif"
                            ctx.fillText("暂无流水数据", pad, height / 2)
                            return
                        }
                        var maxV = 1
                        for (var i = 0; i < rows.length; ++i)
                            maxV = Math.max(maxV, Number(rows[i].income_cents || 0), Number(rows[i].expense_cents || 0))
                        var gap = plotW / rows.length
                        var barW = Math.max(4, gap * 0.18)
                        ctx.strokeStyle = "#eef3fb"; ctx.lineWidth = 1
                        for (var g = 0; g <= 3; ++g) {
                            var gy = pad + plotH * g / 3
                            ctx.beginPath(); ctx.moveTo(pad, gy); ctx.lineTo(width - pad, gy); ctx.stroke()
                        }
                        var points = []
                        for (var j = 0; j < rows.length; ++j) {
                            var cx = pad + gap * j + gap / 2
                            var ih = plotH * Number(rows[j].income_cents || 0) / maxV
                            var eh = plotH * Number(rows[j].expense_cents || 0) / maxV
                            ctx.fillStyle = "#3b82f6"
                            ctx.fillRect(cx - barW - 2, pad + plotH - ih, barW, ih)
                            ctx.fillStyle = "#fca5a5"
                            ctx.fillRect(cx + 2, pad + plotH - eh, barW, eh)
                            var net = Number(rows[j].income_cents || 0) - Number(rows[j].expense_cents || 0)
                            points.push({ x: cx, y: pad + plotH - (net > 0 ? Math.min(plotH, plotH * net / maxV) : 0) })
                            ctx.fillStyle = "#a2b2c6"
                            ctx.font = "8px sans-serif"
                            ctx.fillText(String(rows[j].month || "").slice(5), cx - 6, height - 4)
                        }
                        ctx.strokeStyle = "#1f9d6b"; ctx.lineWidth = 1.5
                        ctx.beginPath()
                        for (var k = 0; k < points.length; ++k) {
                            if (k === 0) ctx.moveTo(points[k].x, points[k].y)
                            else ctx.lineTo(points[k].x, points[k].y)
                        }
                        ctx.stroke()
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 128
            radius: 10
            color: "#ffffff"; border.color: "#e3ebf7"
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 14; spacing: 6
                RowLayout {
                    Layout.fillWidth: true
                    Text { text: "存钱目标"; color: "#314a65"; font.pixelSize: 10; font.bold: true }
                    Text { text: clientApp.savingsGoals.length + " 个"; color: "#a2b2c6"; font.pixelSize: 7 }
                    Item { Layout.fillWidth: true }
                }
                Text {
                    visible: clientApp.savingsGoals.length === 0
                    text: "暂无存钱目标"
                    color: "#a2b2c6"; font.pixelSize: 9
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: clientApp.savingsGoals
                        Rectangle {
                            Layout.fillWidth: true
                            height: 66; radius: 8
                            color: "#f8fbff"; border.color: "#dbe8ff"
                            ColumnLayout {
                                anchors.fill: parent; anchors.margins: 9; spacing: 3
                                Text { text: modelData.name || "目标"; color: "#314a65"; font.pixelSize: 9; font.bold: true }
                                Text { text: "¥ " + Number((modelData.saved_cents || 0) / 100).toFixed(2) + " / ¥ " + Number((modelData.target_cents || 0) / 100).toFixed(2); color: "#2563eb"; font.pixelSize: 9 }
                                Rectangle {
                                    Layout.fillWidth: true; height: 4; radius: 2; color: "#e8effa"
                                    Rectangle { width: parent.width * Math.min(1, Number(modelData.saved_cents || 0) / Math.max(1, Number(modelData.target_cents || 1))); height: parent.height; radius: 2; color: "#2563eb" }
                                }
                            }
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
