import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

Rectangle {
    id: page
    color: "#f2f7fd"
    property string exportName: ""
    property bool newSmoke: false
    onNewSmokeChanged: if (newSmoke) newDialog.open()

    FileDialog {
        id: importDialog
        title: "导入人设卡"
        nameFilters: ["人设卡包 (*.hoshinoumi.persona *.persona)", "JSON (*.json)"]
        fileMode: FileDialog.OpenFile
        onAccepted: clientApp.importPersonaFile(selectedFile)
    }
    FileDialog {
        id: exportDialog
        title: "导出人设卡"
        fileMode: FileDialog.SaveFile
        nameFilters: ["JSON (*.json)"]
        defaultSuffix: "json"
        currentFile: "file:///" + (page.exportName || "persona") + ".json"
        onAccepted: clientApp.exportPersonaFile(page.exportName, selectedFile)
    }

    Popup {
        id: newDialog
        modal: true
        width: 560
        height: 620
        x: (parent.width - width) / 2
        y: (parent.height - height) / 2
        padding: 0
        closePolicy: Popup.CloseOnEscape

        background: Rectangle { radius: 10; color: "#f8fbff"; border.color: "#c7dcff" }
        contentItem: ColumnLayout {
            anchors.fill: parent; anchors.margins: 16; spacing: 8
            RowLayout {
                Layout.fillWidth: true
                Text { text: "新建人设卡"; color: "#1e3a5f"; font.pixelSize: 14; font.bold: true }
                Item { Layout.fillWidth: true }
                PersonaActionButton { text: "关闭"; onClicked: newDialog.close() }
            }
            Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
            Text { text: "标识 name（英文/数字/下划线）"; color: "#8a9bb0"; font.pixelSize: 8 }
            TextField {
                id: newName
                Layout.fillWidth: true
                placeholderText: "例如 nao"
                font.pixelSize: 9
                color: "#314a65"
                leftPadding: 9; rightPadding: 9
                background: Rectangle { radius: 6; color: "#ffffff"; border.color: newName.activeFocus ? "#93b7fa" : "#dbe8ff" }
            }
            Text { text: "显示名"; color: "#8a9bb0"; font.pixelSize: 8 }
            TextField {
                id: newDisplay
                Layout.fillWidth: true
                placeholderText: "例如 友利奈绪"
                font.pixelSize: 9
                color: "#314a65"
                leftPadding: 9; rightPadding: 9
                background: Rectangle { radius: 6; color: "#ffffff"; border.color: newDisplay.activeFocus ? "#93b7fa" : "#dbe8ff" }
            }
            Text { text: "Prompt"; color: "#8a9bb0"; font.pixelSize: 8 }
            ScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: 180
                Layout.minimumHeight: 180
                Layout.maximumHeight: 180
                clip: true
                background: Rectangle { radius: 6; color: "#ffffff"; border.color: newPrompt.activeFocus ? "#93b7fa" : "#dbe8ff" }
                TextArea {
                    id: newPrompt
                    placeholderText: "人设 Prompt 正文…"
                    wrapMode: TextArea.Wrap
                    font.pixelSize: 9
                    color: "#314a65"
                    background: Rectangle { color: "transparent" }
                }
            }
            Text { text: "补充 / 生活（可选）"; color: "#8a9bb0"; font.pixelSize: 8 }
            RowLayout {
                Layout.fillWidth: true
                ScrollView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 72
                    Layout.minimumHeight: 72
                    Layout.maximumHeight: 72
                    clip: true
                    background: Rectangle { radius: 6; color: "#ffffff"; border.color: newSupplement.activeFocus ? "#93b7fa" : "#dbe8ff" }
                    TextArea { id: newSupplement; placeholderText: "补充"; wrapMode: TextArea.Wrap; font.pixelSize: 8; color: "#314a65"; background: Rectangle { color: "transparent" } }
                }
                ScrollView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 72
                    Layout.minimumHeight: 72
                    Layout.maximumHeight: 72
                    clip: true
                    background: Rectangle { radius: 6; color: "#ffffff"; border.color: newLife.activeFocus ? "#93b7fa" : "#dbe8ff" }
                    TextArea { id: newLife; placeholderText: "生活"; wrapMode: TextArea.Wrap; font.pixelSize: 8; color: "#314a65"; background: Rectangle { color: "transparent" } }
                }
            }
            Item { Layout.fillHeight: true }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                PersonaActionButton { text: "取消"; onClicked: newDialog.close() }
                Button {
                    text: "创建"
                    font.pixelSize: 8
                    Layout.preferredWidth: 72; Layout.preferredHeight: 28
                    enabled: newName.text.trim().length > 0 && newPrompt.text.trim().length > 0
                    background: Rectangle { radius: 6; color: parent.enabled ? (parent.down ? "#1d4ed8" : "#2563eb") : "#a9c6f5" }
                    contentItem: Text { text: "创建"; color: "#ffffff"; font.pixelSize: 8; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: {
                        clientApp.createPersona(newName.text, newDisplay.text, newPrompt.text, newSupplement.text, newLife.text)
                        newDialog.close()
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
            Rectangle { width: 38; height: 38; radius: 10; color: "#dbeafe"
                Text { anchors.centerIn: parent; text: "P"; color: "#1d4ed8"; font.pixelSize: 15; font.bold: true }
            }
            ColumnLayout { spacing: 1
                Text { text: "人设"; color: "#1e3a5f"; font.pixelSize: 18; font.bold: true }
                Text { text: "人设卡 / 导入 / 激活"; color: "#8a9bb0"; font.pixelSize: 8 }
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "导入"
                font.pixelSize: 8
                padding: 8
                background: Rectangle { radius: 6; color: "#ffffff"; border.color: "#c7dcff" }
                onClicked: importDialog.open()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Button {
                text: "导入人设卡"
                font.pixelSize: 8
                palette.buttonText: "#ffffff"
                background: Rectangle { radius: 6; color: "#2563eb" }
                onClicked: importDialog.open()
            }
            Item { Layout.fillWidth: true }
            Text { text: "只读预览 · 仅 owner 可激活 / 导入"; color: "#a2b2c6"; font.pixelSize: 7 }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 390
            Layout.alignment: Qt.AlignTop
            spacing: 10

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredWidth: 620
                Layout.preferredHeight: 390
                Layout.fillHeight: false
                radius: 9
                color: "#ffffff"; border.color: "#e3ebf7"
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 8
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "人设卡"; color: "#314a65"; font.pixelSize: 11; font.bold: true }
                        Item { Layout.fillWidth: true }
                        Text { text: clientApp.personas.length + " 个"; color: "#a2b2c6"; font.pixelSize: 8 }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 5
                        model: clientApp.personas
                        delegate: Rectangle {
                            width: ListView.view.width
                            height: 60; radius: 8
                            color: modelData.active ? "#f8fbff" : (rowHover.hovered ? "#f8fbff" : "#ffffff")
                            border.color: modelData.active ? "#c7dcff" : (rowHover.hovered ? "#dbe8ff" : "#e9eef6")
                            Behavior on color { ColorAnimation { duration: 120 } }
                            Behavior on border.color { ColorAnimation { duration: 120 } }
                            RowLayout {
                                anchors.fill: parent; anchors.margins: 9; spacing: 8
                                Rectangle { width: 32; height: 32; radius: 9; color: "#e8f1ff"
                                    Text { anchors.centerIn: parent; text: String(modelData.display || modelData.name || "友").slice(0, 1); color: "#1d4ed8"; font.pixelSize: 12; font.bold: true }
                                }
                                HoverHandler { id: rowHover }
                                ColumnLayout { Layout.fillWidth: true; spacing: 2
                                    RowLayout {
                                        Text { text: (modelData.display || modelData.name) + " · " + modelData.name; color: "#1e3a5f"; font.pixelSize: 10; font.bold: true }
                                        Text { visible: modelData.active; text: "使用中"; color: "#2563eb"; font.pixelSize: 7 }
                                    }
                                    Text { text: modelData.prompt_excerpt || ""; color: "#8a9bb0"; font.pixelSize: 7; elide: Text.ElideRight; maximumLineCount: 1; Layout.fillWidth: true }
                                }
                                PersonaActionButton { text: "预览"; onClicked: clientApp.selectPersona(modelData.name) }
                                PersonaActionButton { visible: !modelData.active; text: "激活"; onClicked: clientApp.activatePersona(modelData.name) }
                                PersonaActionButton { text: "导出"; onClicked: { page.exportName = modelData.name; exportDialog.open() } }
                            }
                            MouseArea { anchors.fill: parent; z: -1; onClicked: clientApp.selectPersona(modelData.name) }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Button {
                            text: "新建人设卡"; font.pixelSize: 7
                            Layout.preferredWidth: 86; Layout.preferredHeight: 26
                            background: Rectangle { radius: 5; color: "#ffffff"; border.color: "#dbe8ff" }
                            onClicked: newDialog.open()
                        }
                        Button {
                            text: "导入"; font.pixelSize: 7
                            Layout.preferredWidth: 56; Layout.preferredHeight: 26
                            background: Rectangle { radius: 5; color: "#ffffff"; border.color: "#dbe8ff" }
                            onClicked: importDialog.open()
                        }
                        Item { Layout.fillWidth: true }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredWidth: 420
                Layout.preferredHeight: 390
                Layout.fillHeight: false
                radius: 9
                color: "#ffffff"; border.color: "#e3ebf7"
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 8
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "当前人设详情"; color: "#314a65"; font.pixelSize: 11; font.bold: true }
                        Item { Layout.fillWidth: true }
                        Text { text: clientApp.personaDetail.name || "—"; color: "#a2b2c6"; font.pixelSize: 8 }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
                    Text { text: "风格"; color: "#1e3a5f"; font.pixelSize: 9; font.bold: true }
                    Text { Layout.fillWidth: true; text: "口语 · 简短 · 行动回复"; color: "#8a9bb0"; font.pixelSize: 8; wrapMode: Text.Wrap }
                    Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
                    Text { text: "文件"; color: "#1e3a5f"; font.pixelSize: 9; font.bold: true }
                    Text {
                        Layout.fillWidth: true
                        text: {
                            var f = clientApp.personaDetail.files || {}
                            var names = []
                            for (var k in f) if (f[k]) names.push(k)
                            return names.length ? names.join(" / ") : "prompt / life / supplement / state / voice"
                        }
                        color: "#8a9bb0"; font.pixelSize: 8; wrapMode: Text.Wrap
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
                    Text { text: "数据源"; color: "#1e3a5f"; font.pixelSize: 9; font.bold: true }
                    Text { Layout.fillWidth: true; text: "/api/persona · schema 35 · 当前激活 " + (clientApp.activePersona || "—"); color: "#8a9bb0"; font.pixelSize: 8; wrapMode: Text.Wrap }
                    Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
                    Text { text: "可见性"; color: "#1e3a5f"; font.pixelSize: 9; font.bold: true }
                    Text { Layout.fillWidth: true; text: "只读预览 · 仅 owner 可激活 / 导入"; color: "#8a9bb0"; font.pixelSize: 8; wrapMode: Text.Wrap }
                    Item { Layout.fillHeight: true }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 9
            color: "#ffffff"; border.color: "#e3ebf7"
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 14; spacing: 6
                RowLayout {
                    Layout.fillWidth: true
                    Text { text: "人设卡完整信息"; color: "#314a65"; font.pixelSize: 11; font.bold: true }
                    Item { Layout.fillWidth: true }
                    Text { text: clientApp.personaDetail.display || clientApp.personaDetail.name || "—"; color: "#a2b2c6"; font.pixelSize: 8 }
                }
                Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
                Flickable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: width
                    contentHeight: fullColumn.height
                    clip: true
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                    ColumnLayout {
                        id: fullColumn
                        width: parent.width
                        spacing: 6
                        Text { text: "Prompt"; color: "#9aabc0"; font.pixelSize: 8 }
                        Text { Layout.fillWidth: true; text: clientApp.personaDetail.prompt || "—"; color: "#314a65"; font.pixelSize: 8; wrapMode: Text.Wrap; lineHeight: 1.35 }
                        Text { text: "补充"; color: "#9aabc0"; font.pixelSize: 8; Layout.topMargin: 4 }
                        Text { Layout.fillWidth: true; text: clientApp.personaDetail.supplement || "—"; color: "#526982"; font.pixelSize: 8; wrapMode: Text.Wrap; lineHeight: 1.35 }
                        Text { text: "生活"; color: "#9aabc0"; font.pixelSize: 8; Layout.topMargin: 4 }
                        Text { Layout.fillWidth: true; text: clientApp.personaDetail.life || "—"; color: "#526982"; font.pixelSize: 8; wrapMode: Text.Wrap; lineHeight: 1.35 }
                        Text { text: "状态 JSON"; color: "#9aabc0"; font.pixelSize: 8; Layout.topMargin: 4 }
                        Text { Layout.fillWidth: true; text: JSON.stringify(clientApp.personaDetail.state || {}, null, 2); color: "#526982"; font.pixelSize: 7; font.family: "Consolas"; wrapMode: Text.Wrap }
                        Text { text: "语音 JSON"; color: "#9aabc0"; font.pixelSize: 8; Layout.topMargin: 4 }
                        Text { Layout.fillWidth: true; text: JSON.stringify(clientApp.personaDetail.voice || {}, null, 2); color: "#526982"; font.pixelSize: 7; font.family: "Consolas"; wrapMode: Text.Wrap }
                    }
                }
            }
        }

        Text { visible: clientApp.personaLoading; text: "加载中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.personaError.length > 0; text: clientApp.personaError; color: "#b91c1c"; font.pixelSize: 9 }
    }
}
