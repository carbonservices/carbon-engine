import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CarbonEngineClient

Popup {
    id: root
    modal: true
    focus: true
    anchors.centerIn: parent
    width: Math.min(540, parent.width - 40)
    height: Math.min(440, parent.height - 32)
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onOpened: if (client) client.clearUpdateStatus()

    property var poller: (typeof appWindow !== "undefined" && appWindow.systemPoller) ? appWindow.systemPoller : null
    property var client: (typeof appWindow !== "undefined" && appWindow.feedbackClient) ? appWindow.feedbackClient : (typeof backendFeedbackClient !== "undefined" ? backendFeedbackClient : null)

    property int currentTab: 0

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

        // 1. Header
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Rectangle {
                width: 3
                height: 28
                radius: 1.5
                color: Theme.brandAccent
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: root.currentTab === 0 ? "Hardware & Compute Settings" : "Application Updates"
                    font.bold: true
                    font.pixelSize: 15
                    color: Theme.textBright
                }
                Label {
                    text: root.currentTab === 0
                        ? "Configure hardware acceleration and runtime overrides."
                        : "Check manually for published releases."
                    font.pixelSize: 11
                    color: Theme.textMuted
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            // Close (X) button
            Rectangle {
                width: 26; height: 26; radius: 4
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

        // Tab Selector Row
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 30
                radius: 4
                color: root.currentTab === 0 ? Theme.brandAccent : Theme.bgSubtle
                border.color: root.currentTab === 0 ? Theme.brandAccent : Theme.borderSubtle
                border.width: 1

                Text {
                    anchors.centerIn: parent
                    text: "Compute & Hardware"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    color: root.currentTab === 0 ? "#ffffff" : Theme.textMain
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.currentTab = 0
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 30
                radius: 4
                color: root.currentTab === 1 ? Theme.brandAccent : Theme.bgSubtle
                border.color: root.currentTab === 1 ? Theme.brandAccent : Theme.borderSubtle
                border.width: 1

                RowLayout {
                    anchors.centerIn: parent
                    spacing: 6

                    Text {
                        text: "Updates"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        color: root.currentTab === 1 ? "#ffffff" : Theme.textMain
                    }

                    Rectangle {
                        visible: root.client && root.client.updateAvailable
                        width: 7; height: 7; radius: 3.5
                        color: root.currentTab === 1 ? "#ffffff" : Theme.brandAccent
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.currentTab = 1
                }
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderCol }

        // TAB 0: Compute & Hardware Settings
        ColumnLayout {
            visible: root.currentTab === 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // Active Mode Indicator Banner
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 44
                radius: 4
                color: (!poller || poller.systemSpecsPrecedence) ? Theme.bgSubtle : Theme.badgeWarningBg
                border.color: (!poller || poller.systemSpecsPrecedence) ? Theme.borderSubtle : Theme.warningColor
                border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8

                    Rectangle {
                        width: 8
                        height: 8
                        radius: 4
                        color: (!poller || poller.systemSpecsPrecedence) ? Theme.brandAccent : Theme.warningColor
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1

                        Label {
                            text: {
                                if (!poller) return "System Mode"
                                if (poller.systemSpecsPrecedence) return "System Auto Specs (Active)"
                                if (poller.forceCpu) return "Testing Override: Forced CPU Mode Active"
                                if (poller.forceGpu) return "Testing Override: Forced GPU Mode Active"
                                return "System Specs Active"
                            }
                            font.bold: true
                            font.pixelSize: 11
                            color: Theme.textBright
                        }

                        Label {
                            text: poller ? ("Mode: " + poller.activeInferenceMode + " | Device: " + (poller.gpuPresent ? poller.gpuName : "CPU")) : "System Hardware"
                            font.pixelSize: 11
                            color: Theme.textMuted
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                }
            }

            // Checkbox 1: Force CPU
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 64
                radius: 4
                color: cpuCheck.checked ? Theme.bgSubtle : "transparent"
                border.color: cpuCheck.checked ? Theme.brandAccent : Theme.borderSubtle
                border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 10

                    StyledCheckBox {
                        id: cpuCheck
                        checked: poller ? poller.forceCpu : false
                        onToggled: if (poller) poller.setForceCpuMode(checked)
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            text: "Force CPU Mode (Disable GPU Offloading)"
                            font.bold: true
                            font.pixelSize: 12
                            color: Theme.textBright
                        }
                        Label {
                            text: "Forces LLM and embeddings to execute 100% on CPU."
                            font.pixelSize: 11
                            color: Theme.textMuted
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }

            // Checkbox 2: Force GPU
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 64
                radius: 4
                color: gpuCheck.checked ? Theme.bgSubtle : "transparent"
                border.color: gpuCheck.checked ? Theme.brandAccent : Theme.borderSubtle
                border.width: 1
                opacity: (poller && poller.gpuPresent && poller.workloadTag !== "Non-GPU") ? 1.0 : 0.5

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 10

                    StyledCheckBox {
                        id: gpuCheck
                        enabled: (poller && poller.gpuPresent && poller.workloadTag !== "Non-GPU") ? true : false
                        checked: (poller && poller.workloadTag !== "Non-GPU") ? poller.forceGpu : false
                        onToggled: if (poller) poller.setForceGpuMode(checked)
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            text: "Force Dedicated GPU Mode (100% Offload)"
                            font.bold: true
                            font.pixelSize: 12
                            color: Theme.textBright
                        }
                        Label {
                            text: (poller && poller.gpuPresent) ? ("Offloads all layers to: " + poller.gpuName) : "No dedicated GPU detected."
                            font.pixelSize: 11
                            color: Theme.textMuted
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true }
        }

        // TAB 1: Updates & Support Settings
        ScrollView {
            id: updatesScrollView
            visible: root.currentTab === 1
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            clip: true

            ColumnLayout {
                width: updatesScrollView.availableWidth - (updatesScrollView.ScrollBar.vertical.visible ? 12 : 0)
                spacing: 11

                // Release Status Box
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 68
                    radius: 4
                    color: (root.client && root.client.updateAvailable) ? (Theme.isDarkMode ? "#13233a" : "#ebf5ff") : Theme.bgSubtle
                    border.color: (root.client && root.client.updateAvailable) ? Theme.brandAccent : Theme.borderSubtle
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 3

                            Label {
                                Layout.fillWidth: true
                                text: {
                                    if (root.client && root.client.isCheckingUpdate) return "Checking for Updates..."
                                    if (root.client && root.client.updateAvailable) return "Update Available: v" + root.client.latestVersion
                                    return "Carbon ESG v" + (root.client ? root.client.currentVersion : "")
                                }
                                font.bold: true
                                font.pixelSize: 12
                                color: Theme.textBright
                                elide: Text.ElideRight
                            }

                            Label {
                                Layout.fillWidth: true
                                text: {
                                    if (!root.client) return "Installed version: v1.1.0"
                                    if (root.client.isCheckingUpdate) return "Contacting release server..."
                                    if (root.client.hasUpdateError) return root.client.updateErrorMessage
                                    if (root.client.updateStatusMessage !== "") return root.client.updateStatusMessage
                                    if (root.client.updateAvailable) return "A newer release is ready to download."
                                    return "Installed version: v" + root.client.currentVersion
                                }
                                font.pixelSize: 11
                                color: (root.client && root.client.hasUpdateError) ? Theme.dangerColor : Theme.textMuted
                                elide: Text.ElideRight
                            }
                        }

                        BusyIndicator {
                            running: root.client ? root.client.isCheckingUpdate : false
                            visible: running
                            Layout.preferredWidth: 20
                            Layout.preferredHeight: 20
                        }

                        Button {
                            id: checkUpdateBtn
                            text: (root.client && root.client.isCheckingUpdate)
                                ? "Checking..."
                                : ((root.client && root.client.updateAvailable) ? "Download Update" : "Check Now")
                            flat: true
                            enabled: !(root.client && root.client.isCheckingUpdate)
                            Layout.preferredHeight: 30
                            leftPadding: 14
                            rightPadding: 14
                            background: Rectangle {
                                color: !checkUpdateBtn.enabled
                                    ? Theme.bgSubtle
                                    : ((root.client && root.client.updateAvailable)
                                        ? (checkUpdateBtn.down ? Theme.brandAccentPressed : (checkUpdateBtn.hovered ? Theme.brandAccentHover : Theme.brandAccent))
                                        : (checkUpdateBtn.down ? Theme.bgActive : (checkUpdateBtn.hovered ? Theme.bgHover : Theme.bgCard)))
                                border.color: (root.client && root.client.updateAvailable) ? Theme.brandAccent : Theme.borderSubtle
                                border.width: 1
                                radius: 4
                            }
                            contentItem: Text {
                                text: checkUpdateBtn.text
                                color: !checkUpdateBtn.enabled
                                    ? Theme.textMuted
                                    : ((root.client && root.client.updateAvailable) ? "#ffffff" : Theme.textBright)
                                font.pixelSize: 12
                                font.weight: Font.Medium
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (root.client) {
                                    if (root.client.updateAvailable) {
                                        root.client.downloadAndInstallUpdate()
                                    } else {
                                        root.client.checkForUpdates()
                                    }
                                }
                            }
                        }
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderCol }

        // 5. Actions Footer
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Button {
                id: resetHardwareBtn
                visible: root.currentTab === 0
                text: "Reset to Auto"
                flat: true
                Layout.preferredHeight: 32
                leftPadding: 14
                rightPadding: 14
                background: Rectangle {
                    color: resetHardwareBtn.hovered ? Theme.bgHover : "transparent"
                    border.color: Theme.borderSubtle
                    border.width: 1
                    radius: 4
                }
                contentItem: Text {
                    text: resetHardwareBtn.text
                    color: Theme.textMain
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: if (poller) poller.resetToSystemSpecs()
            }

            Item { Layout.fillWidth: true }

            Button {
                id: closeSettingsBtn
                text: "Close"
                flat: true
                Layout.preferredHeight: 32
                Layout.preferredWidth: 88
                background: Rectangle {
                    color: closeSettingsBtn.down ? Theme.brandAccentPressed : (closeSettingsBtn.hovered ? Theme.brandAccentHover : Theme.brandAccent)
                    radius: 4
                }
                contentItem: Text {
                    text: closeSettingsBtn.text
                    color: "#ffffff"
                    font.pixelSize: 12
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: root.close()
            }
        }
    }
}
