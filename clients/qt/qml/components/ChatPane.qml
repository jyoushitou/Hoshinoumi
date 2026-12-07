import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtMultimedia

Rectangle {
    id: pane
    property bool agentMode: false
    property bool searchOpen: false
    signal detachRequested(real sceneX, real sceneY)
    signal detachMoved(real sceneX, real sceneY)
    signal detachFinished(real sceneX, real sceneY)
    property bool detaching: false
    color: "#ffffff"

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

    function sendCurrent() {
        if (clientApp.sending) return
        const text = composer.text.trim()
        if (!text) return
        composer.text = ""
        clientApp.sendText(text)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true; height: 66; color: "#ffffff"
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                cursorShape: pane.detaching ? Qt.ClosedHandCursor : Qt.ArrowCursor
                property point startPoint
                property point lastPoint
                onPressed: function(mouse) { startPoint = mapToItem(null, mouse.x, mouse.y); lastPoint = startPoint; pane.detaching = false }
                onPositionChanged: function(mouse) {
                    if (!pressed || pane.detaching) return
                    var now = mapToItem(null, mouse.x, mouse.y)
                    if (Math.abs(now.x - startPoint.x) + Math.abs(now.y - startPoint.y) > 12) {
                        pane.detaching = true
                        pane.detachRequested(now.x, now.y)
                    } else if (pane.detaching) {
                        pane.detachMoved(now.x, now.y)
                    }
                    lastPoint = now
                }
                onReleased: {
                    if (pane.detaching) { pane.detaching = false; pane.detachFinished(lastPoint.x, lastPoint.y) }
                }
            }
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: "#e3ebf7" }
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 18; anchors.rightMargin: 16; spacing: 9
                Rectangle { width: 34; height: 34; radius: 10; color: "#dbeafe"
                    Text { anchors.centerIn: parent; text: pane.agentMode ? "A" : String(clientApp.activeConversationName || "友").slice(0, 1); color: "#1d4ed8"; font.pixelSize: 13; font.bold: true } }
                ColumnLayout { spacing: 2
                    Text { text: pane.agentMode ? "Agent 运行 #128" : (clientApp.activeConversationName || "友利奈绪"); color: "#1e3a5f"; font.pixelSize: 13; font.bold: true }
                    RowLayout { spacing: 5
                        Text {
                            text: pane.agentMode ? "本地执行器 · 8 步上限" : (clientApp.activeConversationType === "group" ? "群聊 · " + clientApp.activeMemberCount + " 人" : "私聊 · 记忆同步")
                            color: "#8a9bb0"; font.pixelSize: 8
                            MouseArea {
                                anchors.fill: parent
                                enabled: clientApp.activeConversationType === "group"
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: { clientApp.loadGroupMembers(); groupDialog.open() }
                            }
                        }
                        Rectangle { width: 30; height: 14; radius: 7; color: "#eefbf5"; Text { anchors.centerIn: parent; text: "在线"; color: "#168b63"; font.pixelSize: 7 } }
                    }
                }
                Item { Layout.fillWidth: true }
                Rectangle { width: 78; height: 27; radius: 8; color: "#f8fbff"; border.color: "#e3ebf7"
                    Row { anchors.centerIn: parent; spacing: 4
                        Text { text: "Chat"; color: pane.agentMode ? "#607795" : "#2563eb"; font.pixelSize: 8; font.bold: !pane.agentMode }
                        Text { text: "·"; color: "#cbd5e1"; font.pixelSize: 8 }
                        Text { text: "Agent"; color: pane.agentMode ? "#2563eb" : "#607795"; font.pixelSize: 8; font.bold: pane.agentMode }
                    }
                }
                Rectangle {
                    width: 82; height: 27; radius: 8; color: "#ffffff"; border.color: "#e3ebf7"
                    Text { anchors.centerIn: parent; text: "? 搜索当前"; color: "#607795"; font.pixelSize: 8 }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: { pane.searchOpen = !pane.searchOpen; if (pane.searchOpen) searchField.forceActiveFocus() } }
                }
                Text { text: "..."; color: "#8a9bb0"; font.pixelSize: 11 }
            }
        }

        Rectangle {
            id: searchPanel
            visible: pane.searchOpen
            Layout.fillWidth: true
            height: 148
            color: "#f8fbff"
            border.color: "#dbe8ff"
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 6
                RowLayout {
                    spacing: 6
                    TextField {
                        id: searchField
                        Layout.fillWidth: true
                        height: 30
                        placeholderText: "全局搜索消息"
                        font.pixelSize: 9
                        color: "#314a65"
                        selectByMouse: true
                        onTextChanged: searchTimer.restart()
                        background: Rectangle { radius: 7; color: "#ffffff"; border.color: searchField.activeFocus ? "#93b7fa" : "#dbe8ff" }
                    }
                    Rectangle {
                        width: 22; height: 24; radius: 5; color: "transparent"
                        Text { anchors.centerIn: parent; text: "×"; color: "#8a9bb0"; font.pixelSize: 15 }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: { pane.searchOpen = false; clientApp.clearSearch() } }
                    }
                }
                Timer {
                    id: searchTimer
                    interval: 260
                    onTriggered: clientApp.searchMessages(searchField.text)
                }
                Text {
                    visible: searchField.text.length === 0
                    text: "输入关键词全局搜索消息"
                    color: "#9aabc0"; font.pixelSize: 8
                }
                ListView {
                    id: searchResultList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: clientApp.searchResults
                    delegate: Rectangle {
                        width: searchResultList.width
                        height: 30
                        color: resultHover.hovered ? "#eef4ff" : "transparent"
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 4; anchors.rightMargin: 4; spacing: 6
                            Text { text: modelData.role === "user" ? "你" : "友"; color: "#2563eb"; font.pixelSize: 8; font.bold: true }
                            Text { text: String(modelData.target_name || ""); color: "#8a9bb0"; font.pixelSize: 7; elide: Text.ElideRight; Layout.maximumWidth: 90 }
                            Text { text: String(modelData.content || "").replace(/\n/g, " "); color: "#405872"; font.pixelSize: 8; elide: Text.ElideRight; Layout.fillWidth: true }
                            Text { text: String(modelData.created_at || "").slice(11, 16); color: "#a2b2c6"; font.pixelSize: 7 }
                        }
                        HoverHandler { id: resultHover }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                const wanted = String(modelData.id)
                                const target = String(modelData.target_id || "")
                                if (target && target !== clientApp.activeTarget) {
                                    clientApp.selectConversation(target)
                                    pane.searchOpen = false
                                    return
                                }
                                for (let i = 0; i < clientApp.messages.length; i++) {
                                    if (String(clientApp.messages[i].id) === wanted) {
                                        messageList.positionViewAtIndex(i, ListView.Center)
                                        break
                                    }
                                }
                                pane.searchOpen = false
                            }
                        }
                    }
                }
            }
        }

        Loader {
            Layout.fillWidth: true; Layout.fillHeight: true
            active: pane.agentMode
            visible: pane.agentMode
            source: "AgentRunPane.qml"
            Layout.leftMargin: 14; Layout.rightMargin: 14; Layout.topMargin: 14; Layout.bottomMargin: 14
        }

        ColumnLayout {
            visible: !pane.agentMode
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0
            Text { Layout.alignment: Qt.AlignHCenter; Layout.topMargin: 10; text: "今天 · 消息记录"; color: "#a2b2c6"; font.pixelSize: 8 }
            Rectangle {
                visible: clientApp.hasMoreHistory
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 6
                width: 84; height: 22; radius: 6; color: "#f8fbff"; border.color: "#e3ebf7"
                Text { anchors.centerIn: parent; text: clientApp.messagesLoading ? "加载中…" : "加载更早"; color: "#2563eb"; font.pixelSize: 8 }
                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.loadOlderHistory() }
            }
            ListView {
                id: messageList
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 7
                model: clientApp.messages
                onCountChanged: positionViewAtEnd()
                Component.onCompleted: positionViewAtEnd()
                delegate: Item {
                    width: messageList.width
                    height: Math.max(contentColumn.height, 24) + 14
                    Row {
                        layoutDirection: modelData.role === "user" ? Qt.RightToLeft : Qt.LeftToRight
                        anchors.right: modelData.role === "user" ? parent.right : undefined
                        anchors.left: modelData.role === "user" ? undefined : parent.left
                        anchors.leftMargin: 18; anchors.rightMargin: 18
                        spacing: 7
                        Rectangle {
                            width: 24; height: 24; radius: 7
                            color: modelData.role === "user" ? "#2563eb" : "#eef4ff"
                            anchors.bottom: parent.bottom
                            Text {
                                anchors.centerIn: parent
                                text: modelData.role === "user" ? "你" : String(clientApp.activeConversationName || "友").slice(0, 1)
                                color: modelData.role === "user" ? "#ffffff" : "#1d4ed8"
                                font.pixelSize: 8; font.bold: true
                            }
                        }
                        Column {
                            id: contentColumn
                            spacing: 2
                            width: bubble.width > 0 ? bubble.width : 160
                            Image {
                                visible: !modelData.recalled && modelData.image_url && modelData.image_url.length > 0
                                source: modelData.image_url || ""
                                width: modelData.kind === "sticker" ? 110 : 230
                                height: modelData.kind === "sticker" ? 110 : 230
                                fillMode: Image.PreserveAspectFit
                                asynchronous: true
                                cache: false
                            }
                            Rectangle {
                                visible: !modelData.recalled && modelData.kind === "voice" && modelData.audio_url && modelData.audio_url.length > 0
                                width: 230; height: 34; radius: 7; color: "#f4f9ff"; border.color: "#dbe8ff"
                                Row {
                                    anchors.centerIn: parent; spacing: 7
                                    Text { text: "▶"; color: "#2563eb"; font.pixelSize: 10 }
                                    Text { text: "语音消息"; color: "#526982"; font.pixelSize: 8 }
                                }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: voicePlayer.play() }
                                MediaPlayer { id: voicePlayer; source: modelData.audio_url || ""; audioOutput: AudioOutput {} }
                            }
                            Row {
                                visible: !modelData.recalled && (modelData.image_url || modelData.audio_url)
                                spacing: 10
                                Text {
                                    text: "下载"; color: "#8a9bb0"; font.pixelSize: 7
                                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.downloadMedia(modelData.image_url || modelData.audio_url, modelData.kind || "image") }
                                }
                                Text {
                                    text: "打开"; color: "#8a9bb0"; font.pixelSize: 7
                                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.openMedia(modelData.image_url || modelData.audio_url, modelData.kind || "image") }
                                }
                                Text {
                                    text: "分享"; color: "#8a9bb0"; font.pixelSize: 7
                                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.shareMedia(modelData.image_url || modelData.audio_url, modelData.kind || "image") }
                                }
                            }
                            Rectangle {
                                id: bubble
                                visible: !((!modelData.recalled) && (modelData.kind === "voice" || modelData.kind === "sticker" || (modelData.image_url && modelData.content === "[图片]")))
                                width: Math.min(430, textItem.implicitWidth + 22)
                                height: textItem.implicitHeight + 16
                                radius: 10
                                color: modelData.recalled ? "#f3f5f8" : (modelData.role === "user" ? "#2563eb" : "#eef4ff")
                                border.color: modelData.recalled ? "#e3ebf7" : (modelData.role === "user" ? "#2563eb" : "#e3ebf7")
                                Text {
                                    id: textItem
                                    anchors.centerIn: parent
                                    width: Math.min(410, implicitWidth)
                                    text: modelData.recalled ? (modelData.recall_notice || "[消息已撤回]") : pane.cleanMessage(modelData.content)
                                    color: modelData.recalled ? "#9aabc0" : (modelData.role === "user" ? "#ffffff" : "#314a65")
                                    font.pixelSize: 10
                                    font.italic: modelData.recalled
                                    wrapMode: Text.Wrap
                                }
                            }
                            Text {
                                width: parent.width
                                text: modelData.pending ? "发送中…" : (modelData.failed ? "发送失败" : String(modelData.created_at || "").slice(11, 16) + (modelData.role === "user" ? " · 已读" : ""))
                                color: modelData.failed ? "#b91c1c" : "#a2b2c6"; font.pixelSize: 7
                                horizontalAlignment: modelData.role === "user" ? Text.AlignRight : Text.AlignLeft
                                elide: Text.ElideLeft
                                maximumLineCount: 1
                            }
                            Menu {
                                id: messageMenu
                                MenuItem {
                                    text: "重试"
                                    visible: modelData.role === "user" && modelData.failed
                                    onTriggered: clientApp.retryFailed(String(modelData.id))
                                }
                                MenuItem {
                                    text: "撤回"
                                    visible: modelData.role === "user" && !modelData.pending && !modelData.failed && !modelData.recalled
                                    onTriggered: clientApp.recallMessage(String(modelData.id))
                                }
                            }
                            TapHandler {
                                acceptedButtons: Qt.RightButton
                                onTapped: messageMenu.popup()
                            }
                        }
                    }
                }
            }
            Text {
                visible: clientApp.messagesLoading && clientApp.messages.length === 0
                Layout.alignment: Qt.AlignHCenter
                text: "加载历史…"; color: "#9aabc0"; font.pixelSize: 8
            }
            Text {
                visible: !clientApp.messagesLoading && clientApp.messages.length === 0
                Layout.alignment: Qt.AlignHCenter
                text: clientApp.historyError.length ? clientApp.historyError : "还没有消息"
                color: clientApp.historyError.length ? "#b91c1c" : "#9aabc0"
                font.pixelSize: 8
            }
            Item { Layout.fillWidth: true; Layout.preferredHeight: 6 }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: "#e3ebf7" }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 14; Layout.rightMargin: 14
            Layout.topMargin: 10; Layout.bottomMargin: 10
            spacing: 7
            RowLayout {
                spacing: 6
                Text { text: "Chat"; color: "#2563eb"; font.pixelSize: 8; font.bold: true }
                Text { text: "Code"; color: "#8a9bb0"; font.pixelSize: 8 }
                Text { text: "Agent"; color: "#8a9bb0"; font.pixelSize: 8 }
                Text { text: "Shell"; color: "#8a9bb0"; font.pixelSize: 8 }
                Item { Layout.fillWidth: true }
                Text { text: "Ctrl+Enter 发送"; color: "#a2b2c6"; font.pixelSize: 7 }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                TextField {
                    id: composer
                    Layout.fillWidth: true
                    height: 42
                    placeholderText: pane.agentMode ? "给 Agent 下指令，或 @工具…" : "和奈绪说点什么…"
                    font.pixelSize: 10
                    color: "#314a65"
                    selectByMouse: true
                    onAccepted: pane.sendCurrent()
                    background: Rectangle {
                        radius: 10; color: "#f8fbff"; border.color: composer.activeFocus ? "#93b7fa" : "#dbe8ff"
                    }
                }
                Rectangle {
                    width: 48; height: 34; radius: 8
                    color: clientApp.sending ? "#93b7fa" : "#2563eb"
                    Text { anchors.centerIn: parent; text: clientApp.sending ? "…" : "发送"; color: "#ffffff"; font.pixelSize: 9; font.bold: true }
                    MouseArea { anchors.fill: parent; enabled: !clientApp.sending; cursorShape: Qt.PointingHandCursor; onClicked: pane.sendCurrent() }
                }
            }
            Text {
                visible: clientApp.sendError.length > 0
                text: clientApp.sendError
                color: "#b91c1c"; font.pixelSize: 8
            }
            Text {
                visible: clientApp.recallError.length > 0
                text: clientApp.recallError
                color: "#b91c1c"; font.pixelSize: 8
            }
            Text {
                visible: clientApp.mediaError.length > 0
                text: clientApp.mediaError
                color: "#b91c1c"; font.pixelSize: 8
            }
            Text {
                visible: clientApp.mediaNotice.length > 0
                text: clientApp.mediaNotice
                color: "#168b63"; font.pixelSize: 8
            }
            Text {
                visible: clientApp.recordError.length > 0
                text: clientApp.recordError
                color: "#b91c1c"; font.pixelSize: 8
            }
            RowLayout { spacing: 10
                Text {
                    text: "+ 图片"; color: "#8a9bb0"; font.pixelSize: 8
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: imageDialog.open() }
                }
                Text {
                    text: clientApp.recording ? "停止录音" : "录音"
                    color: clientApp.recording ? "#dc2626" : "#8a9bb0"; font.pixelSize: 8
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.toggleRecording() }
                }
                Text {
                    text: "语音文件"; color: "#8a9bb0"; font.pixelSize: 8
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: audioDialog.open() }
                }
                Text {
                    text: "表情"; color: "#8a9bb0"; font.pixelSize: 8
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: { clientApp.loadStickers(); stickerDialog.open() } }
                }
                Text {
                    text: "工具"; color: "#8a9bb0"; font.pixelSize: 8
                }
                Item { Layout.fillWidth: true }
                Text { text: "DESIGN DRAFT · QT/QML"; color: "#c0ccda"; font.pixelSize: 7; font.letterSpacing: 1 }
            }
        }
    }

    Dialog {
        id: stickerDialog
        title: "表情"
        modal: true
        width: 420
        height: 360
        standardButtons: Dialog.Close
        footer: Item {
            height: 32
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                Text { text: "本地缓存保留 30 天"; color: "#9aabc0"; font.pixelSize: 7 }
                Item { Layout.fillWidth: true }
                Button {
                    text: "重新下载"
                    font.pixelSize: 8
                    onClicked: clientApp.redownloadStickers()
                }
            }
        }
        contentItem: GridView {
            clip: true
            cellWidth: 84
            cellHeight: 84
            model: clientApp.stickers
            delegate: Rectangle {
                width: 76; height: 76; radius: 8; color: "#f8fbff"; border.color: "#e3ebf7"
                Image {
                    anchors.fill: parent; anchors.margins: 4
                    source: modelData.url || ""
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    cache: false
                }
                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: { clientApp.sendSticker(modelData.url || ""); stickerDialog.close() } }
            }
        }
    }

    Dialog {
        id: groupDialog
        title: "群成员 · " + clientApp.activeMemberCount + " 人"
        modal: true
        width: 360
        height: 360
        standardButtons: Dialog.Close
        contentItem: ListView {
            clip: true
            model: clientApp.groupMembers
            delegate: Rectangle {
                width: ListView.view.width
                height: 32
                color: "transparent"
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 4; spacing: 8
                    Rectangle { width: 22; height: 22; radius: 7; color: "#eef4ff"; Text { anchors.centerIn: parent; text: "友"; color: "#1d4ed8"; font.pixelSize: 8; font.bold: true } }
                    Text { text: String(modelData.name || modelData.id); color: "#314a65"; font.pixelSize: 9; Layout.fillWidth: true }
                    Text { text: String(modelData.id); color: "#9aabc0"; font.pixelSize: 7; font.family: "Consolas" }
                }
            }
        }
    }

    FileDialog {
        id: imageDialog
        title: "选择图片"
        nameFilters: ["图片 (*.png *.jpg *.jpeg *.webp *.gif)"]
        onAccepted: clientApp.sendImageFile(selectedFile)
    }
    FileDialog {
        id: audioDialog
        title: "选择语音文件"
        nameFilters: ["音频 (*.webm *.ogg *.mp3 *.m4a *.wav)"]
        onAccepted: clientApp.sendAudioFile(selectedFile)
    }
}
