import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: page
    color: "#f2f7fd"
    property int periods: 8
    property var weekdays: ["周一", "周二", "周三", "周四", "周五", "周六", "周日"]
    property var courseColors: ["#eef4ff", "#f3edff", "#e9fbf3", "#fff7e6", "#e8f6ff", "#fdf2f8", "#f1f5f9"]

    function courseAt(weekday, period) {
        var rows = clientApp.weeklyCourses || []
        for (var i = 0; i < rows.length; ++i) {
            var c = rows[i]
            if (Number(c.weekday) !== weekday) continue
            var a = Number(c.period_start || 1)
            var b = Number(c.period_end || a)
            if (period >= a && period <= b) return c
        }
        return null
    }

    property var gridRows: {
        var source = clientApp.weeklyCourses || []
        var out = []
        for (var p = 1; p <= periods; ++p) {
            var cells = []
            for (var d = 1; d <= 7; ++d) cells.push(courseAt(d, p))
            out.push({ period: p, cells: cells })
        }
        return out
    }

    function totalPeriods() {
        var n = 0
        var rows = clientApp.weeklyCourses || []
        for (var i = 0; i < rows.length; ++i)
            n += Math.max(1, Number(rows[i].period_end || 1) - Number(rows[i].period_start || 1) + 1)
        return n
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Text { text: "周计划"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            ComboBox {
                id: weekBox
                Layout.preferredWidth: 112
                Layout.preferredHeight: 30
                model: clientApp.weeklyWeeks.length > 0 ? clientApp.weeklyWeeks : [1]
                displayText: "第 " + currentText + " 周"
                font.pixelSize: 8
                background: Rectangle { radius: 6; color: "#ffffff"; border.color: weekBox.activeFocus ? "#93b7fa" : "#dbe8ff" }
                contentItem: Text { leftPadding: 9; text: weekBox.displayText; color: "#314a65"; font.pixelSize: 8; verticalAlignment: Text.AlignVCenter }
                indicator: Text {
                    x: weekBox.width - width - 9
                    y: (weekBox.height - height) / 2
                    text: "⌄"
                    color: "#607795"
                    font.pixelSize: 12
                }
                popup: Popup {
                    y: weekBox.height + 4
                    width: weekBox.width
                    padding: 4
                    background: Rectangle { radius: 8; color: "#ffffff"; border.color: "#c7dcff" }
                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight
                        model: weekBox.model
                        delegate: ItemDelegate {
                            width: weekBox.width - 8
                            height: 28
                            contentItem: Text {
                                text: "第 " + modelData + " 周"
                                color: highlighted ? "#2563eb" : "#526982"
                                font.pixelSize: 8
                                verticalAlignment: Text.AlignVCenter
                            }
                            highlighted: weekBox.highlightedIndex === index
                            background: Rectangle { radius: 5; color: highlighted ? "#eef4ff" : "transparent" }
                        }
                    }
                }
                onActivated: clientApp.loadWeeklyPlan(Number(currentText))
            }
            Item { Layout.fillWidth: true }
            ConnectionBadge { feature: "weekly"; label: "周计划" }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadWeeklyPlan() }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 9
            Repeater {
                model: [
                    { label: "当前周", value: "第 " + clientApp.weeklyWeek + " 周", sub: "ISO 年周" },
                    { label: "课程", value: clientApp.weeklyCourses.length + " 门", sub: "本周" },
                    { label: "节次", value: totalPeriods() + " 节", sub: "每天 1-8 节" },
                    { label: "导入", value: "HTML", sub: "课表导入" }
                ]
                Rectangle {
                    Layout.fillWidth: true
                    height: 62; radius: 9
                    color: "#ffffff"; border.color: "#e3ebf7"
                    ColumnLayout {
                        anchors.centerIn: parent; spacing: 2
                        Text { text: modelData.label; color: "#9aabc0"; font.pixelSize: 8; Layout.alignment: Qt.AlignHCenter }
                        Text { text: modelData.value; color: "#1e3a5f"; font.pixelSize: 13; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                        Text { text: modelData.sub; color: "#a2b2c6"; font.pixelSize: 7; Layout.alignment: Qt.AlignHCenter }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 10
            color: "#ffffff"; border.color: "#e3ebf7"
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 12; spacing: 6
                RowLayout {
                    Layout.fillWidth: true
                    Text { text: "本周课表"; color: "#314a65"; font.pixelSize: 10; font.bold: true }
                    Text { text: "第 " + clientApp.weeklyWeek + " 周 · 周一至周日"; color: "#a2b2c6"; font.pixelSize: 7 }
                    Item { Layout.fillWidth: true }
                    Text { visible: clientApp.weeklyLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 8 }
                    Text { visible: clientApp.weeklyError.length > 0; text: clientApp.weeklyError; color: "#b91c1c"; font.pixelSize: 8 }
                }
                Flickable {
                    id: gridScroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentWidth: width
                    contentHeight: gridColumn.height
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    Column {
                        id: gridColumn
                        width: gridScroll.width
                        spacing: 3

                        Row {
                            width: gridColumn.width; height: 26
                            Item { width: 40; height: 26 }
                            Repeater {
                                model: page.weekdays
                                Text {
                                    width: (gridColumn.width - 40) / 7
                                    height: 26
                                    text: modelData
                                    color: "#9aabc0"; font.pixelSize: 7
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }

                        Repeater {
                            model: page.gridRows
                            Row {
                                width: gridColumn.width; height: 64
                                Text {
                                    width: 40; height: 64
                                    text: modelData.period
                                    color: "#a2b2c6"; font.pixelSize: 7
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                Repeater {
                                    model: modelData.cells
                                    Rectangle {
                                        width: (gridColumn.width - 40) / 7
                                        height: 64
                                        color: "#fbfdff"
                                        border.color: "#eef3fb"
                                        property var course: modelData
                                        Rectangle {
                                            visible: course !== null
                                            anchors.fill: parent; anchors.margins: 2; radius: 6
                                            color: page.courseColors[index % page.courseColors.length]
                                            border.color: "#dbe8ff"
                                            Column {
                                                anchors.fill: parent; anchors.margins: 5; spacing: 2
                                                Text { width: parent.width; text: course ? (course.name || "") : ""; color: "#314a65"; font.pixelSize: 8; font.bold: true; elide: Text.ElideRight; maximumLineCount: 1 }
                                                Text { width: parent.width; text: course && course.location ? course.location : ""; color: "#8a9bb0"; font.pixelSize: 7; elide: Text.ElideRight; maximumLineCount: 1 }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    PersonaActionButton { text: "＋ 添加课程" }
                    PersonaActionButton { text: "导入 HTML" }
                    Item { Layout.fillWidth: true }
                    Text { visible: clientApp.weeklyCourses.length === 0; text: "这一周还没有课程"; color: "#a2b2c6"; font.pixelSize: 8 }
                }
            }
        }
    }
}
