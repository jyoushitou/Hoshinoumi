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
            ConnectionBadge { feature: "cron"; label: "定时" }
            PersonaActionButton { text: "刷新"; onClicked: clientApp.loadTasks() }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 62; radius: 9
            color: "#ffffff"; border.color: "#dbe8ff"
            RowLayout {
                anchors.fill: parent; anchors.margins: 8; spacing: 6
                ComboBox {
                    id: typeBox
                    Layout.preferredWidth: 108
                    Layout.preferredHeight: 32
                    model: ["daily", "weekly", "once", "interval"]
                    font.pixelSize: 8
                    background: Rectangle { radius: 6; color: "#ffffff"; border.color: typeBox.activeFocus ? "#93b7fa" : "#dbe8ff" }
                    contentItem: Text { leftPadding: 9; text: typeBox.displayText; color: "#314a65"; font.pixelSize: 8; verticalAlignment: Text.AlignVCenter }
                    indicator: Text { x: typeBox.width - width - 9; y: (typeBox.height - height) / 2; text: "⌄"; color: "#607795"; font.pixelSize: 12 }
                    popup: Popup {
                        y: typeBox.height + 4
                        width: typeBox.width
                        padding: 4
                        background: Rectangle { radius: 8; color: "#ffffff"; border.color: "#c7dcff" }
                        contentItem: ListView {
                            clip: true
                            implicitHeight: contentHeight
                            model: typeBox.model
                            delegate: ItemDelegate {
                                width: typeBox.width - 8; height: 28
                                contentItem: Text { text: modelData; color: highlighted ? "#2563eb" : "#526982"; font.pixelSize: 8; verticalAlignment: Text.AlignVCenter }
                                highlighted: typeBox.highlightedIndex === index
                                background: Rectangle { radius: 5; color: highlighted ? "#eef4ff" : "transparent" }
                            }
                        }
                    }
                }
                TextField {
                    id: contentField
                    Layout.fillWidth: true
                    placeholderText: "任务内容，例如：提醒我喝水"
                    font.pixelSize: 9
                    color: "#314a65"
                    leftPadding: 9; rightPadding: 9
                    background: Rectangle { radius: 6; color: "#ffffff"; border.color: contentField.activeFocus ? "#93b7fa" : "#dbe8ff" }
                }
                TextField {
                    id: timeField
                    Layout.preferredWidth: 76
                    text: "08:00"
                    placeholderText: "08:00"
                    font.pixelSize: 8
                    color: "#314a65"
                    leftPadding: 8; rightPadding: 8
                    background: Rectangle { radius: 6; color: "#ffffff"; border.color: timeField.activeFocus ? "#93b7fa" : "#dbe8ff" }
                }
                TextField {
                    id: weekdaysField
                    Layout.preferredWidth: 84
                    placeholderText: "1,3,5"
                    font.pixelSize: 8
                    color: "#314a65"
                    leftPadding: 8; rightPadding: 8
                    background: Rectangle { radius: 6; color: "#ffffff"; border.color: weekdaysField.activeFocus ? "#93b7fa" : "#dbe8ff" }
                }
                Button {
                    text: "新建"
                    font.pixelSize: 8
                    Layout.preferredWidth: 62
                    Layout.preferredHeight: 32
                    background: Rectangle { radius: 6; color: parent.down ? "#1d4ed8" : "#2563eb" }
                    contentItem: Text { text: "新建"; color: "#ffffff"; font.pixelSize: 8; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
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
                        id: control
                        checked: !!modelData.enabled
                        implicitWidth: 42
                        implicitHeight: 24
                        indicator: Rectangle {
                            id: track
                            x: 0
                            y: (parent.height - height) / 2
                            width: 38; height: 22; radius: 11
                            color: control.checked ? "#2563eb" : "#dbe8ff"
                            Behavior on color { ColorAnimation { duration: 140 } }
                            Rectangle {
                                width: 18; height: 18; radius: 9
                                y: 2
                                x: control.checked ? track.width - width - 2 : 2
                                color: "#ffffff"
                                Behavior on x { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
                            }
                        }
                        onToggled: clientApp.toggleTask(Number(modelData.id), checked)
                    }
                    PersonaActionButton {
                        text: "立即运行"
                        enabled: !!modelData.enabled
                        opacity: enabled ? 1 : 0.45
                        onClicked: clientApp.runTask(Number(modelData.id))
                    }
                    PersonaActionButton {
                        text: "删除"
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
