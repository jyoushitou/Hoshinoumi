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
    property string activeGroup: "chat"
    property bool floatSmoke: false
    property bool statusFloatSmoke: false
    property bool personaNewSmoke: false
    property var pageCache: ({})
    onFloatSmokeChanged: if (floatSmoke) floatingChat.openAt(root.x + 220, root.y + 180)
    onStatusFloatSmokeChanged: if (statusFloatSmoke) floatingStatus.openAt(root.x + 900, root.y + 180)
    function openPage(key) {
        var cache = root.pageCache
        cache[key] = true
        root.pageCache = cache
        root.activePage = key
        if (key === "chat") return
        if (key === "memory") clientApp.loadMemories()
        else if (key === "relation") clientApp.loadRelation()
        else if (key === "savings") clientApp.loadSavings()
        else if (key === "weekly") clientApp.loadWeeklyPlan()
        else if (key === "info") clientApp.loadInfo()
        else if (key === "persona") clientApp.loadPersonas()
        else if (key === "commands") clientApp.loadCommands()
        else if (key === "tasks") clientApp.loadTasks()
        else if (key === "logs") clientApp.loadLogs(100)
        else if (key === "settings") {}
        else if (key === "files") clientApp.loadFiles()
    }
    function openGroup(key) {
        root.activeGroup = key
        if (key === "chat") openPage("chat")
        else if (key === "work") openPage("tasks")
        else if (key === "data") openPage("memory")
        else if (key === "life") openPage("savings")
        else if (key === "system") openPage("info")
    }
    width: 1440
    height: 900
    minimumWidth: 1180
    minimumHeight: 760
    visible: true
    color: "transparent"
    title: "Hoshinoumi · Qt " + clientApp.appVersion
    flags: Qt.Window | Qt.FramelessWindowHint

    property bool agentMode: false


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
            onSettingsRequested: root.openPage("settings")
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
            onActionRequested: function(action) {
                if (action === "toggleLeft") root.leftPaneOpen = !root.leftPaneOpen
                else if (action === "toggleRight") root.rightPaneOpen = !root.rightPaneOpen
                else if (action === "dual") root.dualPane = !root.dualPane
                else if (action === "compact") clientApp.toggleCompactMode()
                else if (action === "logout") clientApp.logout()
                else if (action === "home") root.openPage("chat")
                else root.openPage(action)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            NavRail {
                visible: !clientApp.compactMode
                Layout.preferredWidth: clientApp.compactMode ? 0 : 56
                Layout.fillHeight: true
                activeKey: root.activeGroup
                onGroupRequested: function(key) { root.openGroup(key) }
                onSettingsRequested: root.openPage("settings")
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
                    activeKey: root.activePage
                    activeGroup: root.activeGroup
                    onPageRequested: function(key) { root.openPage(key) }
                }

                Item {
                    SplitView.fillWidth: true
                    SplitView.minimumWidth: clientApp.compactMode ? 0 : 420
                    SplitView.fillHeight: true

                    StackLayout {
                        anchors.fill: parent
                        currentIndex: {
                            if (root.activePage === "memory") return 1
                            if (root.activePage === "relation") return 2
                            if (root.activePage === "savings") return 3
                            if (root.activePage === "weekly") return 4
                            if (root.activePage === "info") return 5
                            if (root.activePage === "persona") return 6
                            if (root.activePage === "commands") return 7
                            if (root.activePage === "tasks") return 8
                            if (root.activePage === "logs") return 9
                            if (root.activePage === "settings") return 10
                            if (root.activePage === "files") return 11
                            return 0
                        }

                        ChatPane {
                            agentMode: root.agentMode
                            onDetachRequested: function(sceneX, sceneY) { clientApp.showDragPreview("chat", root.x + sceneX, root.y + sceneY) }
                            onDetachMoved: function(sceneX, sceneY) { clientApp.moveDragPreview(root.x + sceneX, root.y + sceneY) }
                            onDetachFinished: function(sceneX, sceneY) {
                                // 松手由 C++ 全局鼠标轮询统一处理
                            }
                        }
                        Loader { active: root.activePage === "memory" || root.pageCache["memory"] === true; asynchronous: true; source: "qrc:/components/MemoryPane.qml" }
                        Loader { active: root.activePage === "relation" || root.pageCache["relation"] === true; asynchronous: true; source: "qrc:/components/RelationPane.qml" }
                        Loader { active: root.activePage === "savings" || root.pageCache["savings"] === true; asynchronous: true; source: "qrc:/components/SavingsPane.qml" }
                        Loader { active: root.activePage === "weekly" || root.pageCache["weekly"] === true; asynchronous: true; source: "qrc:/components/WeeklyPane.qml" }
                        Loader { active: root.activePage === "info" || root.pageCache["info"] === true; asynchronous: true; source: "qrc:/components/InfoPane.qml" }
                        Loader { active: root.activePage === "persona" || root.pageCache["persona"] === true; asynchronous: true; source: "qrc:/components/PersonaPane.qml" }
                        Loader { active: root.activePage === "commands" || root.pageCache["commands"] === true; asynchronous: true; source: "qrc:/components/CommandPane.qml" }
                        Loader { active: root.activePage === "tasks" || root.pageCache["tasks"] === true; asynchronous: true; source: "qrc:/components/TasksPane.qml" }
                        Loader { active: root.activePage === "logs" || root.pageCache["logs"] === true; asynchronous: true; source: "qrc:/components/LogsPane.qml" }
                        Loader { active: root.activePage === "settings" || root.pageCache["settings"] === true; asynchronous: true; source: "qrc:/components/SettingsPane.qml" }
                        Loader { active: root.activePage === "files" || root.pageCache["files"] === true; asynchronous: true; source: "qrc:/components/FilesPane.qml" }
                    }
                }

                ContextPane {
                    onPageRequested: function(key) { root.openPage(key) }
                    onStatusDetachRequested: function(sceneX, sceneY) { clientApp.showDragPreview("status", root.x + sceneX, root.y + sceneY) }
                    onStatusDragMoved: function(sceneX, sceneY) { clientApp.moveDragPreview(root.x + sceneX, root.y + sceneY) }
                    onStatusDragFinished: function(sceneX, sceneY) {
                        // 松手由 C++ 全局鼠标轮询统一处理
                    }
                    visible: !clientApp.compactMode && root.rightPaneOpen && !root.dualPane
                    SplitView.minimumWidth: clientApp.compactMode ? 0 : 220
                    SplitView.maximumWidth: 480
                    SplitView.preferredWidth: 304
                    SplitView.fillHeight: true
                    agentMode: root.agentMode
                }
            }
        }
    }

    }

    FloatingChatWindow {
        id: floatingChat
        onVisibleChanged: if (visible) root.rightPaneOpen = false
    }
    FloatingStatusWindow {
        id: floatingStatus
        property bool restoreRightPane: false
        onVisibleChanged: {
            if (visible) {
                restoreRightPane = root.rightPaneOpen
                root.rightPaneOpen = false
            } else if (restoreRightPane) {
                root.rightPaneOpen = true
            }
        }
    }

    Connections {
        target: clientApp
        function onDragPreviewFinished(kind, x, y) {
            if (kind === "chat") floatingChat.openAt(x, y)
            else floatingStatus.openAt(x, y)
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
