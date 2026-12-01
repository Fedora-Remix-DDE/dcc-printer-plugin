// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.deepin.dtk 1.0 as D
import org.deepin.dcc 1.0

import "PrinterUtils.js" as PrinterUtils

Flickable {
    id: page
    contentWidth: width
    contentHeight: layout.implicitHeight
    clip: true

    function openSubPage(name) {
        DccApp.showPage(dccObj.parentName + "/" + dccObj.name + "/" + name)
    }

    ColumnLayout {
        id: layout
        width: page.width
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 10
            spacing: 14

            D.DciIcon {
                name: dccObj.printerIcon
                sourceSize: Qt.size(56, 56)
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t5
                    text: dccObj.displayName
                    elide: Text.ElideRight
                }

                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t7
                    opacity: 0.7
                    text: dccObj.printerModel.length > 0 ? dccObj.printerModel : qsTr("Unknown model")
                    elide: Text.ElideRight
                }

                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t7
                    text: {
                        var text = PrinterUtils.printerStatusText(dccObj.printerState,
                                                                  dccObj.printerReasons,
                                                                  dccObj.printerAccepting)
                        var detail = PrinterUtils.printerStatusDetail(dccObj.printerState,
                                                                      dccObj.printerReasons)
                        return detail.length > 0 ? text + " · " + detail : text
                    }
                    elide: Text.ElideRight
                }
            }

            BusyIndicator {
                running: dccData.busy
                visible: running
                implicitWidth: 28
                implicitHeight: 28
            }
        }

        D.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            visible: dccData.error.length > 0
            color: "#d64d4d"
            font: D.DTK.fontManager.t7
            text: PrinterUtils.errorText(dccData.error)
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            spacing: 0

            PrinterValueRow {
                Layout.fillWidth: true
                label: qsTr("Status")
                value: {
                    var text = PrinterUtils.printerStatusText(dccObj.printerState,
                                                              dccObj.printerReasons,
                                                              dccObj.printerAccepting)
                    var detail = PrinterUtils.printerStatusDetail(dccObj.printerState,
                                                                  dccObj.printerReasons)
                    return detail.length > 0 ? text + " · " + detail : text
                }
            }
            PrinterValueRow {
                Layout.fillWidth: true
                label: qsTr("Location")
                value: dccObj.printerLocation
            }
            PrinterValueRow {
                Layout.fillWidth: true
                label: qsTr("Model")
                value: dccObj.printerModel
            }
            PrinterValueRow {
                Layout.fillWidth: true
                label: qsTr("Address")
                value: dccObj.printerUri
                wrapValue: true
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            height: 1
            color: Qt.rgba(0.5, 0.5, 0.5, 0.2)
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            spacing: 4

            RowLayout {
                Layout.fillWidth: true
                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t7
                    text: qsTr("Default printer")
                }
                D.Switch {
                    Accessible.id: "PrinterDetail_DefaultSwitch"
                    id: defaultSwitch
                    checked: dccObj.printerDefault
                    enabled: !dccData.busy && !dccObj.printerDefault
                    onToggled: {
                        if (checked && !dccObj.printerDefault)
                            dccData.setDefaultPrinter(dccObj.printerName)
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t7
                    text: qsTr("Shared printer")
                }
                D.Switch {
                    Accessible.id: "PrinterDetail_SharedSwitch"
                    id: sharedSwitch
                    checked: dccObj.printerShared
                    enabled: !dccData.busy
                    onToggled: {
                        if (checked !== dccObj.printerShared)
                            dccData.setPrinterShared(dccObj.printerName, checked)
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t7
                    text: qsTr("Enabled")
                }
                D.Switch {
                    Accessible.id: "PrinterDetail_EnabledSwitch"
                    id: enabledSwitch
                    checked: dccObj.printerEnabled
                    enabled: !dccData.busy
                    onToggled: {
                        if (checked !== dccObj.printerEnabled)
                            dccData.setPrinterEnabled(dccObj.printerName, checked)
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t7
                    text: qsTr("Accept new jobs")
                }
                D.Switch {
                    Accessible.id: "PrinterDetail_AcceptSwitch"
                    id: acceptSwitch
                    checked: dccObj.printerAccepting
                    enabled: !dccData.busy
                    onToggled: {
                        if (checked !== dccObj.printerAccepting)
                            dccData.setPrinterAcceptJobs(dccObj.printerName, checked)
                    }
                }
            }
        }

        D.Button {
            Accessible.id: "PrinterDetail_TestPage"
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            Layout.topMargin: 6
            text: qsTr("Print Test Page")
            enabled: !dccData.busy
            onClicked: dccData.printTestPage(dccObj.printerName)
        }

        D.ItemDelegate {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            text: qsTr("Properties")
            icon.name: "document-properties"
            onClicked: page.openSubPage("properties")
        }

        D.ItemDelegate {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            text: qsTr("Print Jobs")
            icon.name: "document-print"
            onClicked: page.openSubPage("jobs")
        }

        D.ItemDelegate {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            text: qsTr("Supplies")
            icon.name: "printer"
            onClicked: page.openSubPage("supplies")
        }

        D.ItemDelegate {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            text: qsTr("Troubleshooting")
            icon.name: "dialog-information"
            onClicked: page.openSubPage("troubleshoot")
        }

        D.ItemDelegate {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            text: qsTr("Rename Printer")
            icon.name: "edit-rename"
            onClicked: renameDialog.open()
        }

        D.ItemDelegate {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            text: qsTr("Delete Printer")
            icon.name: "edit-delete"
            onClicked: deleteDialog.open()
        }

        D.Label {
            Layout.fillWidth: true
            Layout.margins: 10
            visible: lastResult.length > 0
            font: D.DTK.fontManager.t7
            text: lastResult
            wrapMode: Text.WordWrap
        }

        Item {
            Layout.preferredHeight: 10
        }
    }

    property string lastResult: ""

    Connections {
        target: dccData
        function onOperationFinished(operation, ok, error) {
            if (ok) {
                page.lastResult = qsTr("Operation completed.")
                if (operation === "renamePrinter" || operation === "removePrinter")
                    DccApp.showPage("printer")
            } else {
                page.lastResult = PrinterUtils.errorText(error)
                if (operation === "setDefaultPrinter")
                    defaultSwitch.checked = dccObj.printerDefault
                else if (operation === "setPrinterShared")
                    sharedSwitch.checked = dccObj.printerShared
                else if (operation === "setPrinterEnabled")
                    enabledSwitch.checked = dccObj.printerEnabled
                else if (operation === "setPrinterAcceptJobs")
                    acceptSwitch.checked = dccObj.printerAccepting
            }
        }
        function onTestPageSent(printer, jobId, error) {
            if (error.length > 0)
                page.lastResult = PrinterUtils.errorText(error)
            else
                page.lastResult = qsTr("Test page sent (job %1).").arg(jobId)
        }
    }

    D.DialogWindow {
        id: renameDialog
        width: 400
        modality: Qt.WindowModal
        title: qsTr("Rename Printer")

        ColumnLayout {
            width: parent.width - 20
            spacing: 10

            D.Label {
                Layout.fillWidth: true
                font: D.DTK.fontManager.t7
                text: qsTr("Enter a new name for this printer.")
                wrapMode: Text.WordWrap
            }

            D.LineEdit {
                id: renameEdit
                Layout.fillWidth: true
                text: dccObj.printerName
                placeholderText: qsTr("Printer name")
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 10
                D.Button {
                    Layout.fillWidth: true
                    text: qsTr("Cancel")
                    onClicked: renameDialog.close()
                }
                D.Button {
                    Layout.fillWidth: true
                    text: qsTr("Rename")
                    enabled: renameEdit.text.length > 0 && renameEdit.text !== dccObj.printerName
                    onClicked: {
                        dccData.renamePrinter(dccObj.printerName, renameEdit.text)
                        renameDialog.close()
                    }
                }
            }
        }
    }

    D.DialogWindow {
        id: deleteDialog
        width: 420
        modality: Qt.WindowModal
        title: qsTr("Delete Printer")

        ColumnLayout {
            width: parent.width - 20
            spacing: 10

            D.Label {
                Layout.fillWidth: true
                font: D.DTK.fontManager.t7
                text: qsTr("Delete \"%1\"? Queued jobs for this printer will also be removed.").arg(dccObj.printerName)
                wrapMode: Text.WordWrap
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 10
                D.Button {
                    Layout.fillWidth: true
                    text: qsTr("Cancel")
                    onClicked: deleteDialog.close()
                }
                D.WarningButton {
                    Layout.fillWidth: true
                    text: qsTr("Delete")
                    onClicked: {
                        dccData.removePrinter(dccObj.printerName)
                        deleteDialog.close()
                    }
                }
            }
        }
    }
}
