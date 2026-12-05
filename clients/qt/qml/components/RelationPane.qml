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
            Text { text: "关系"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            Text { text: clientApp.relationData.target_id || ""; color: "#8a9bb0"; font.pixelSize: 9 }
            Item { Layout.fillWidth: true }
            ConnectionBadge { feature: "relation"; label: "关系" }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadRelation() }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 110; radius: 12
            color: "#ffffff"; border.color: "#dbe8ff"
            RowLayout {
                anchors.fill: parent; anchors.margins: 16; spacing: 20
                ColumnLayout {
                    spacing: 2
                    Text { text: "好感度"; color: "#9aabc0"; font.pixelSize: 8 }
                    Text {
                        text: Number(clientApp.relationData.affinity || 0).toFixed(2)
                        color: "#2563eb"; font.pixelSize: 30; font.bold: true
                    }
                }
                Rectangle { width: 1; height: 60; color: "#eef3fb" }
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 5
                    Text { text: clientApp.relationData.tier || "未知"; color: "#1e3a5f"; font.pixelSize: 14; font.bold: true }
                    Text {
                        Layout.fillWidth: true
                        text: clientApp.relationData.description || ""
                        color: "#526982"; font.pixelSize: 9; wrapMode: Text.Wrap
                    }
                }
            }
        }

        Text { visible: clientApp.relationLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.relationError.length > 0; text: clientApp.relationError; color: "#b91c1c"; font.pixelSize: 9 }

        Text { text: "最近事件"; color: "#526982"; font.pixelSize: 10; font.bold: true; Layout.topMargin: 4 }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: clientApp.relationEvents
            delegate: Rectangle {
                width: ListView.view.width
                height: 52; radius: 9
                color: "#ffffff"; border.color: "#e3ebf7"
                RowLayout {
                    anchors.fill: parent; anchors.margins: 10
                    Text {
                        text: (modelData.delta > 0 ? "+" : "") + Number(modelData.delta || 0).toFixed(2)
                        color: modelData.delta >= 0 ? "#168b63" : "#b91c1c"
                        font.pixelSize: 11; font.bold: true
                        Layout.preferredWidth: 48
                    }
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 2
                        Text { text: modelData.reason || modelData.title || ""; color: "#314a65"; font.pixelSize: 9; elide: Text.ElideRight; Layout.fillWidth: true }
                        Text { text: (modelData.created_at || "") + " · " + (modelData.severity || ""); color: "#a2b2c6"; font.pixelSize: 7 }
                    }
                }
            }
        }
    }
}
