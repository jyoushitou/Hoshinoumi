import QtQuick
import QtQuick.Layouts

Rectangle {
    id: badge
    property string feature: ""
    property string label: ""
    property var all: clientApp.featureTransports
    property var info: {
        var dependency = all
        return clientApp.featureTransportInfo(feature)
    }
    property bool ok: info.ok === true

    visible: !!info.transport
    height: 22
    width: textItem.implicitWidth + 26
    radius: 11
    color: ok ? "#f0fdf7" : "#fff7ed"
    border.color: ok ? "#cdeee0" : "#fed7aa"

    Row {
        anchors.centerIn: parent
        spacing: 5
        Rectangle { width: 5; height: 5; radius: 3; color: badge.ok ? "#1f9d6b" : "#c2410c"; anchors.verticalCenter: parent.verticalCenter }
        Text {
            id: textItem
            text: (badge.label ? badge.label + " · " : "") + (badge.info.transport || "—") + (badge.info.latency > 0 ? " · " + badge.info.latency + "ms" : "")
            color: badge.ok ? "#168b63" : "#9a5b13"
            font.pixelSize: 7
        }
    }
}
