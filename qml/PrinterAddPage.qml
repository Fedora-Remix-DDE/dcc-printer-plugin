// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import org.deepin.dtk 1.0 as D

import "PrinterUtils.js" as PrinterUtils

Item {
    id: page

    property int step: 0
    property string method: "discover"
    property string manualUri: ""
    property var selectedDevice: null
    property string driverType: "everywhere"
    property int ppdIndex: -1
    property string ppdFile: ""
    property string printerName: ""
    property string location: ""
    property string info: ""
    property string addError: ""

    function currentUri() {
        return selectedDevice && selectedDevice.uri ? selectedDevice.uri : manualUri.trim();
    }

    function ensureName() {
        if (printerName.length === 0)
            printerName = PrinterUtils.sanitizePrinterName(selectedDevice && selectedDevice.name ? selectedDevice.name : PrinterUtils.hostFromUri(manualUri));
    }

    function addPrinter() {
        addError = "";
        ensureName();

        var uri = currentUri();
        if (uri.length === 0) {
            addError = qsTr("Enter a printer address or URI.");
            return;
        }
        if (printerName.length === 0) {
            addError = qsTr("Enter a printer name.");
            return;
        }

        var ppd = "everywhere";
        var file = "";
        if (driverType === "system") {
            if (dccData.ppds.count === 0) {
                addError = qsTr("No system drivers are available.");
                return;
            }
            var index = ppdIndex >= 0 ? ppdIndex : 0;
            ppd = dccData.ppds.get(index).name;
        } else if (driverType === "file") {
            if (ppdFile.length === 0) {
                addError = qsTr("Choose a PPD file.");
                return;
            }
            file = ppdFile;
        }

        dccData.addPrinter({
            "name": printerName.trim(),
            "uri": uri,
            "ppd": ppd,
            "ppdFile": file,
            "info": info,
            "location": location
        });
    }

    onSelectedDeviceChanged: {
        if (!selectedDevice)
            return;
        printerName = PrinterUtils.sanitizePrinterName(selectedDevice.name ? selectedDevice.name : selectedDevice.uri);
        location = selectedDevice.location || "";
        info = selectedDevice.makeModel || "";
    }

    onDriverTypeChanged: {
        if (driverType === "system" && dccData.ppds.count === 0)
            dccData.loadPpds();
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 10
            spacing: 10

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t5
                    text: qsTr("Add Printer")
                }

                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t7
                    opacity: 0.7
                    text: page.step === 0 ? qsTr("Choose how to find the printer") : page.step === 1 ? qsTr("Select the printer") : page.step === 2 ? qsTr("Choose a driver and confirm the details") : qsTr("Printer added")
                }
            }

            BusyIndicator {
                running: dccData.busy
                visible: running
                implicitWidth: 28
                implicitHeight: 28
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: page.step

            // Step 0: method
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 4

                D.ItemDelegate {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10
                    text: qsTr("Discover printers")
                    icon.name: "search"
                    onClicked: {
                        page.method = "discover";
                        page.selectedDevice = null;
                        page.addError = "";
                        page.step = 1;
                        dccData.refreshDevices();
                    }
                }

                D.ItemDelegate {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10
                    text: qsTr("Enter an address or URI")
                    icon.name: "network-workgroup"
                    onClicked: {
                        page.method = "uri";
                        page.selectedDevice = null;
                        page.addError = "";
                        page.step = 1;
                    }
                }

                D.Label {
                    Layout.fillWidth: true
                    Layout.margins: 10
                    font: D.DTK.fontManager.t8
                    opacity: 0.6
                    text: qsTr("Use the printer IP address, an ipp:// URI, or a usb:// URI. Automatic discovery needs cups-pk-helper.")
                    wrapMode: Text.WordWrap
                }
            }

            // Step 1: device / URI
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 6

                ColumnLayout {
                    visible: page.method === "discover"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        D.Label {
                            Layout.fillWidth: true
                            font: D.DTK.fontManager.t7
                            opacity: 0.7
                            text: qsTr("Printers found on this system and network")
                            elide: Text.ElideRight
                        }
                        D.Button {
                            text: qsTr("Refresh")
                            enabled: !dccData.busy
                            onClicked: dccData.refreshDevices()
                        }
                    }

                    D.Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        visible: page.addError.length > 0
                        color: "#d64d4d"
                        font: D.DTK.fontManager.t7
                        text: page.addError
                        wrapMode: Text.WordWrap
                    }

                    D.Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        visible: dccData.devices.count === 0 && !dccData.busy && page.addError.length === 0
                        font: D.DTK.fontManager.t7
                        opacity: 0.7
                        text: qsTr("No printers were discovered. You can enter an address manually.")
                        wrapMode: Text.WordWrap
                    }

                    ListView {
                        id: deviceList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        clip: true
                        model: dccData.devices

                        delegate: D.ItemDelegate {
                            width: deviceList.width
                            implicitHeight: 62
                            onClicked: {
                                page.selectedDevice = dccData.devices.get(index);
                                page.step = 2;
                            }

                            contentItem: ColumnLayout {
                                spacing: 2
                                D.Label {
                                    Layout.fillWidth: true
                                    font: D.DTK.fontManager.t7
                                    text: model.name.length > 0 ? model.name : model.uri
                                    elide: Text.ElideRight
                                }
                                D.Label {
                                    Layout.fillWidth: true
                                    font: D.DTK.fontManager.t8
                                    opacity: 0.65
                                    text: (model.makeModel.length > 0 ? model.makeModel + " · " : "") + model.uri
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }
                }

                ColumnLayout {
                    visible: page.method === "uri"
                    Layout.fillWidth: true
                    spacing: 10

                    D.Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        font: D.DTK.fontManager.t7
                        opacity: 0.7
                        text: qsTr("Enter the printer address or URI")
                        wrapMode: Text.WordWrap
                    }

                    D.LineEdit {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        text: page.manualUri
                        placeholderText: qsTr("ipp://192.168.1.10/ipp/print")
                        onTextEdited: page.manualUri = text
                    }

                    D.Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        font: D.DTK.fontManager.t8
                        opacity: 0.6
                        text: qsTr("Examples: ipp://printer.local/ipp/print, socket://192.168.1.20:9100, usb://HP/LaserJet")
                        wrapMode: Text.WordWrap
                    }

                    D.Button {
                        Layout.leftMargin: 10
                        text: qsTr("Continue")
                        enabled: page.manualUri.trim().length > 0
                        onClicked: page.step = 2
                    }
                }

                Item {
                    Layout.fillHeight: true
                }
            }

            // Step 2: driver and details
            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: driverLayout.implicitHeight
                clip: true

                ColumnLayout {
                    id: driverLayout
                    width: parent.width
                    spacing: 8

                    D.Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        font: D.DTK.fontManager.t7
                        opacity: 0.7
                        text: qsTr("Driver")
                    }

                    D.ComboBox {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        model: [qsTr("IPP Everywhere (recommended)"), qsTr("Installed system driver"), qsTr("Local PPD file")]
                        currentIndex: page.driverType === "everywhere" ? 0 : page.driverType === "system" ? 1 : 2
                        onActivated: function (index) {
                            page.driverType = index === 0 ? "everywhere" : index === 1 ? "system" : "file";
                            page.addError = "";
                        }
                    }

                    D.ComboBox {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        visible: page.driverType === "system"
                        model: dccData.ppds
                        textRole: "label"
                        currentIndex: page.ppdIndex >= 0 ? page.ppdIndex : 0
                        onActivated: function (index) {
                            page.ppdIndex = index;
                        }
                    }

                    D.Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        visible: page.driverType === "system" && dccData.ppds.count === 0 && !dccData.busy
                        font: D.DTK.fontManager.t8
                        opacity: 0.6
                        text: qsTr("No system drivers found. Install a CUPS PPD package or choose IPP Everywhere/local PPD.")
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        visible: page.driverType === "file"
                        spacing: 10

                        D.Label {
                            Layout.fillWidth: true
                            font: D.DTK.fontManager.t7
                            opacity: 0.7
                            text: page.ppdFile.length > 0 ? page.ppdFile : qsTr("No PPD file selected")
                            elide: Text.ElideRight
                        }

                        D.Button {
                            text: qsTr("Choose PPD…")
                            onClicked: ppdDialog.open()
                        }
                    }

                    D.Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        Layout.topMargin: 4
                        font: D.DTK.fontManager.t7
                        opacity: 0.7
                        text: qsTr("Printer details")
                    }

                    D.LineEdit {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        text: page.printerName
                        placeholderText: qsTr("Printer name")
                        onTextEdited: page.printerName = text
                    }

                    D.LineEdit {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        text: page.location
                        placeholderText: qsTr("Location (optional)")
                        onTextEdited: page.location = text
                    }

                    D.LineEdit {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        text: page.info
                        placeholderText: qsTr("Description (optional)")
                        onTextEdited: page.info = text
                    }

                    D.Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 10
                        Layout.rightMargin: 10
                        visible: page.addError.length > 0
                        color: "#d64d4d"
                        font: D.DTK.fontManager.t7
                        text: page.addError
                        wrapMode: Text.WordWrap
                    }

                    D.Button {
                        Layout.leftMargin: 10
                        Layout.topMargin: 4
                        text: qsTr("Add Printer")
                        enabled: !dccData.busy
                        onClicked: page.addPrinter()
                    }

                    Item {
                        Layout.preferredHeight: 20
                    }
                }
            }

            // Step 3: done
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 10

                D.Label {
                    Layout.fillWidth: true
                    Layout.margins: 10
                    font: D.DTK.fontManager.t5
                    text: qsTr("Printer added")
                }

                D.Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10
                    font: D.DTK.fontManager.t7
                    text: qsTr("\"%1\" has been added to CUPS.").arg(page.printerName)
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10
                    Layout.topMargin: 10
                    spacing: 10

                    D.Button {
                        Layout.fillWidth: true
                        text: qsTr("Print Test Page")
                        enabled: !dccData.busy
                        onClicked: dccData.printTestPage(page.printerName)
                    }

                    D.Button {
                        Layout.fillWidth: true
                        text: qsTr("Finish")
                        onClicked: DccApp.showPage("printer")
                    }
                }

                D.Label {
                    Layout.fillWidth: true
                    Layout.margins: 10
                    visible: dccData.error.length > 0
                    color: "#d64d4d"
                    font: D.DTK.fontManager.t7
                    text: PrinterUtils.errorText(dccData.error)
                    wrapMode: Text.WordWrap
                }

                Item {
                    Layout.fillHeight: true
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 10
            spacing: 10

            D.Button {
                visible: page.step > 0 && page.step < 3
                text: qsTr("Back")
                onClicked: page.step--
            }

            Item {
                Layout.fillWidth: true
            }
        }
    }

    FileDialog {
        id: ppdDialog
        title: qsTr("Select a PPD file")
        nameFilters: [qsTr("PPD files (*.ppd)"), qsTr("All files (*)")]
        onAccepted: {
            var selected = selectedFile || file || fileUrl;
            if (selected)
                page.ppdFile = decodeURIComponent(selected.toString()).replace("file://", "");
        }
    }

    Connections {
        target: dccData
        function onOperationFinished(operation, ok, error) {
            if (operation === "addPrinter") {
                if (ok) {
                    page.step = 3;
                    page.addError = "";
                } else {
                    page.addError = PrinterUtils.errorText(error);
                }
            }
        }
        function onDevicesRefreshed(devices, error) {
            if (error.length > 0)
                page.addError = PrinterUtils.errorText(error);
            else
                page.addError = "";
        }
    }
}
