import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Window {
    id: win
    width: 380
    height: 520
    minimumWidth: 300
    minimumHeight: 360
    visible: false
    color: "#00000000"
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool

    function cleanMessage(value) {
        var t = String(value || "")
        var markers = ["关键词搜索图片用", "事件摘要", "关键词提炼", "标签：", "标签:"]
        var cut = t.length
        for (var i = 0; i < markers.length; ++i) {
            var at = t.indexOf(markers[i])
            if (at >= 0 && at < cut) cut = at
        }
        return t.slice(0, cut).trim()
    }
    function follow(sceneX, sceneY) {
        x = Math.max(0, sceneX)
        y = Math.max(0, sceneY)
    }
    function beginDrag(sceneX, sceneY) {
        dragging = true
        follow(sceneX, sceneY)
        surface.opacity = 0
        surface.scale = 0.97
        show(); raise()
        intro.restart()
    }
    function endDrag(sceneX, sceneY) {
        follow(sceneX, sceneY)
        dragging = false
        requestActivate()
    }
    function openAt(sceneX, sceneY) {
        follow(sceneX, sceneY)
        surface.opacity = 0
        surface.scale = 0.97
        show(); raise(); requestActivate()
        intro.restart()
    }

    Rectangle {
        id: surface
        anchors.fill: parent
        radius: 12
        color: "#ffffff"
        border.width: 0
        clip: true
        antialiasing: true
        smooth: true
        opacity: 1
        scale: 1
        transformOrigin: Item.Center

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                height: 44
                color: "#00000000"
                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: "#e3ebf7" }
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 8
                    Rectangle { width: 24; height: 24; radius: 7; color: "#dbeafe"
                        Text { anchors.centerIn: parent; text: String(clientApp.activeConversationName || "友").slice(0, 1); color: "#1d4ed8"; font.pixelSize: 9; font.bold: true }
                    }
                    ColumnLayout { spacing: 0
                        Text { text: clientApp.activeConversationName || "聊天"; color: "#1e3a5f"; font.pixelSize: 10; font.bold: true }
                        Text { text: "独立聊天 · 置顶"; color: "#9aabc0"; font.pixelSize: 7 }
                    }
                    Item { Layout.fillWidth: true }
                    Rectangle {
                        width: 24; height: 24; radius: 6
                        color: closeHover.hovered ? "#fff1f2" : "transparent"
                        Text { anchors.centerIn: parent; text: "×"; color: "#8a9bb0"; font.pixelSize: 14 }
                        HoverHandler { id: closeHover }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: win.hide() }
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    anchors.rightMargin: 36
                    acceptedButtons: Qt.LeftButton
                    onPressed: win.startSystemMove()
                    z: -1
                }
            }

            ListView {
                id: list
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 7
                model: clientApp.messages
                delegate: Item {
                    width: ListView.view.width
                    height: bubble.height + 8
                    Rectangle {
                        id: bubble
                        anchors.right: modelData.role === "user" ? parent.right : undefined
                        anchors.left: modelData.role === "user" ? undefined : parent.left
                        anchors.margins: 10
                        width: Math.min(280, textItem.implicitWidth + 18)
                        height: textItem.implicitHeight + 14
                        radius: 9
                        color: modelData.role === "user" ? "#2563eb" : "#eef4ff"
                        Text {
                            id: textItem
                            anchors.centerIn: parent
                            width: Math.min(260, implicitWidth)
                            text: win.cleanMessage(modelData.content)
                            color: modelData.role === "user" ? "#ffffff" : "#314a65"
                            font.pixelSize: 9
                            wrapMode: Text.Wrap
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 54
                color: "#00000000"
                Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: "#e3ebf7" }
                RowLayout {
                    anchors.fill: parent; anchors.margins: 8; spacing: 7
                    TextField {
                        id: composer
                        Layout.fillWidth: true
                        height: 34
                        placeholderText: "和奈绪说点什么…"
                        font.pixelSize: 9
                        background: Rectangle { radius: 8; color: "#f8fbff"; border.color: "#dbe8ff" }
                        onAccepted: sendButton.clicked()
                    }
                    Button {
                        id: sendButton
                        text: "发送"
                        font.pixelSize: 8
                        onClicked: {
                            var t = composer.text.trim()
                            if (t.length === 0) return
                            composer.text = ""
                            clientApp.sendText(t)
                        }
                    }
                }
            }
        }
    }
    ParallelAnimation {
        id: intro
        NumberAnimation { target: surface; property: "opacity"; from: 0; to: 1; duration: 160; easing.type: Easing.OutCubic }
        NumberAnimation { target: surface; property: "scale"; from: 0.97; to: 1; duration: 180; easing.type: Easing.OutCubic }
    }
}
