import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CarbonEngineClient

Popup {
    id: root
    modal: true
    focus: true
    anchors.centerIn: parent
    width: Math.min(620, parent.width - 40)
    height: Math.min(640, parent.height - 32)
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    property var client: (typeof appWindow !== "undefined" && appWindow.feedbackClient)
        ? appWindow.feedbackClient
        : (typeof backendFeedbackClient !== "undefined" ? backendFeedbackClient : null)

    readonly property color fieldBg: Theme.isDarkMode ? "#26282b" : "#ffffff"
    readonly property color fieldPlaceholder: Theme.isDarkMode ? "#9ca3af" : "#6e7781"
    readonly property bool emailValid: emailInput.text.trim() === "" || /^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(emailInput.text.trim())

    function refreshDiagnosticsPreview() {
        if (previewBox.visible && root.client) {
            root.client.fetchDiagnosticPreview(logsCheck.checked, sysInfoCheck.checked, modelInfoCheck.checked)
        }
    }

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
        anchors.margins: 20
        spacing: 12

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
                text: "Submit Issue Report"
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

        // Scrollable Form Area
        ScrollView {
            id: formScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            clip: true

            ColumnLayout {
                width: formScroll.availableWidth - (formScroll.ScrollBar.vertical.visible ? 12 : 0)
                spacing: 11

                // Issue Title + Severity
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 5

                        Label {
                            text: "Subject *"
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                            color: Theme.textMain
                        }

                        TextField {
                            id: titleInput
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            font.pixelSize: 12
                            color: Theme.textBright
                            placeholderText: "Brief summary of the issue"
                            placeholderTextColor: root.fieldPlaceholder
                            selectionColor: Theme.brandAccent
                            selectedTextColor: "#ffffff"
                            leftPadding: 10
                            rightPadding: 10
                            background: Rectangle {
                                color: root.fieldBg
                                border.color: titleInput.activeFocus ? Theme.brandAccent : Theme.borderSubtle
                                border.width: 1
                                radius: 4
                            }
                        }
                    }

                    ColumnLayout {
                        Layout.preferredWidth: 132
                        spacing: 5

                        Label {
                            text: "Severity"
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                            color: Theme.textMain
                        }

                        StyledComboBox {
                            id: severityCombo
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            model: ["Low", "Normal", "High", "Critical"]
                            currentIndex: 1
                        }
                    }
                }

                // Contact Email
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
                        id: emailInput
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
                                : (emailInput.activeFocus ? Theme.brandAccent : Theme.borderSubtle)
                            border.width: 1
                            radius: 4
                        }
                    }
                }

                // Description
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 5

                    Label {
                        text: "Description *"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        color: Theme.textMain
                    }

                    TextArea {
                        id: descInput
                        Layout.fillWidth: true
                        Layout.preferredHeight: 76
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                        color: Theme.textBright
                        placeholderText: "Describe what occurred and any error displayed"
                        placeholderTextColor: root.fieldPlaceholder
                        selectionColor: Theme.brandAccent
                        selectedTextColor: "#ffffff"
                        padding: 10
                        background: Rectangle {
                            color: root.fieldBg
                            border.color: descInput.activeFocus ? Theme.brandAccent : Theme.borderSubtle
                            border.width: 1
                            radius: 4
                        }
                    }
                }

                // Steps to Reproduce
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 5

                    Label {
                        text: "Steps to Reproduce (Optional)"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        color: Theme.textMain
                    }

                    TextArea {
                        id: stepsInput
                        Layout.fillWidth: true
                        Layout.preferredHeight: 58
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                        color: Theme.textBright
                        placeholderText: "1. Open workspace\n2. Run extraction"
                        placeholderTextColor: root.fieldPlaceholder
                        selectionColor: Theme.brandAccent
                        selectedTextColor: "#ffffff"
                        padding: 10
                        background: Rectangle {
                            color: root.fieldBg
                            border.color: stepsInput.activeFocus ? Theme.brandAccent : Theme.borderSubtle
                            border.width: 1
                            radius: 4
                        }
                    }
                }

                // Diagnostic Attachments
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: attachmentsCol.implicitHeight + 20
                    color: Theme.bgSubtle
                    border.color: Theme.borderSubtle
                    border.width: 1
                    radius: 4

                    ColumnLayout {
                        id: attachmentsCol
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 6

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Label {
                                text: "Diagnostics"
                                font.weight: Font.DemiBold
                                font.pixelSize: 12
                                color: Theme.textBright
                            }

                            Item { Layout.fillWidth: true }

                            Button {
                                id: previewBtn
                                text: previewBox.visible ? "Hide Details" : "Preview"
                                flat: true
                                Layout.preferredHeight: 24
                                leftPadding: 10
                                rightPadding: 10
                                background: Rectangle {
                                    color: previewBtn.hovered ? Theme.bgHover : "transparent"
                                    border.color: Theme.borderSubtle
                                    border.width: 1
                                    radius: 4
                                }
                                contentItem: Text {
                                    text: previewBtn.text
                                    color: Theme.textMain
                                    font.pixelSize: 11
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                onClicked: {
                                    previewBox.visible = !previewBox.visible
                                    root.refreshDiagnosticsPreview()
                                }
                            }

                            Button {
                                id: copyBtn
                                text: "Copy"
                                flat: true
                                Layout.preferredHeight: 24
                                leftPadding: 10
                                rightPadding: 10
                                background: Rectangle {
                                    color: copyBtn.hovered ? Theme.bgHover : "transparent"
                                    border.color: Theme.borderSubtle
                                    border.width: 1
                                    radius: 4
                                }
                                contentItem: Text {
                                    text: copyBtn.text
                                    color: Theme.textMain
                                    font.pixelSize: 11
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                onClicked: {
                                    if (root.client) {
                                        root.client.copyDiagnosticsToClipboard(logsCheck.checked, sysInfoCheck.checked, modelInfoCheck.checked)
                                    }
                                }
                            }
                        }

                        StyledCheckBox {
                            id: sysInfoCheck
                            Layout.fillWidth: true
                            text: "System and hardware specifications"
                            checked: true
                            onToggled: root.refreshDiagnosticsPreview()
                        }

                        StyledCheckBox {
                            id: modelInfoCheck
                            Layout.fillWidth: true
                            text: "AI model and runtime status"
                            checked: true
                            onToggled: root.refreshDiagnosticsPreview()
                        }

                        StyledCheckBox {
                            id: logsCheck
                            Layout.fillWidth: true
                            text: "Recent application logs"
                            checked: true
                            onToggled: root.refreshDiagnosticsPreview()
                        }
                    }
                }

                Rectangle {
                    id: previewBox
                    visible: false
                    Layout.fillWidth: true
                    Layout.preferredHeight: 180
                    color: root.fieldBg
                    border.color: Theme.borderSubtle
                    border.width: 1
                    radius: 4
                    clip: true

                    ScrollView {
                        id: previewScrollView
                        anchors.fill: parent
                        anchors.margins: 1
                        contentWidth: availableWidth
                        clip: true
                        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                        ScrollBar.vertical.policy: ScrollBar.AsNeeded

                        TextArea {
                            id: previewArea
                            width: previewScrollView.availableWidth - (previewScrollView.ScrollBar.vertical.visible ? 10 : 0)
                            readOnly: true
                            selectByMouse: true
                            text: (root.client && previewBox.visible) ? root.client.diagnosticPreview : ""
                            placeholderText: "Collecting diagnostic data..."
                            placeholderTextColor: root.fieldPlaceholder
                            font.family: "Consolas, Courier New, monospace"
                            font.pixelSize: 11
                            color: Theme.textMain
                            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                            padding: 8
                            background: null
                        }
                    }
                }

                // Status Feedback Banner
                Rectangle {
                    visible: root.client && (root.client.hasFeedbackError || root.client.feedbackStatusMessage !== "")
                    Layout.fillWidth: true
                    Layout.preferredHeight: 36
                    radius: 4
                    color: (root.client && root.client.hasFeedbackError) ? Theme.badgeDangerBg : Theme.badgeSuccessBg
                    border.color: (root.client && root.client.hasFeedbackError) ? Theme.badgeDangerBorder : Theme.successColor
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 8

                        Label {
                            Layout.fillWidth: true
                            text: (root.client && root.client.hasFeedbackError) ? root.client.feedbackErrorMessage : (root.client ? root.client.feedbackStatusMessage : "")
                            color: (root.client && root.client.hasFeedbackError) ? Theme.badgeDangerText : Theme.successColor
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderCol }

        // Bottom Actions
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            BusyIndicator {
                running: root.client ? root.client.isSubmittingIssue : false
                visible: running
                Layout.preferredWidth: 20
                Layout.preferredHeight: 20
            }

            Label {
                visible: root.client ? root.client.isSubmittingIssue : false
                text: "Submitting..."
                font.pixelSize: 12
                color: Theme.textMain
            }

            Item { Layout.fillWidth: true }

            Button {
                id: cancelBtn
                text: "Cancel"
                flat: true
                Layout.preferredHeight: 32
                Layout.preferredWidth: 84
                background: Rectangle {
                    color: cancelBtn.hovered ? Theme.bgHover : "transparent"
                    border.color: Theme.borderSubtle
                    border.width: 1
                    radius: 4
                }
                contentItem: Text {
                    text: cancelBtn.text
                    color: Theme.textMain
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: root.close()
            }

            Button {
                id: submitBtn
                text: "Submit Report"
                highlighted: true
                enabled: titleInput.text.trim() !== ""
                    && descInput.text.trim() !== ""
                    && root.emailValid
                    && !(root.client && root.client.isSubmittingIssue)
                Layout.preferredHeight: 32
                Layout.preferredWidth: 120
                background: Rectangle {
                    color: submitBtn.enabled
                        ? (submitBtn.down ? Theme.brandAccentPressed : (submitBtn.hovered ? Theme.brandAccentHover : Theme.brandAccent))
                        : Theme.bgSubtle
                    radius: 4
                }
                contentItem: Text {
                    text: submitBtn.text
                    color: submitBtn.enabled ? "#ffffff" : root.fieldPlaceholder
                    font.pixelSize: 12
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (root.client) {
                        root.client.submitBugReport(
                            titleInput.text,
                            descInput.text,
                            stepsInput.text,
                            severityCombo.currentText,
                            logsCheck.checked,
                            sysInfoCheck.checked,
                            modelInfoCheck.checked,
                            emailInput.text
                        )
                    }
                }
            }
        }
    }
}
