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
            Text { text: "人设"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            Text { text: clientApp.personas.length + " 张"; color: "#8a9bb0"; font.pixelSize: 9 }
            Item { Layout.fillWidth: true }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadPersonas() }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            Rectangle {
                Layout.preferredWidth: 270
                Layout.fillHeight: true
                radius: 10
                color: "#ffffff"; border.color: "#e3ebf7"
                ListView {
                    anchors.fill: parent; anchors.margins: 8
                    clip: true; spacing: 5
                    model: clientApp.personas
                    delegate: Rectangle {
                        width: ListView.view.width; height: 58; radius: 8
                        color: clientApp.personaDetail.name === modelData.name ? "#eef4ff" : "transparent"
                        border.color: modelData.active ? "#c7dcff" : "transparent"
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 8; spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: modelData.display || modelData.name; color: "#1e3a5f"; font.pixelSize: 10; font.bold: true; Layout.fillWidth: true; elide: Text.ElideRight }
                                Text { visible: modelData.active; text: "使用中"; color: "#2563eb"; font.pixelSize: 7 }
                            }
                            Text { text: modelData.prompt_excerpt || ""; color: "#8a9bb0"; font.pixelSize: 7; elide: Text.ElideRight; Layout.fillWidth: true }
                        }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.selectPersona(modelData.name) }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 10
                color: "#ffffff"; border.color: "#e3ebf7"
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 8
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: clientApp.personaDetail.display || clientApp.personaDetail.name || "选择一个人设"; color: "#1e3a5f"; font.pixelSize: 15; font.bold: true }
                        Text { text: clientApp.personaDetail.name || ""; color: "#a2b2c6"; font.pixelSize: 8 }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: clientApp.activePersona === clientApp.personaDetail.name ? "当前使用" : "设为当前"
                            enabled: clientApp.activePersona !== clientApp.personaDetail.name && !!clientApp.personaDetail.name
                            font.pixelSize: 8
                            onClicked: clientApp.activatePersona(clientApp.personaDetail.name)
                        }
                    }
                    Flickable {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentWidth: width
                        contentHeight: detailColumn.height
                        clip: true
                        ScrollBar.vertical: ScrollBar {}
                        ColumnLayout {
                            id: detailColumn
                            width: parent.width
                            spacing: 8
                            Text { text: "Prompt"; color: "#9aabc0"; font.pixelSize: 8 }
                            Text { Layout.fillWidth: true; text: clientApp.personaDetail.prompt || ""; color: "#314a65"; font.pixelSize: 9; wrapMode: Text.Wrap }
                            Text { text: "补充"; color: "#9aabc0"; font.pixelSize: 8; Layout.topMargin: 4 }
                            Text { Layout.fillWidth: true; text: clientApp.personaDetail.supplement || "—"; color: "#526982"; font.pixelSize: 9; wrapMode: Text.Wrap }
                            Text { text: "生活"; color: "#9aabc0"; font.pixelSize: 8; Layout.topMargin: 4 }
                            Text { Layout.fillWidth: true; text: clientApp.personaDetail.life || "—"; color: "#526982"; font.pixelSize: 9; wrapMode: Text.Wrap }
                        }
                    }
                }
            }
        }

        Text { visible: clientApp.personaLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.personaError.length > 0; text: clientApp.personaError; color: "#b91c1c"; font.pixelSize: 9 }
    }
}
