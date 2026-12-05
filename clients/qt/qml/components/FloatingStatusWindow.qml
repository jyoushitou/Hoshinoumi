import QtQuick
import QtQuick.Window
import QtQuick.Controls

Window {
    id: win
    width: 304
    height: 620
    minimumWidth: 240
    minimumHeight: 420
    visible: false
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint

    function follow(sceneX, sceneY) {
        x = Math.max(0, sceneX)
        y = Math.max(0, sceneY)
    }
    function beginDrag(sceneX, sceneY) {
        clientApp.loadRelation()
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
    onVisibleChanged: if (visible) clientApp.roundFloatingWindow(win, 12)
    onWidthChanged: if (visible) clientApp.roundFloatingWindow(win, 12)
    onHeightChanged: if (visible) clientApp.roundFloatingWindow(win, 12)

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
        color: "#f8fbff"
        border.color: "#c7dcff"
        clip: true
        opacity: 1
        scale: 1
        transformOrigin: Item.Center

        ContextPane {
            anchors.fill: parent
            anchors.margins: 0
            agentMode: false
            onPageRequested: function(key) {
                if (key === "memory") clientApp.loadMemories()
                else if (key === "relation") clientApp.loadRelation()
                else if (key === "savings") clientApp.loadSavings()
                else if (key === "weekly") clientApp.loadWeeklyPlan()
                else if (key === "persona") clientApp.loadPersonas()
                win.hide()
            }
        }

        Rectangle {
            width: 22; height: 22; radius: 6
            anchors.right: parent.right; anchors.top: parent.top
            anchors.margins: 7
            color: closeHover.hovered ? "#fff1f2" : "#ffffffdd"
            border.color: "#e3ebf7"
            z: 10
            Text { anchors.centerIn: parent; text: "×"; color: "#8a9bb0"; font.pixelSize: 14 }
            HoverHandler { id: closeHover }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: win.hide() }
        }

        // 顶部窄条只用于移动独立窗口，不改变卡片内容
        MouseArea {
            anchors.left: parent.left
            anchors.top: parent.top
            width: parent.width - 32
            height: 8
            z: 9
            onPressed: win.startSystemMove()
        }
    }
    ParallelAnimation {
        id: intro
        NumberAnimation { target: surface; property: "opacity"; from: 0; to: 1; duration: 160; easing.type: Easing.OutCubic }
        NumberAnimation { target: surface; property: "scale"; from: 0.97; to: 1; duration: 180; easing.type: Easing.OutCubic }
    }
}
