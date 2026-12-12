import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CarbonEngineClient

Rectangle {
    id: root

    property var client: (typeof appWindow !== "undefined" && appWindow.feedbackClient) ? appWindow.feedbackClient : (typeof backendFeedbackClient !== "undefined" ? backendFeedbackClient : null)

    signal openFeedbackRequested()

    readonly property bool isUpdateMode: client ? client.shouldPromptUpdate : false
    readonly property bool isFeedbackMode: client ? (client.shouldPromptFeedback && !isUpdateMode) : false
    readonly property bool isVisible: isUpdateMode || isFeedbackMode

    visible: opacity > 0.01
    opacity: isVisible ? 1.0 : 0.0
    Layout.fillWidth: true
    implicitHeight: isVisible ? contentColumn.implicitHeight + 20 : 0

    Behavior on opacity { NumberAnimation { duration: 250; easing.type: Easing.InOutQuad } }
    Behavior on implicitHeight { NumberAnimation { duration: 250; easing.type: Easing.InOutQuad } }

    radius: 6
    clip: true

    color: Theme.bgCard
    border.color: isUpdateMode ? Theme.brandAccent : Theme.borderDialog
    border.width: 1

    ColumnLayout {
        id: contentColumn
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Rectangle {
                width: 4
                Layout.preferredHeight: 32
                radius: 2
                color: Theme.brandAccent
            }

            // Message Texts
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    text: root.isUpdateMode
                        ? ("Update Available: Carbon ESG v" + (root.client ? root.client.latestVersion : ""))
                        : "Share Feedback"
                    font.bold: true
                    font.pixelSize: 13
                    color: Theme.textBright
                }

                Label {
                    text: root.isUpdateMode
                        ? "A new release is available with stability and performance updates."
                        : "Send comments or report an issue."
                    font.pixelSize: 11
                    color: Theme.textMain
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }

            // Action Buttons
            RowLayout {
                spacing: 8
                Layout.alignment: Qt.AlignVCenter

                // Update Actions
                Button {
                    visible: root.isUpdateMode
                    text: "Install Update"
                    highlighted: true
                    Layout.preferredHeight: 28
                    Layout.preferredWidth: 104
                    background: Rectangle {
                        color: parent.down ? Theme.brandAccentPressed : (parent.hovered ? Theme.brandAccentHover : Theme.brandAccent)
                        radius: 4
                    }
                    contentItem: Text {
                        text: parent.text
                        color: "#ffffff"
                        font.pixelSize: 11
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        if (root.client) root.client.downloadAndInstallUpdate()
                    }
                }

                Button {
                    visible: root.isUpdateMode
                    text: "Release Notes"
                    flat: true
                    Layout.preferredHeight: 28
                    background: Rectangle {
                        color: parent.hovered ? Theme.bgHover : "transparent"
                        border.color: Theme.borderSubtle
                        border.width: 1
                        radius: 4
                    }
                    contentItem: Text {
                        text: parent.text
                        color: Theme.textMain
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        if (root.client) root.client.openReleaseInBrowser()
                    }
                }

                Button {
                    visible: root.isUpdateMode
                    text: "Dismiss"
                    flat: true
                    Layout.preferredHeight: 28
                    contentItem: Text {
                        text: parent.text
                        color: Theme.textMuted
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        if (root.client) root.client.dismissCurrentUpdate()
                    }
                }

                // Feedback Actions
                Button {
                    visible: root.isFeedbackMode
                    text: "Submit Feedback"
                    highlighted: true
                    Layout.preferredHeight: 28
                    Layout.preferredWidth: 118
                    background: Rectangle {
                        color: parent.down ? Theme.brandAccentPressed : (parent.hovered ? Theme.brandAccentHover : Theme.brandAccent)
                        radius: 4
                    }
                    contentItem: Text {
                        text: parent.text
                        color: "#ffffff"
                        font.pixelSize: 11
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: root.openFeedbackRequested()
                }

                Button {
                    visible: root.isFeedbackMode
                    text: "Later"
                    flat: true
                    Layout.preferredHeight: 28
                    Layout.preferredWidth: 64
                    background: Rectangle {
                        color: parent.hovered ? Theme.bgHover : "transparent"
                        border.color: Theme.borderSubtle
                        border.width: 1
                        radius: 4
                    }
                    contentItem: Text {
                        text: parent.text
                        color: Theme.textMain
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        if (root.client) root.client.snoozeFeedback(7)
                    }
                }

                Button {
                    visible: root.isFeedbackMode
                    text: "Dismiss"
                    flat: true
                    Layout.preferredHeight: 28
                    Layout.preferredWidth: 64
                    contentItem: Text {
                        text: parent.text
                        color: Theme.textMuted
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        if (root.client) root.client.dismissFeedbackForever()
                    }
                }
            }
        }
    }
}

