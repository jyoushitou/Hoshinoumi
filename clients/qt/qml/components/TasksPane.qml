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
            Text { text: "定时任务"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            Text { text: clientApp.tasks.length + " 条"; color: "#8a9bb0"; font.pixelSize: 9 }
            Item { Layout.fillWidth: true }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadTasks() }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 62; radius: 9
            color: "#ffffff"; border.color: "#dbe8ff"
            RowLayout {
                anchors.fill: parent; anchors.margins: 8; spacing: 6
                ComboBox {
                    id: typeBox
                    Layout.preferredWidth: 92
                    model: ["daily", "weekly", "once", "interval"]
                    font.pixelSize: 8
                }
                TextField {
                    id: contentField
                    Layout.fillWidth: true
                    placeholderText: "任务内容，例如：提醒我喝水"
                    font.pixelSize: 9
                }
                TextField {
                    id: timeField
                    Layout.preferredWidth: 76
                    text: "08:00"
                    placeholderText: "08:00"
                    font.pixelSize: 8
                }
                TextField {
                    id: weekdaysField
                    Layout.preferredWidth: 84
                    placeholderText: "1,3,5"
                    font.pixelSize: 8
                }
                Button {
                    text: "新建"
                    font.pixelSize: 8
                    onClicked: {
                        if (contentField.text.trim().length === 0) return
                        clientApp.createTask(typeBox.currentText, contentField.text, timeField.text, weekdaysField.text)
                        contentField.text = ""
                    }
                }
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: clientApp.tasks
            delegate: Rectangle {
                width: ListView.view.width
                height: 66; radius: 9
                color: "#ffffff"; border.color: modelData.enabled ? "#dbe8ff" : "#e9eef6"
                RowLayout {
                    anchors.fill: parent; anchors.margins: 10; spacing: 10
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 3
                        RowLayout {
                            Text { text: modelData.content || ""; color: "#1e3a5f"; font.pixelSize: 10; font.bold: true }
                            Rectangle {
                                height: 15; radius: 5; width: typeLabel.implicitWidth + 10
                                color: "#eef4ff"
                                Text { id: typeLabel; anchors.centerIn: parent; text: modelData.schedule_type || ""; color: "#2563eb"; font.pixelSize: 7 }
                            }
                        }
                        Text {
                            text: (modelData.at_time || "") + " · 下次 " + (modelData.next_ts || "—") + (modelData.last_fire ? " · 上次 " + modelData.last_fire : "")
                            color: "#8a9bb0"; font.pixelSize: 8
                            elide: Text.ElideRight; Layout.fillWidth: true
                        }
                    }
                    Switch {
                        checked: !!modelData.enabled
                        onToggled: clientApp.toggleTask(Number(modelData.id), checked)
                    }
                    Button {
                        flat: true; text: "立即运行"; font.pixelSize: 7; palette.buttonText: "#2563eb"
                        enabled: !!modelData.enabled
                        onClicked: clientApp.runTask(Number(modelData.id))
                    }
                    Button {
                        flat: true; text: "删除"; font.pixelSize: 7; palette.buttonText: "#b91c1c"
                        onClicked: clientApp.deleteTask(Number(modelData.id))
                    }
                }
            }
        }

        Text { visible: clientApp.tasksLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.tasksError.length > 0; text: clientApp.tasksError; color: "#b91c1c"; font.pixelSize: 9 }
        Text { visible: !clientApp.tasksLoading && clientApp.tasks.length === 0; text: "还没有定时任务"; color: "#a2b2c6"; font.pixelSize: 9; Layout.alignment: Qt.AlignHCenter }
    }
}
