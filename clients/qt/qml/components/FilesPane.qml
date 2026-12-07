import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

Rectangle {
    id: page
    color: "#f2f7fd"
    property int downloadId: 0

    function sizeText(bytes) {
        var n = Number(bytes || 0)
        if (n >= 1024 * 1024) return (n / 1024 / 1024).toFixed(1) + " MB"
        if (n >= 1024) return (n / 1024).toFixed(1) + " KB"
        return n + " B"
    }

    FileDialog {
        id: uploadDialog
        title: "上传文件"
        fileMode: FileDialog.OpenFile
        onAccepted: clientApp.uploadFile(selectedFile)
    }
    FileDialog {
        id: downloadDialog
        title: "保存文件"
        fileMode: FileDialog.SaveFile
        currentFile: "file:///download"
        onAccepted: clientApp.downloadFile(page.downloadId, selectedFile)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Text { text: "文件"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
            Text { text: clientApp.files.length + " 个"; color: "#8a9bb0"; font.pixelSize: 9 }
            Item { Layout.fillWidth: true }
            Text { text: page.sizeText(clientApp.filesUsed) + " / " + page.sizeText(clientApp.filesQuota); color: "#8a9bb0"; font.pixelSize: 8 }
            ConnectionBadge { feature: "files"; label: "文件" }
            Button {
                text: clientApp.filesLoading ? "上传中…" : "上传"
                Accessible.role: Accessible.Button
                Accessible.name: "上传文件"
                font.pixelSize: 8
                enabled: !clientApp.filesLoading
                Layout.preferredWidth: 64; Layout.preferredHeight: 30
                background: Rectangle { radius: 6; color: "#2563eb" }
                contentItem: Text { text: parent.text; color: "#ffffff"; font.pixelSize: 8; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                onClicked: uploadDialog.open()
            }
            Button { flat: true; text: "刷新"; font.pixelSize: 9; palette.buttonText: "#2563eb"; onClicked: clientApp.loadFiles() }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 6; radius: 3; color: "#e3ebf7"
            Rectangle {
                width: parent.width * Math.min(1, clientApp.filesUsed / Math.max(1, clientApp.filesQuota))
                height: 6; radius: 3; color: "#2563eb"
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: clientApp.files
            delegate: Rectangle {
                width: ListView.view.width
                height: 62; radius: 8
                color: "#ffffff"; border.color: hover.hovered ? "#c7dcff" : "#e3ebf7"
                RowLayout {
                    anchors.fill: parent; anchors.margins: 10; spacing: 10
                    Rectangle { width: 34; height: 34; radius: 9; color: "#eef4ff"
                        Text { anchors.centerIn: parent; text: "F"; color: "#2563eb"; font.pixelSize: 11; font.bold: true }
                    }
                    ColumnLayout { Layout.fillWidth: true; spacing: 2
                        RowLayout {
                            Text { text: modelData.name || "文件"; color: "#314a65"; font.pixelSize: 9; font.bold: true }
                            Text { visible: !!modelData.share_token; text: "已分享"; color: "#2563eb"; font.pixelSize: 7 }
                        }
                        Text { text: page.sizeText(modelData.size) + " · " + (modelData.created_at || ""); color: "#8a9bb0"; font.pixelSize: 8 }
                    }
                    PersonaActionButton { text: "下载"; onClicked: { page.downloadId = Number(modelData.id); downloadDialog.currentFile = "file:///" + (modelData.name || "download"); downloadDialog.open() } }
                    PersonaActionButton { text: "分享"; onClicked: clientApp.shareFile(Number(modelData.id)) }
                    PersonaActionButton { text: "删除"; onClicked: clientApp.deleteFile(Number(modelData.id)) }
                }
                HoverHandler { id: hover }
            }
        }

        Text { visible: clientApp.filesLoading; text: "处理中…"; color: "#8a9bb0"; font.pixelSize: 9 }
        Text { visible: clientApp.filesError.length > 0; text: clientApp.filesError; color: "#b91c1c"; font.pixelSize: 9 }
        Text { visible: !clientApp.filesLoading && clientApp.files.length === 0; text: "还没有文件"; color: "#a2b2c6"; font.pixelSize: 9; Layout.alignment: Qt.AlignHCenter }
    }
}
