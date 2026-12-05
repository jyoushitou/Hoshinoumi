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
            Text { text: "周计划"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            ComboBox {
                Layout.preferredWidth: 110
                model: clientApp.weeklyWeeks.length > 0 ? clientApp.weeklyWeeks : [1]
                displayText: "第 " + currentText + " 周"
                onActivated: clientApp.loadWeeklyPlan(Number(currentText))
            }
            Item { Layout.fillWidth: true }
            ConnectionBadge { feature: "weekly"; label: "周计划" }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadWeeklyPlan() }
        }

        Text { visible: clientApp.weeklyLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.weeklyError.length > 0; text: clientApp.weeklyError; color: "#b91c1c"; font.pixelSize: 9 }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: clientApp.weeklyCourses
            delegate: Rectangle {
                width: ListView.view.width
                height: 58; radius: 9
                color: "#ffffff"; border.color: "#e3ebf7"
                RowLayout {
                    anchors.fill: parent; anchors.margins: 11; spacing: 12
                    Text {
                        Layout.preferredWidth: 54
                        text: modelData.weekday_name || ("星期" + (modelData.weekday || 1))
                        color: "#2563eb"; font.pixelSize: 9; font.bold: true
                    }
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 2
                        Text { text: modelData.name || ""; color: "#314a65"; font.pixelSize: 10; Layout.fillWidth: true; elide: Text.ElideRight }
                        Text {
                            text: "第 " + (modelData.period_start || 1) + "-" + (modelData.period_end || 1) + " 节"
                                  + (modelData.teacher ? " · " + modelData.teacher : "")
                                  + (modelData.location ? " · " + modelData.location : "")
                                  + (modelData.weeks_raw ? " · " + modelData.weeks_raw : "")
                            color: "#8a9bb0"; font.pixelSize: 8
                        }
                    }
                }
            }
            Text {
                anchors.centerIn: parent
                visible: !clientApp.weeklyLoading && clientApp.weeklyCourses.length === 0
                text: "这一周还没有课程"
                color: "#a2b2c6"; font.pixelSize: 9
            }
        }
    }
}
