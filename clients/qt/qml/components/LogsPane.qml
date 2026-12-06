import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: page
    color: "#f2f7fd"
    property string level: "全部"
    property bool autoRefresh: true
    property var visibleLogs: {
        var src = clientApp.logs || []
        var q = searchField.text.trim().toLowerCase()
        var out = []
        for (var i = 0; i < src.length; ++i) {
            var line = String(src[i] || "")
            var up = line.toUpperCase()
            if (level !== "全部" && up.indexOf("[" + level) < 0) continue
            if (q.length > 0 && line.toLowerCase().indexOf(q) < 0) continue
            out.push(line)
        }
        return out
    }

    Timer {
        interval: 5000
        repeat: true
        running: page.autoRefresh && page.visible
        onTriggered: clientApp.loadLogs(100)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Text { text: "运行日志"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            Text { text: clientApp.logs.length + " 行"; color: "#8a9bb0"; font.pixelSize: 9 }
            Item { Layout.fillWidth: true }
            ConnectionBadge { feature: "logs"; label: "日志" }
            Text { text: "自动"; color: "#607795"; font.pixelSize: 8 }
            Switch {
                id: autoSwitch
                checked: page.autoRefresh
                implicitWidth: 40
                implicitHeight: 22
                indicator: Rectangle {
                    id: autoTrack
                    x: 0; y: (parent.height - height) / 2
                    width: 36; height: 20; radius: 10
                    color: autoSwitch.checked ? "#2563eb" : "#dbe8ff"
                    Behavior on color { ColorAnimation { duration: 140 } }
                    Rectangle {
                        width: 16; height: 16; radius: 8; y: 2
                        x: autoSwitch.checked ? autoTrack.width - width - 2 : 2
                        color: "#ffffff"
                        Behavior on x { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
                    }
                }
                onToggled: page.autoRefresh = checked
            }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadLogs(100) }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: ["全部", "INFO", "WARN", "ERROR"]
                Rectangle {
                    width: levelLabel.implicitWidth + 20
                    height: 26; radius: 6
                    color: page.level === modelData ? "#eef4ff" : "#ffffff"
                    border.color: page.level === modelData ? "#c7dcff" : "#e3ebf7"
                    Text { id: levelLabel; anchors.centerIn: parent; text: modelData; color: page.level === modelData ? "#2563eb" : "#607795"; font.pixelSize: 8 }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: page.level = modelData }
                }
            }
            TextField {
                id: searchField
                Layout.fillWidth: true
                Layout.preferredHeight: 30
                placeholderText: "搜索日志"
                font.pixelSize: 9
                color: "#314a65"
                leftPadding: 9; rightPadding: 9
                background: Rectangle { radius: 6; color: "#ffffff"; border.color: searchField.activeFocus ? "#93b7fa" : "#dbe8ff" }
            }
            Text { text: page.visibleLogs.length + " 条"; color: "#9aabc0"; font.pixelSize: 8 }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 9
            color: "#ffffff"; border.color: "#e3ebf7"
            ListView {
                id: logList
                anchors.fill: parent; anchors.margins: 8
                clip: true
                spacing: 1
                model: page.visibleLogs
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                delegate: Rectangle {
                    width: logList.width
                    height: 24
                    color: index % 2 === 0 ? "#fbfdff" : "transparent"
                    Text {
                        anchors.fill: parent; anchors.leftMargin: 5; anchors.rightMargin: 5
                        text: modelData
                        color: String(modelData).indexOf("[ERROR") >= 0 ? "#b91c1c"
                             : (String(modelData).indexOf("[WARN") >= 0 ? "#b45309" : "#526982")
                        font.family: "Consolas"
                        font.pixelSize: 8
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
            Text {
                anchors.centerIn: parent
                visible: !clientApp.logsLoading && page.visibleLogs.length === 0
                text: "没有匹配的日志"
                color: "#a2b2c6"; font.pixelSize: 9
            }
        }

        Text { visible: clientApp.logsLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.logsError.length > 0; text: clientApp.logsError; color: "#b91c1c"; font.pixelSize: 9 }
    }
}
