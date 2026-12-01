import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Rectangle {
    id: bar
    height: 34
    color: "#ffffff"
    signal settingsRequested()
    signal minimizeRequested()
    signal maximizeRequested()
    signal closeRequested()

    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: "#e3ebf7" }

    // 空白区域拖动窗口；右侧窗口控制按钮单独接收点击。
    MouseArea {
        anchors.fill: parent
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
        Text { text: "AGENT DESKTOP"; color: "#8a9bb0"; font.pixelSize: 8; font.letterSpacing: 1.1 }
        Item { Layout.fillWidth: true }

        Rectangle {
            height: 20; radius: 10
            color: clientApp.backendOnline ? "#f0fdf7" : "#fff7ed"
            border.color: clientApp.backendOnline ? "#cdeee0" : "#fed7aa"
            width: statusRow.width + 16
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
                    text: clientApp.backendState + (clientApp.backendOnline ? " · " + clientApp.latencyMs + "ms" : "")
                    color: clientApp.backendOnline ? "#168b63" : "#9a5b13"
                    font.pixelSize: 8
                }
            }
        }
        Text { text: clientApp.backendBase; color: "#a2b2c6"; font.pixelSize: 8; font.family: "Consolas" }
        Text { text: "Qt " + clientApp.qtVersion; color: "#b6c2d0"; font.pixelSize: 7; font.family: "Consolas" }

        Rectangle {
            visible: clientApp.loggedIn
            width: 38; height: 20; radius: 6
            color: settingsHover.hovered ? "#eef4ff" : "#f8fbff"
            border.color: settingsHover.hovered ? "#c7dcff" : "#e3ebf7"
            Text { anchors.centerIn: parent; text: "设置"; color: "#7d8ca3"; font.pixelSize: 7 }
            HoverHandler { id: settingsHover }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: bar.settingsRequested() }
        }

        Rectangle {
            visible: clientApp.loggedIn
            width: 54; height: 20; radius: 6
            color: logoutHover.hovered ? "#fff5f5" : "#f8fbff"
            border.color: logoutHover.hovered ? "#fecaca" : "#e3ebf7"
            Text { anchors.centerIn: parent; text: "退出"; color: logoutHover.hovered ? "#b91c1c" : "#8a9bb0"; font.pixelSize: 8 }
            HoverHandler { id: logoutHover }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: clientApp.logout() }
        }

        Item {
            id: controls
            width: 90; height: 34
            Row {
                anchors.fill: parent
                Repeater {
                    model: [
                        { glyph: "—", action: "min" },
                        { glyph: "□", action: "max" },
                        { glyph: "×", action: "close" }
                    ]
                    Rectangle {
                        width: 30; height: 34
                        color: hover.hovered ? (modelData.action === "close" ? "#fee2e2" : "#eef4ff") : "transparent"
                        Text {
                            anchors.centerIn: parent
                            text: modelData.glyph
                            color: modelData.action === "close" && hover.hovered ? "#b91c1c" : "#6b7c95"
                            font.pixelSize: modelData.action === "close" ? 15 : 11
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
