import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: page
    color: "#f2f7fd"
    property var collapsedGroups: ({})
    property var groups: {
        var src = clientApp.commandCatalog || []
        var q = searchField.text.trim().toLowerCase()
        var map = {}
        for (var i = 0; i < src.length; ++i) {
            var row = src[i]
            if (q.length > 0 && (String(row.name || "") + " " + String(row.help || "")).toLowerCase().indexOf(q) < 0) continue
            var g = String(row.group || "其他")
            if (!map[g]) map[g] = { name: g, items: [] }
            map[g].items.push(row)
        }
        var out = []
        for (var key in map) out.push(map[key])
        out.sort(function(a, b) { return a.name.localeCompare(b.name) })
        return out
    }

    function expanded(groupName) {
        if (searchField.text.trim().length > 0) return true
        return collapsedGroups[groupName] === false
    }
    function toggleGroup(groupName) {
        var next = {}
        for (var key in collapsedGroups) next[key] = collapsedGroups[key]
        next[groupName] = collapsedGroups[groupName] === false
        collapsedGroups = next
    }
    function setAll(open) {
        var next = {}
        for (var i = 0; i < groups.length; ++i) next[groups[i].name] = !open
        collapsedGroups = next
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
            PersonaActionButton { text: "全部展开"; onClicked: page.setAll(true) }
            PersonaActionButton { text: "全部折叠"; onClicked: page.setAll(false) }
            PersonaActionButton { text: "刷新"; onClicked: clientApp.loadCommands() }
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
                    color: "#314a65"
                    background: Rectangle { color: "transparent" }
                }
                Button {
                    text: "执行"
                    font.pixelSize: 8
                    Layout.preferredWidth: 62; Layout.preferredHeight: 30
                    background: Rectangle { radius: 6; color: parent.down ? "#1d4ed8" : "#2563eb" }
                    contentItem: Text { text: "执行"; color: "#ffffff"; font.pixelSize: 8; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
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
            Layout.preferredHeight: 200
            radius: 9
            color: "#ffffff"; border.color: "#e3ebf7"
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 10; spacing: 4
                RowLayout {
                    Layout.fillWidth: true
                    Text { text: "执行结果"; color: "#9aabc0"; font.pixelSize: 7 }
                    Item { Layout.fillWidth: true }
                    Text { text: clientApp.commandResult.length > 0 ? clientApp.commandResult.split("\n").length + " 行" : ""; color: "#b6c2d0"; font.pixelSize: 7 }
                }
                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                    TextArea {
                        id: resultArea
                        readOnly: true
                        selectByMouse: true
                        wrapMode: TextArea.Wrap
                        font.family: "Consolas"
                        font.pixelSize: 9
                        color: clientApp.commandError.length > 0 ? "#b91c1c" : "#314a65"
                        text: clientApp.commandResult || (clientApp.commandLoading ? "执行中…" : "执行结果会显示在这里")
                        background: Rectangle { color: "transparent" }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            TextField {
                id: searchField
                Layout.fillWidth: true
                Layout.preferredHeight: 30
                placeholderText: "搜索命令 / 说明"
                font.pixelSize: 9
                color: "#314a65"
                leftPadding: 9; rightPadding: 9
                background: Rectangle { radius: 6; color: "#ffffff"; border.color: searchField.activeFocus ? "#93b7fa" : "#dbe8ff" }
            }
            Text { text: groups.length + " 组"; color: "#9aabc0"; font.pixelSize: 8 }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: groups
            delegate: Column {
                width: ListView.view.width
                spacing: 0
                property bool open: {
                    var dependency = page.collapsedGroups
                    return page.expanded(modelData.name)
                }
                height: groupHeader.height + (open ? groupItems.height : 0)

                Rectangle {
                    id: groupHeader
                    width: parent.width; height: 40; radius: 8
                    color: "#ffffff"; border.color: "#dbe8ff"
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12; spacing: 8
                        Text { text: open ? "▾" : "▸"; color: "#2563eb"; font.pixelSize: 11 }
                        Text { text: modelData.name; color: "#314a65"; font.pixelSize: 10; font.bold: true }
                        Text { text: modelData.items.length + " 条"; color: "#a2b2c6"; font.pixelSize: 8 }
                        Item { Layout.fillWidth: true }
                        Text { text: "点击" + (open ? "折叠" : "展开"); color: "#a2b2c6"; font.pixelSize: 7 }
                    }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: page.toggleGroup(modelData.name) }
                }

                Column {
                    id: groupItems
                    width: parent.width
                    visible: open
                    topPadding: 5
                    Repeater {
                        model: modelData.items
                        Rectangle {
                            width: groupItems.width; height: 48; radius: 7
                            color: "#fbfdff"; border.color: "#eef3fb"
                            RowLayout {
                                anchors.fill: parent; anchors.margins: 9; spacing: 9
                                Text { Layout.preferredWidth: 150; text: modelData.name || ""; color: "#2563eb"; font.pixelSize: 9; font.bold: true }
                                ColumnLayout { Layout.fillWidth: true; spacing: 1
                                    Text { Layout.fillWidth: true; text: modelData.help || ""; color: "#526982"; font.pixelSize: 8; elide: Text.ElideRight }
                                    Text { text: (modelData.group || "其他") + (modelData.owner ? " · owner" : ""); color: "#a2b2c6"; font.pixelSize: 7 }
                                }
                                PersonaActionButton {
                                    text: "填入"
                                    onClicked: {
                                        commandField.text = String(modelData.name || "").replace(/^!/, "")
                                        commandField.forceActiveFocus()
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        Text { visible: clientApp.commandLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.commandError.length > 0; text: clientApp.commandError; color: "#b91c1c"; font.pixelSize: 9 }
    }
}
