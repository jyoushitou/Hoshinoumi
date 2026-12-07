import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: page
    color: "#f2f7fd"
    signal pageRequested(string key)

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout { spacing: 2
                Text { text: "设置"; color: "#1e3a5f"; font.pixelSize: 20; font.bold: true }
                Text { text: "登录 / 连接 / 外观 / 运行时 / 快捷入口"; color: "#8a9bb0"; font.pixelSize: 8 }
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "保存"
                font.pixelSize: 8
                Layout.preferredWidth: 66; Layout.preferredHeight: 30
                background: Rectangle { radius: 6; color: parent.down ? "#1d4ed8" : "#2563eb" }
                contentItem: Text { text: "保存"; color: "#ffffff"; font.pixelSize: 8; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                onClicked: {
                    clientApp.protoPort = parseInt(protoField.text) || 27008
                    clientApp.backendBase = backendField.text.trim()
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            columns: 2
            columnSpacing: 10
            rowSpacing: 10

            Rectangle {
                Layout.fillWidth: true; Layout.preferredHeight: 210; radius: 9
                color: "#ffffff"; border.color: "#e3ebf7"
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 6
                    Text { text: "登录配置"; color: "#314a65"; font.pixelSize: 10; font.bold: true }
                    Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
                    Text { text: "后端 HTTP"; color: "#8a9bb0"; font.pixelSize: 8 }
                    TextField {
                        id: backendField
                        Layout.fillWidth: true
                        text: clientApp.backendBase
                        font.pixelSize: 9; color: "#314a65"
                        background: Rectangle { radius: 6; color: "#f8fbff"; border.color: backendField.activeFocus ? "#93b7fa" : "#dbe8ff" }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Proto 端口"; color: "#8a9bb0"; font.pixelSize: 8 }
                        Item { Layout.fillWidth: true }
                        TextField {
                            id: protoField
                            Layout.preferredWidth: 80
                            text: String(clientApp.protoPort)
                            font.pixelSize: 8; color: "#314a65"
                            horizontalAlignment: TextInput.AlignHCenter
                            validator: IntValidator { bottom: 1; top: 65535 }
                            background: Rectangle { radius: 6; color: "#f8fbff"; border.color: "#dbe8ff" }
                        }
                    }
                    Text { text: "HTTP 用于登录与降级，Proto 优先"; color: "#a2b2c6"; font.pixelSize: 7 }
                    Item { Layout.fillHeight: true }
                    PersonaActionButton { text: "退出登录"; onClicked: clientApp.logout() }
                }
            }

            Rectangle {
                Layout.fillWidth: true; Layout.preferredHeight: 210; radius: 9
                color: "#ffffff"; border.color: "#e3ebf7"
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 6
                    Text { text: "连接与运行时"; color: "#314a65"; font.pixelSize: 10; font.bold: true }
                    Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
                    Text { text: "本地后端        " + (clientApp.backendOnline ? "已连接" : "未连接"); color: clientApp.backendOnline ? "#168b63" : "#b45309"; font.pixelSize: 8 }
                    Text { text: clientApp.backendBase + " · schema 35"; color: "#526982"; font.pixelSize: 8; font.family: "Consolas" }
                    Text { text: "传输            " + clientApp.transportMode + " · " + clientApp.transportEndpoint; color: "#526982"; font.pixelSize: 8 }
                    Text { text: "实时            " + clientApp.realtimeState; color: "#526982"; font.pixelSize: 8 }
                    Text { text: "托盘 / 通知     " + (clientApp.trayAvailable ? "可用" : "不可用") + " / D-Bus"; color: "#526982"; font.pixelSize: 8 }
                    Text { text: "设备            " + clientApp.deviceId.substring(0, 12) + "…"; color: "#8a9bb0"; font.pixelSize: 8; font.family: "Consolas" }
                    Item { Layout.fillHeight: true }
                    RowLayout {
                        Text { text: "紧凑模式"; color: "#526982"; font.pixelSize: 8 }
                        Item { Layout.fillWidth: true }
                        PersonaActionButton { text: clientApp.compactMode ? "还原窗口" : "进入紧凑"; onClicked: clientApp.toggleCompactMode() }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true; Layout.preferredHeight: 168; radius: 9
                color: "#ffffff"; border.color: "#e3ebf7"
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 6
                    Text { text: "快捷入口"; color: "#314a65"; font.pixelSize: 10; font.bold: true }
                    Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 4
                        columnSpacing: 6; rowSpacing: 6
                        Repeater {
                            model: [
                                ["memory", "记忆"], ["relation", "关系"], ["savings", "存钱"], ["weekly", "周计划"],
                                ["persona", "人设"], ["commands", "命令"], ["logs", "日志"], ["info", "信息"]
                            ]
                            Rectangle {
                                Layout.fillWidth: true; height: 30; radius: 6
                                color: hover.hovered ? "#eef4ff" : "#f8fbff"
                                border.color: "#e3ebf7"
                                Text { anchors.centerIn: parent; text: modelData[1]; color: "#526982"; font.pixelSize: 8 }
                                HoverHandler { id: hover }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: page.pageRequested(modelData[0]) }
                            }
                        }
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            Rectangle {
                Layout.fillWidth: true; Layout.preferredHeight: 168; radius: 9
                color: "#ffffff"; border.color: "#e3ebf7"
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 6
                    Text { text: "外观与版本"; color: "#314a65"; font.pixelSize: 10; font.bold: true }
                    Rectangle { Layout.fillWidth: true; height: 1; color: "#eef3fb" }
                    Text { text: "主题            浅色"; color: "#526982"; font.pixelSize: 8 }
                    Text { text: "首帧            " + (clientApp.firstFrameMs > 0 ? clientApp.firstFrameMs + " ms" : "测量中…"); color: "#526982"; font.pixelSize: 8; font.family: "Consolas" }
                    Text { text: "特效            " + (clientApp.effectsEnabled ? "全开" : "已降级"); color: clientApp.effectsEnabled ? "#526982" : "#b45309"; font.pixelSize: 8 }
                    Text { text: "Qt UI          " + clientApp.appVersion; color: "#526982"; font.pixelSize: 8; font.family: "Consolas" }
                    Text { text: "Qt             " + clientApp.qtVersion; color: "#526982"; font.pixelSize: 8; font.family: "Consolas" }
                    Text { text: "显示服务器     " + clientApp.displayServer; color: "#526982"; font.pixelSize: 8; font.family: "Consolas" }
                    Text {
                        text: "屏幕            " + (clientApp.screenInfo.name || "—")
                              + " · " + (clientApp.screenInfo.width || 0) + "×" + (clientApp.screenInfo.height || 0)
                              + " · DPR " + Number(clientApp.screenInfo.dpr || 1).toFixed(2)
                        color: "#526982"; font.pixelSize: 8; font.family: "Consolas"
                        elide: Text.ElideRight; Layout.fillWidth: true
                    }
                    Text { text: "设置文件       " + clientApp.settingsPath; color: "#8a9bb0"; font.pixelSize: 7; font.family: "Consolas"; elide: Text.ElideMiddle; Layout.fillWidth: true }
                    Item { Layout.fillHeight: true }
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}
