import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Window

Rectangle {
    id: bar
    height: 34
    color: "#ffffff"
    signal settingsRequested()
    signal toggleLeftRequested()
    signal toggleRightRequested()
    signal dualRequested()
    signal minimizeRequested()
    signal maximizeRequested()
    signal closeRequested()

    property bool windowMaximized: Window.window ? Window.window.visibility === Window.Maximized : false

    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: "#e3ebf7" }

    // 标题栏拖动热区（右侧窗口按钮除外）
    MouseArea {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: Math.max(0, parent.width - 140)
        z: 5
        acceptedButtons: Qt.LeftButton
        onPressed: clientApp.startSystemMove()
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 0
        spacing: 8

        Rectangle {
            width: 18; height: 18; radius: 5
            color: "#eef4ff"; border.color: "#dbe8ff"
            Text { anchors.centerIn: parent; text: "H"; color: "#2563eb"; font.pixelSize: 10; font.bold: true }
        }
        Text { text: "HOSHINOUMI"; color: "#1e3a5f"; font.pixelSize: 10; font.bold: true; font.letterSpacing: 1.4 }
        Rectangle { width: 1; height: 12; color: "#e3ebf7" }
        Text { visible: !clientApp.compactMode; text: "AGENT DESKTOP"; color: "#8a9bb0"; font.pixelSize: 8; font.letterSpacing: 1.1 }
        Rectangle {
            height: 22; radius: 11
            color: clientApp.backendOnline ? "#f0fdf7" : "#fff7ed"
            border.color: clientApp.backendOnline ? "#cdeee0" : "#fed7aa"
            width: statusText.implicitWidth + 44
            Row {
                id: statusRow
                anchors.centerIn: parent
                spacing: 4
                Rectangle {
                    width: 5; height: 5; radius: 3
                    color: clientApp.backendOnline ? "#1f9d6b" : "#c2410c"
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    id: statusText
                    text: "Chat · " + clientApp.backendState + (clientApp.backendOnline ? " · " + clientApp.latencyMs + "ms" : "") + " · " + clientApp.transportMode
                    color: clientApp.backendOnline ? "#168b63" : "#9a5b13"
                    font.pixelSize: 8
                }
            }
        }
        Item {
            Layout.fillWidth: true
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                onPressed: clientApp.startSystemMove()
            }
        }

        Text { visible: !clientApp.compactMode; text: clientApp.transportEndpoint; color: "#a2b2c6"; font.pixelSize: 8; font.family: "Consolas" }
        Text { visible: !clientApp.compactMode; text: "Qt " + clientApp.qtVersion; color: "#b6c2d0"; font.pixelSize: 7; font.family: "Consolas" }

        Item {
            visible: false
            width: 44; height: 32
            Rectangle {
                anchors.fill: parent; anchors.margins: 4
                radius: 5
                color: settingsHover.hovered ? "#eef4ff" : "transparent"
            }
            Text { anchors.centerIn: parent; text: "设置"; color: settingsHover.hovered ? "#2563eb" : "#7d8ca3"; font.pixelSize: 8 }
            HoverHandler { id: settingsHover }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: bar.settingsRequested() }
        }

        Item {
            visible: false
            width: 44; height: 32
            Rectangle {
                anchors.fill: parent; anchors.margins: 4
                radius: 5
                color: logoutHover.hovered ? "#fff1f2" : "transparent"
            }
            Text { anchors.centerIn: parent; text: "退出"; color: logoutHover.hovered ? "#dc2626" : "#8a9bb0"; font.pixelSize: 8 }
            HoverHandler { id: logoutHover }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.logout() }
        }

        Item {
            visible: false
            width: 46; height: 32
            Rectangle { anchors.fill: parent; anchors.margins: 4; radius: 5; color: sideHover.hovered ? "#eef4ff" : "transparent" }
            Text { anchors.centerIn: parent; text: "侧栏"; color: "#7d8ca3"; font.pixelSize: 7 }
            HoverHandler { id: sideHover }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: bar.toggleLeftRequested() }
        }
        Item {
            visible: false
            width: 46; height: 32
            Rectangle { anchors.fill: parent; anchors.margins: 4; radius: 5; color: rightHover.hovered ? "#eef4ff" : "transparent" }
            Text { anchors.centerIn: parent; text: "资料"; color: "#7d8ca3"; font.pixelSize: 7 }
            HoverHandler { id: rightHover }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: bar.toggleRightRequested() }
        }
        Item {
            visible: false
            width: 46; height: 32
            Rectangle { anchors.fill: parent; anchors.margins: 4; radius: 5; color: dualHover.hovered ? "#eef4ff" : "transparent" }
            Text { anchors.centerIn: parent; text: "双栏"; color: "#7d8ca3"; font.pixelSize: 7 }
            HoverHandler { id: dualHover }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: bar.dualRequested() }
        }

        Item {
            visible: false
            width: 46; height: 32
            Rectangle { anchors.fill: parent; anchors.margins: 4; radius: 5; color: pinHover.hovered ? "#eef4ff" : "transparent" }
            Text { anchors.centerIn: parent; text: clientApp.alwaysOnTop ? "已置顶" : "置顶"; color: clientApp.alwaysOnTop ? "#2563eb" : "#7d8ca3"; font.pixelSize: 7 }
            HoverHandler { id: pinHover }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.toggleAlwaysOnTop() }
        }
        Item {
            visible: false
            width: 46; height: 32
            Rectangle { anchors.fill: parent; anchors.margins: 4; radius: 5; color: pipHover.hovered ? "#eef4ff" : "transparent" }
            Text { anchors.centerIn: parent; text: clientApp.compactMode ? "还原" : "小窗"; color: clientApp.compactMode ? "#2563eb" : "#7d8ca3"; font.pixelSize: 7 }
            HoverHandler { id: pipHover }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.toggleCompactMode() }
        }

        Rectangle { width: 1; height: 14; color: "#e3ebf7"; Layout.leftMargin: 2; Layout.rightMargin: 2 }

        Item {
            id: controls
            width: 138; height: 34
            Row {
                anchors.fill: parent
                Repeater {
                    model: [
                        { action: "min" },
                        { action: "max" },
                        { action: "close" }
                    ]
                    Item {
                        width: 46; height: 34
                        Rectangle {
                            anchors.fill: parent
                            color: hover.hovered ? (modelData.action === "close" ? "#e81123" : "#eef4ff") : "transparent"
                        }
                        Item {
                            anchors.centerIn: parent
                            width: 12; height: 12
                            // 最小化
                            Rectangle {
                                visible: modelData.action === "min"
                                width: 11; height: 1; color: hover.hovered ? "#1e3a5f" : "#6b7c95"
                                anchors.centerIn: parent
                            }
                            // 最大化 / 还原
                            Rectangle {
                                visible: modelData.action === "max" && !bar.windowMaximized
                                width: 9; height: 9; color: "transparent"
                                border.width: 1; border.color: hover.hovered ? "#1e3a5f" : "#6b7c95"
                                anchors.centerIn: parent
                            }
                            Rectangle {
                                visible: modelData.action === "max" && bar.windowMaximized
                                width: 9; height: 9; color: "transparent"
                                border.width: 1; border.color: hover.hovered ? "#1e3a5f" : "#6b7c95"
                                x: 1; y: -1
                            }
                            Rectangle {
                                visible: modelData.action === "max" && bar.windowMaximized
                                width: 9; height: 9; color: "#ffffff"
                                border.width: 1; border.color: hover.hovered ? "#1e3a5f" : "#6b7c95"
                                x: -2; y: 2
                            }
                            // 关闭
                            Rectangle {
                                visible: modelData.action === "close"
                                width: 11; height: 1.3; radius: 0.6
                                color: hover.hovered ? "#ffffff" : "#6b7c95"
                                anchors.centerIn: parent
                                rotation: 45
                            }
                            Rectangle {
                                visible: modelData.action === "close"
                                width: 11; height: 1.3; radius: 0.6
                                color: hover.hovered ? "#ffffff" : "#6b7c95"
                                anchors.centerIn: parent
                                rotation: -45
                            }
                        }
                        HoverHandler { id: hover }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                if (modelData.action === "min") bar.minimizeRequested()
                                else if (modelData.action === "max") bar.maximizeRequested()
                                else bar.closeRequested()
                            }
                        }
                    }
                }
            }
        }
    }
}
