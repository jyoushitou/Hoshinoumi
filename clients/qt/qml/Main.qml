import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

ApplicationWindow {
    id: root
    width: 1440
    height: 900
    minimumWidth: 1180
    minimumHeight: 760
    visible: true
    color: "#f2f7fd"
    title: "Hoshinoumi · Qt " + clientApp.appVersion
    flags: Qt.Window | Qt.FramelessWindowHint

    property bool agentMode: false


    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TitleBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 34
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

    LoginOverlay {
        anchors.fill: parent
        z: 100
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
