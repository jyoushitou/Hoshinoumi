import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import "components"

ApplicationWindow {
    id: root
    property bool leftPaneOpen: true
    property bool rightPaneOpen: true
    property bool dualPane: false
    property string activePage: "chat"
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


    function minimizeAnimated() {
        if (root.visibility === Window.Minimized) return
        minimizeAnim.restart()
    }
    function maximizeAnimated() {
        maximizeAnim.restart()
    }
    function closeAnimated() {
        closeAnim.restart()
    }

    onVisibilityChanged: {
        if (root.visibility !== Window.Minimized) {
            windowSurface.opacity = 1
            windowSurface.scale = 1
        }
    }

    ParallelAnimation {
        id: minimizeAnim
        NumberAnimation { target: windowSurface; property: "opacity"; to: 0; duration: 150; easing.type: Easing.InCubic }
        NumberAnimation { target: windowSurface; property: "scale"; to: 0.96; duration: 150; easing.type: Easing.InCubic }
        onFinished: clientApp.minimizeWindow()
    }

    SequentialAnimation {
        id: maximizeAnim
        NumberAnimation { target: windowSurface; property: "opacity"; to: 0.82; duration: 90; easing.type: Easing.OutCubic }
        ScriptAction { script: clientApp.toggleMaximize() }
        NumberAnimation { target: windowSurface; property: "opacity"; to: 1; duration: 170; easing.type: Easing.OutCubic }
    }

    ParallelAnimation {
        id: closeAnim
        NumberAnimation { target: windowSurface; property: "opacity"; to: 0; duration: 140; easing.type: Easing.InCubic }
        NumberAnimation { target: windowSurface; property: "scale"; to: 0.96; duration: 140; easing.type: Easing.InCubic }
        onFinished: clientApp.closeWindow()
    }

    Rectangle {
        id: windowSurface
        anchors.fill: parent
        radius: root.visibility === Window.Maximized ? 0 : 12
        color: "#f2f7fd"
        clip: true
        transformOrigin: Item.Center

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TitleBar {
            z: 120
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            onSettingsRequested: root.settingsOpen = true
            onToggleLeftRequested: root.leftPaneOpen = !root.leftPaneOpen
            onToggleRightRequested: root.rightPaneOpen = !root.rightPaneOpen
            onDualRequested: root.dualPane = !root.dualPane
            onMinimizeRequested: root.minimizeAnimated()
            onMaximizeRequested: root.maximizeAnimated()
            onCloseRequested: root.closeAnimated()
        }
        MenuBarStrip {
            visible: !clientApp.compactMode
            Layout.fillWidth: true
            Layout.preferredHeight: 28
        }

        RowLayout {
            visible: root.activePage !== "memory" && root.activePage !== "relation" && root.activePage !== "savings" && root.activePage !== "weekly" && root.activePage !== "info" && root.activePage !== "persona"
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            NavRail {
                visible: !clientApp.compactMode
                Layout.preferredWidth: clientApp.compactMode ? 0 : 56
                Layout.fillHeight: true
                activeKey: root.activePage
                onPageRequested: function(key) {
                    root.activePage = key
                    if (key === "memory") clientApp.loadMemories()
                    if (key === "relation") clientApp.loadRelation()
                    if (key === "savings") clientApp.loadSavings()
                    if (key === "weekly") clientApp.loadWeeklyPlan()
                    if (key === "info") clientApp.loadInfo()
                    if (key === "persona") clientApp.loadPersonas()
                }
            }

            SplitView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                orientation: Qt.Horizontal
                handle: SplitHandle {}

                ConversationPane {
                    visible: !clientApp.compactMode && root.leftPaneOpen
                    SplitView.minimumWidth: clientApp.compactMode ? 0 : 220
                    SplitView.maximumWidth: 440
                    SplitView.preferredWidth: 292
                    SplitView.fillHeight: true
                    activeKey: root.agentMode ? "agent" : "chat"
                }

                ChatPane {
                    SplitView.fillWidth: true
                    SplitView.minimumWidth: clientApp.compactMode ? 0 : 420
                    SplitView.fillHeight: true
                    agentMode: root.agentMode
                }

                ContextPane {
                    visible: !clientApp.compactMode && root.rightPaneOpen && !root.dualPane
                    SplitView.minimumWidth: clientApp.compactMode ? 0 : 220
                    SplitView.maximumWidth: 480
                    SplitView.preferredWidth: 304
                    SplitView.fillHeight: true
                    agentMode: root.agentMode
                }
            }
        }

        PersonaPane {
            visible: root.activePage === "persona"
            Layout.fillWidth: true
            Layout.fillHeight: true
        }

        InfoPane {
            visible: root.activePage === "info"
            Layout.fillWidth: true
            Layout.fillHeight: true
        }

        WeeklyPane {
            visible: root.activePage === "weekly"
            Layout.fillWidth: true
            Layout.fillHeight: true
        }

        SavingsPane {
            visible: root.activePage === "savings"
            Layout.fillWidth: true
            Layout.fillHeight: true
        }

        RelationPane {
            visible: root.activePage === "relation"
            Layout.fillWidth: true
            Layout.fillHeight: true
        }

        MemoryPane {
            visible: root.activePage === "memory"
            Layout.fillWidth: true
            Layout.fillHeight: true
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
