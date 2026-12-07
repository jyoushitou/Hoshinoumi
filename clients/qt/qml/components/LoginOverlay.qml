import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Effects

Rectangle {
    id: overlay
    color: "#f2f7fd"
    visible: !clientApp.loggedIn

    Rectangle {
        id: loginCard
        width: 390
        height: card.height + 34
        anchors.centerIn: parent
        radius: 14
        color: "#ffffff"
        border.color: "#dbe8ff"
        layer.enabled: clientApp.effectsEnabled && clientApp.firstFrameMs > 0
        layer.effect: MultiEffect {
            shadowEnabled: true
            shadowColor: "#182a4a55"
            shadowBlur: 0.55
            shadowVerticalOffset: 8
            autoPaddingEnabled: true
        }

        ColumnLayout {
            id: card
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 20
            spacing: 9

            RowLayout {
                spacing: 8
                Rectangle {
                    width: 28; height: 28; radius: 8
                    color: "#eef4ff"; border.color: "#dbe8ff"
                    Text { anchors.centerIn: parent; text: "H"; color: "#2563eb"; font.pixelSize: 13; font.bold: true }
                }
                ColumnLayout {
                    spacing: 1
                    Text { text: "HOSHINOUMI"; color: "#1e3a5f"; font.pixelSize: 12; font.bold: true; font.letterSpacing: 1.8 }
                    Text { text: "AGENT DESKTOP · QT"; color: "#9aabc0"; font.pixelSize: 7; font.letterSpacing: 1 }
                }
                Item { Layout.fillWidth: true }
                Text { text: clientApp.appVersion; color: "#a2b2c6"; font.pixelSize: 7; font.family: "Consolas" }
            }

            Text { text: "连接 Hoshinoumi"; color: "#1e3a5f"; font.pixelSize: 18; font.bold: true; Layout.topMargin: 8 }
            Text {
                text: "使用 QQ 和密码登录。首次使用请让 owner 添加账号并设置密码。"
                color: "#8a9bb0"; font.pixelSize: 8; wrapMode: Text.Wrap; Layout.fillWidth: true; lineHeight: 1.5
            }

            Text { text: "后端 HTTP"; color: "#8a9bb0"; font.pixelSize: 7; Layout.topMargin: 5 }
            TextField {
                id: backendField
                Accessible.name: "后端 HTTP 地址"
                Layout.fillWidth: true
                text: clientApp.backendBase
                font.pixelSize: 9
                color: "#314a65"
                selectByMouse: true
                background: Rectangle { radius: 7; color: "#f8fbff"; border.color: "#dbe8ff" }
            }
            RowLayout {
                Layout.fillWidth: true
                Text { text: "Proto 端口"; color: "#8a9bb0"; font.pixelSize: 7; Layout.topMargin: 4 }
                Item { Layout.fillWidth: true }
                TextField {
                    id: protoField
                    Layout.preferredWidth: 90
                    text: String(clientApp.protoPort)
                    font.pixelSize: 9
                    color: "#314a65"
                    horizontalAlignment: TextInput.AlignHCenter
                    validator: IntValidator { bottom: 1; top: 65535 }
                    background: Rectangle { radius: 7; color: "#f8fbff"; border.color: "#dbe8ff" }
                }
            }
            Text { text: "HTTP 用于登录与降级；Proto 优先，失败自动降级 HTTP"; color: "#a2b2c6"; font.pixelSize: 7 }

            Text { text: "QQ"; color: "#8a9bb0"; font.pixelSize: 7 }
            TextField {
                id: qqField
                Accessible.name: "QQ 号"
                Layout.fillWidth: true
                placeholderText: "82289153"
                font.pixelSize: 10
                color: "#314a65"
                selectByMouse: true
                background: Rectangle { radius: 7; color: "#f8fbff"; border.color: "#dbe8ff" }
            }

            Text { text: "密码"; color: "#8a9bb0"; font.pixelSize: 7 }
            TextField {
                id: passwordField
                Accessible.name: "密码"
                Layout.fillWidth: true
                placeholderText: "至少 8 位"
                echoMode: TextInput.Password
                font.pixelSize: 10
                color: "#314a65"
                selectByMouse: true
                onAccepted: loginButton.login()
                background: Rectangle { radius: 7; color: "#f8fbff"; border.color: "#dbe8ff" }
            }

            Text { visible: clientApp.needsSetup; text: "setup code（首次设置）"; color: "#8a9bb0"; font.pixelSize: 7 }
            TextField {
                id: setupField
                Layout.fillWidth: true
                visible: clientApp.needsSetup
                placeholderText: "owner 生成的 setup code"
                font.pixelSize: 9
                color: "#314a65"
                selectByMouse: true
                background: Rectangle { radius: 7; color: "#fffaf0"; border.color: "#f5d28a" }
            }

            Text {
                visible: clientApp.authError.length > 0
                text: clientApp.authError
                color: "#b91c1c"
                font.pixelSize: 8
                wrapMode: Text.Wrap
                Layout.fillWidth: true
                Layout.topMargin: 2
            }

            Rectangle {
                id: loginButton
                Accessible.role: Accessible.Button
                Accessible.name: clientApp.needsSetup ? "首次设置并登录" : "登录"
                Layout.fillWidth: true
                Layout.topMargin: 5
                height: 34
                radius: 8
                color: clientApp.authBusy ? "#93b7fa" : "#2563eb"
                function login() {
                    if (clientApp.authBusy) return
                    clientApp.protoPort = parseInt(protoField.text) || 27008
                    clientApp.backendBase = backendField.text.trim()
                    clientApp.login(qqField.text.trim(), passwordField.text, setupField.text.trim())
                }
                Text {
                    anchors.centerIn: parent
                    text: clientApp.authBusy ? "登录中…" : (clientApp.needsSetup ? "首次设置并登录" : "登录")
                    color: "#ffffff"
                    font.pixelSize: 10
                    font.bold: true
                }
                MouseArea {
                    anchors.fill: parent
                    enabled: !clientApp.authBusy
                    cursorShape: Qt.PointingHandCursor
                    onClicked: loginButton.login()
                }
            }

            Text {
                text: "设备 " + clientApp.deviceId.substring(0, 8) + " · " + clientApp.platform
                color: "#a2b2c6"; font.pixelSize: 7; font.family: "Consolas"
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 4
            }
        }
    }
}
