import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    color: "#f2f7fd"

    property string filterGroup: "全部"
    property var groups: {
        var set = ["全部"]
        var src = clientApp.commandCatalog || []
        for (var i = 0; i < src.length; ++i) {
            var g = String(src[i].group || "其他")
            if (set.indexOf(g) < 0) set.push(g)
        }
        return set
    }
    property var visibleCommands: {
        var src = clientApp.commandCatalog || []
        var q = searchField.text.trim().toLowerCase()
        var out = []
        for (var i = 0; i < src.length; ++i) {
            var row = src[i]
            if (filterGroup !== "全部" && String(row.group || "其他") !== filterGroup) continue
            if (q.length > 0 && (String(row.name || "") + " " + String(row.help || "")).toLowerCase().indexOf(q) < 0) continue
            out.push(row)
        }
        return out
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Text { text: "命令"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            Text { text: clientApp.commandCatalog.length + " 个"; color: "#8a9bb0"; font.pixelSize: 9 }
            Item { Layout.fillWidth: true }
            ConnectionBadge { feature: "commands"; label: "命令" }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadCommands() }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 42; radius: 9
            color: "#ffffff"; border.color: "#dbe8ff"
            RowLayout {
                anchors.fill: parent; anchors.margins: 6; spacing: 6
                Text { text: "!"; color: "#2563eb"; font.pixelSize: 12; font.bold: true }
                TextField {
                    id: commandField
                    Layout.fillWidth: true
                    placeholderText: "命令，例如 status / persona nao"
                    font.pixelSize: 9
                    background: Rectangle { color: "transparent" }
                }
                Button {
                    text: "执行"
                    font.pixelSize: 8
                    onClicked: {
                        var parts = commandField.text.trim().split(/\s+/)
                        var cmd = parts.shift() || ""
                        clientApp.runCommand(cmd, parts.join(" "))
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 110
            radius: 9
            color: "#ffffff"; border.color: "#e3ebf7"
            Flickable {
                anchors.fill: parent; anchors.margins: 10
                contentWidth: width
                contentHeight: resultText.height
                clip: true
                Text {
                    id: resultText
                    width: parent.width
                    text: clientApp.commandResult || (clientApp.commandLoading ? "执行中…" : "执行结果会显示在这里")
                    color: clientApp.commandError.length > 0 ? "#b91c1c" : "#314a65"
                    font.family: "Consolas"
                    font.pixelSize: 9
                    wrapMode: Text.Wrap
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            ComboBox {
                Layout.preferredWidth: 120
                model: groups
                onActivated: filterGroup = currentText
            }
            TextField {
                id: searchField
                Layout.fillWidth: true
                placeholderText: "搜索命令 / 说明"
                font.pixelSize: 9
            }
            Text { text: visibleCommands.length + " 条"; color: "#9aabc0"; font.pixelSize: 8 }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 5
            model: visibleCommands
            delegate: Rectangle {
                width: ListView.view.width
                height: 50; radius: 8
                color: "#ffffff"; border.color: "#e3ebf7"
                RowLayout {
                    anchors.fill: parent; anchors.margins: 10; spacing: 10
                    Text {
                        Layout.preferredWidth: 150
                        text: modelData.name || ""
                        color: "#2563eb"; font.pixelSize: 9; font.bold: true
                    }
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 2
                        Text { Layout.fillWidth: true; text: modelData.help || ""; color: "#526982"; font.pixelSize: 8; elide: Text.ElideRight }
                        Text { text: (modelData.group || "其他") + (modelData.owner ? " · owner" : ""); color: "#a2b2c6"; font.pixelSize: 7 }
                    }
                    Button {
                        flat: true; text: "填入"; font.pixelSize: 7; palette.buttonText: "#2563eb"
                        onClicked: {
                            commandField.text = String(modelData.name || "").replace(/^!/, "")
                            commandField.forceActiveFocus()
                        }
                    }
                }
            }
        }

        Text { visible: clientApp.commandLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.commandError.length > 0; text: clientApp.commandError; color: "#b91c1c"; font.pixelSize: 9 }
    }
}
