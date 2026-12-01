import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import "components"

ApplicationWindow {
    id: root
    width: 1440
    height: 900
    minimumWidth: 1180
    minimumHeight: 760
    visible: true
    color: "transparent"
    title: "Hoshinoumi · Qt " + clientApp.appVersion
    flags: Qt.Window | Qt.FramelessWindowHint

    property bool agentMode: false
    property bool settingsOpen: false


    Rectangle {
        id: windowSurface
        anchors.fill: parent
        radius: root.visibility === Window.Maximized ? 0 : 12
        color: "#f2f7fd"
        clip: true

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TitleBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            onSettingsRequested: root.settingsOpen = true
        }
        MenuBarStrip {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            NavRail {
                Layout.preferredWidth: 56
                Layout.fillHeight: true
                activeKey: root.agentMode ? "agent" : "chat"
            }

            SplitView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                orientation: Qt.Horizontal
                handle: SplitHandle {}

                ConversationPane {
                    SplitView.minimumWidth: 220
                    SplitView.maximumWidth: 440
                    SplitView.preferredWidth: 292
                    SplitView.fillHeight: true
                    activeKey: root.agentMode ? "agent" : "chat"
                }

                ChatPane {
                    SplitView.fillWidth: true
                    SplitView.minimumWidth: 420
                    SplitView.fillHeight: true
                    agentMode: root.agentMode
                }

                ContextPane {
                    SplitView.minimumWidth: 220
                    SplitView.maximumWidth: 480
                    SplitView.preferredWidth: 304
                    SplitView.fillHeight: true
                    agentMode: root.agentMode
                }
            }
        }
    }

    }

    Rectangle {
        id: pushToast
        visible: clientApp.loggedIn && clientApp.lastPush.length > 0
        z: 90
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: 18
        anchors.bottomMargin: 18
        width: 300
        height: toastText.height + 42
        radius: 10
        color: "#ffffff"
        border.color: "#c7dcff"
        Text {
            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
            anchors.margins: 11
            text: "奈绪 · 主动消息"
            color: "#1d4ed8"; font.pixelSize: 8; font.bold: true
        }
        Text {
            id: toastText
            anchors.left: parent.left; anchors.right: parent.right
            anchors.top: parent.top; anchors.topMargin: 28; anchors.leftMargin: 11; anchors.rightMargin: 11
            text: clientApp.lastPush
            color: "#405872"; font.pixelSize: 9; wrapMode: Text.Wrap
        }
        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.clearPush() }
    }

    LoginOverlay {
        anchors.fill: parent
        z: 100
    }

    SettingsOverlay {
        anchors.fill: parent
        z: 110
        open: root.settingsOpen
        onCloseRequested: root.settingsOpen = false
    }

    // 无边框窗口的系统缩放入口。骨架先保证边缘能拖，细节在 Q1 继续补。
    MouseArea {
        anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom
        width: 5; cursorShape: Qt.SizeHorCursor
        onPressed: clientApp.startSystemResize("left")
    }
    MouseArea {
        anchors.right: parent.right; anchors.top: parent.top; anchors.bottom: parent.bottom
        width: 5; cursorShape: Qt.SizeHorCursor
        onPressed: clientApp.startSystemResize("right")
    }
    MouseArea {
        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
        height: 5; cursorShape: Qt.SizeVerCursor
        onPressed: clientApp.startSystemResize("top")
    }
    MouseArea {
        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
        height: 5; cursorShape: Qt.SizeVerCursor
        onPressed: clientApp.startSystemResize("bottom")
    }
}
