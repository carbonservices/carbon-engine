pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import CarbonEngineClient

ComboBox {
    id: root

    readonly property color fieldBg: Theme.isDarkMode ? "#26282b" : "#ffffff"

    implicitHeight: 34
    font.pixelSize: 12

    indicator: Text {
        x: root.width - width - 10
        y: (root.height - height) / 2
        text: "▾"
        color: Theme.textMain
        font.pixelSize: 12
    }

    contentItem: Text {
        leftPadding: 10
        rightPadding: root.indicator.width + 12
        text: root.displayText
        font: root.font
        color: Theme.textBright
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        color: root.fieldBg
        border.color: root.activeFocus || root.popup.visible ? Theme.brandAccent : Theme.borderSubtle
        border.width: 1
        radius: 4
    }

    delegate: ItemDelegate {
        id: delegateItem
        required property int index
        required property var modelData

        width: root.width
        highlighted: root.highlightedIndex === index
        contentItem: Text {
            text: String(delegateItem.modelData)
            color: delegateItem.highlighted ? "#ffffff" : Theme.textBright
            font.pixelSize: 12
            verticalAlignment: Text.AlignVCenter
            leftPadding: 6
        }
        background: Rectangle {
            color: delegateItem.highlighted ? Theme.brandAccent : "transparent"
        }
    }

    popup: Popup {
        y: root.height + 2
        width: root.width
        implicitHeight: contentItem.implicitHeight + 4
        padding: 2
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: root.popup.visible ? root.delegateModel : null
            currentIndex: root.highlightedIndex
        }
        background: Rectangle {
            color: Theme.bgCard
            border.color: Theme.borderDialog
            border.width: 1
            radius: 4
        }
    }
}
