import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CarbonEngineClient

Popup {
    id: root
    modal: true
    focus: true
    anchors.centerIn: parent
    width: Math.min(520, parent.width - 40)
    height: Math.min(540, parent.height - 40)
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    property var client: (typeof appWindow !== "undefined" && appWindow.feedbackClient)
        ? appWindow.feedbackClient
        : (typeof backendFeedbackClient !== "undefined" ? backendFeedbackClient : null)

    property int selectedRating: 5
    property int hoveredRating: 0

    readonly property color fieldBg: Theme.isDarkMode ? "#26282b" : "#ffffff"
    readonly property color fieldPlaceholder: Theme.isDarkMode ? "#9ca3af" : "#6e7781"
    readonly property bool emailValid: feedbackEmailInput.text.trim() === "" || /^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(feedbackEmailInput.text.trim())

    background: Rectangle {
        color: Theme.bgCard
        radius: 8
        border.color: Theme.borderDialog
        border.width: 1

        Rectangle {
            z: -1
            anchors.fill: parent
            anchors.margins: -4
            radius: 11
            color: "#000000"
            opacity: Theme.isDarkMode ? 0.45 : 0.16
        }
    }

    contentItem: ColumnLayout {
        anchors.fill: parent
        anchors.margins: 22
        spacing: 14

        // Header
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Rectangle {
                width: 3
                height: 18
                radius: 1.5
                color: Theme.brandAccent
            }

            Label {
                text: "Send Feedback"
                font.bold: true
                font.pixelSize: 15
                color: Theme.textBright
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                width: 26
                height: 26
                radius: 4
                color: closeMouse.containsMouse ? Theme.bgHover : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "✕"
                    font.pixelSize: 12
                    color: closeMouse.containsMouse ? Theme.textBright : Theme.textMain
                }

                MouseArea {
                    id: closeMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.close()
                }
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderCol }

        // Rating Row
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Label {
                text: "Rating"
                font.pixelSize: 12
                font.weight: Font.DemiBold
                color: Theme.textMain
            }

            RowLayout {
                spacing: 4

                Repeater {
                    model: 5
                    delegate: Item {
                        width: 28
                        height: 28

                        property int starIndex: index + 1
                        property bool isLit: root.hoveredRating > 0 ? (starIndex <= root.hoveredRating) : (starIndex <= root.selectedRating)

                        Text {
                            anchors.centerIn: parent
                            text: parent.isLit ? "★" : "☆"
                            font.pixelSize: 20
                            color: parent.isLit ? Theme.brandAccent : Theme.borderDialog
                        }

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onEntered: root.hoveredRating = parent.starIndex
                            onExited: root.hoveredRating = 0
                            onClicked: root.selectedRating = parent.starIndex
                        }
                    }
                }
            }

            Label {
                id: ratingLabel
                text: {
                    var r = root.hoveredRating > 0 ? root.hoveredRating : root.selectedRating
                    switch (r) {
                        case 1: return "1 / 5  Poor"
                        case 2: return "2 / 5  Fair"
                        case 3: return "3 / 5  Satisfactory"
                        case 4: return "4 / 5  Good"
                        case 5: return "5 / 5  Excellent"
                        default: return ""
                    }
                }
                font.pixelSize: 12
                color: Theme.textMain
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
            }
        }

        // Category Selection
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 5

            Label {
                text: "Category"
                font.pixelSize: 12
                font.weight: Font.DemiBold
                color: Theme.textMain
            }

            StyledComboBox {
                id: categoryCombo
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                model: [
                    "General Experience",
                    "Extraction Accuracy",
                    "Report Editing & Export",
                    "Performance",
                    "Feature Request",
                    "Other"
                ]
            }
        }

        // Email
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 5

            RowLayout {
                spacing: 6
                Label {
                    text: "Email (Optional)"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    color: Theme.textMain
                }
                Label {
                    visible: !root.emailValid
                    text: "Enter a valid email address"
                    font.pixelSize: 11
                    color: Theme.dangerColor
                }
            }

            TextField {
                id: feedbackEmailInput
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                font.pixelSize: 12
                color: Theme.textBright
                placeholderText: "name@company.com"
                placeholderTextColor: root.fieldPlaceholder
                inputMethodHints: Qt.ImhEmailCharactersOnly
                selectionColor: Theme.brandAccent
                selectedTextColor: "#ffffff"
                leftPadding: 10
                rightPadding: 10
                background: Rectangle {
                    color: root.fieldBg
                    border.color: !root.emailValid
                        ? Theme.dangerColor
                        : (feedbackEmailInput.activeFocus ? Theme.brandAccent : Theme.borderSubtle)
                    border.width: 1
                    radius: 4
                }
            }
        }

        // Comments
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 5

            Label {
                text: "Comments"
                font.pixelSize: 12
                font.weight: Font.DemiBold
                color: Theme.textMain
            }

            TextArea {
                id: commentsInput
                Layout.fillWidth: true
                Layout.fillHeight: true
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                color: Theme.textBright
                placeholderText: "Share details or suggestions"
                placeholderTextColor: root.fieldPlaceholder
                selectionColor: Theme.brandAccent
                selectedTextColor: "#ffffff"
                padding: 10
                background: Rectangle {
                    color: root.fieldBg
                    border.color: commentsInput.activeFocus ? Theme.brandAccent : Theme.borderSubtle
                    border.width: 1
                    radius: 4
                }
            }
        }

        StyledCheckBox {
            id: attachSpecsCheck
            Layout.fillWidth: true
            text: "Include anonymous hardware specifications"
            checked: true
            padding: 2
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderCol }

        // Action Buttons
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Item { Layout.fillWidth: true }

            Button {
                id: laterBtn
                text: "Cancel"
                flat: true
                Layout.preferredHeight: 32
                Layout.preferredWidth: 84
                background: Rectangle {
                    color: laterBtn.hovered ? Theme.bgHover : "transparent"
                    border.color: Theme.borderSubtle
                    border.width: 1
                    radius: 4
                }
                contentItem: Text {
                    text: laterBtn.text
                    color: Theme.textMain
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (root.client) root.client.snoozeFeedback(7)
                    root.close()
                }
            }

            Button {
                id: submitFeedbackBtn
                text: "Submit Feedback"
                highlighted: true
                enabled: root.emailValid
                Layout.preferredHeight: 32
                Layout.preferredWidth: 132
                background: Rectangle {
                    color: submitFeedbackBtn.enabled
                        ? (submitFeedbackBtn.down ? Theme.brandAccentPressed : (submitFeedbackBtn.hovered ? Theme.brandAccentHover : Theme.brandAccent))
                        : Theme.bgSubtle
                    radius: 4
                }
                contentItem: Text {
                    text: submitFeedbackBtn.text
                    color: submitFeedbackBtn.enabled ? "#ffffff" : root.fieldPlaceholder
                    font.pixelSize: 12
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (root.client) {
                        root.client.submitFeedback(
                            root.selectedRating,
                            categoryCombo.currentText,
                            commentsInput.text,
                            attachSpecsCheck.checked,
                            feedbackEmailInput.text
                        )
                    }
                    root.close()
                }
            }
        }
    }
}
