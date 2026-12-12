import QtQuick
import QtQuick.Controls
import CarbonEngineClient

CheckBox {
    id: root

    readonly property color uncheckedBg: Theme.isDarkMode ? "#26282b" : "#ffffff"

    font.pixelSize: 12
    spacing: root.text === "" ? 0 : 8
    padding: 0

    indicator: Rectangle {
        implicitWidth: 16
        implicitHeight: 16
        x: root.leftPadding
        y: parent.height / 2 - height / 2
        radius: 3
        color: root.checked ? Theme.brandAccent : root.uncheckedBg
        border.color: root.checked ? Theme.brandAccent : Theme.borderDialog
        border.width: 1

        Text {
            anchors.centerIn: parent
            visible: root.checked
            text: "✓"
            color: "#ffffff"
            font.pixelSize: 11
            font.bold: true
        }
    }

    contentItem: Text {
        text: root.text
        font: root.font
        color: Theme.textMain
        verticalAlignment: Text.AlignVCenter
        leftPadding: root.indicator.width + root.spacing
        wrapMode: Text.WordWrap
    }
}
