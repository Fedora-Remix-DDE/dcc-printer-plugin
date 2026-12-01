// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.deepin.dtk 1.0 as D
import org.deepin.dcc 1.0

import "PrinterUtils.js" as PrinterUtils

// The module root is the printer overview: Add Printer, the printer rows,
// print jobs and help are all siblings here, so opening "Printers" from
// Bluetooth and Devices lands directly on the list.
DccObject {
    DccObject {
        accessibleId: "PrinterAdd"
        name: "addPrinter"
        parentName: "printer"
        displayName: qsTr("Add Printer")
        description: qsTr("Set up a USB or network printer")
        icon: "list-add"
        weight: 10
        pageType: DccObject.Menu
        page: PrinterAddPage {}
    }

    DccObject {
        accessibleId: "PrinterListEmpty"
        name: "empty"
        parentName: "printer"
        weight: 15
        pageType: DccObject.Item
        page: PrinterEmptyState {}
        visible: dccData.printers.count === 0
        canSearch: false
    }

    DccRepeater {
        model: dccData.printers

        delegate: DccObject {
            id: printerItem

            property string printerName: model.name
            property string printerModel: model.modelName
            property string printerLocation: model.location
            property string printerUri: model.uri
            property string printerInfo: model.info
            property int printerState: model.state
            property string printerReasons: model.stateReasons
            property bool printerDefault: model.isDefault
            property bool printerShared: model.isShared
            property bool printerEnabled: model.isEnabled
            property bool printerAccepting: model.acceptingJobs
            property string printerIcon: model.statusIcon

            accessibleId: "PrinterItem_" + index
            name: "printer_" + index
            parentName: "printer"
            displayName: model.displayName
            description: {
                var text = PrinterUtils.printerStatusText(model.state,
                                                          model.stateReasons,
                                                          model.acceptingJobs)
                var detail = PrinterUtils.printerStatusDetail(model.state,
                                                              model.stateReasons)
                return detail.length > 0 ? text + " · " + detail : text
            }
            icon: model.statusIcon
            weight: 20 + index
            pageType: DccObject.Menu
            page: PrinterDetailPage {}
            canSearch: true

            DccObject {
                accessibleId: "PrinterProperties_" + index
                name: "properties"
                parentName: "printer/" + printerItem.name
                displayName: qsTr("Properties")
                description: qsTr("Paper, quality and driver options")
                icon: "document-properties"
                weight: 10
                pageType: DccObject.Menu
                page: PrinterPropertiesPage {}
                property string printerName: printerItem.printerName
                canSearch: false
            }

            DccObject {
                accessibleId: "PrinterJobs_" + index
                name: "jobs"
                parentName: "printer/" + printerItem.name
                displayName: qsTr("Print Jobs")
                description: qsTr("Jobs queued for this printer")
                icon: "document-print"
                weight: 20
                pageType: DccObject.Menu
                page: PrinterJobsPage {}
                property string printerName: printerItem.printerName
                canSearch: false
            }

            DccObject {
                accessibleId: "PrinterSupplies_" + index
                name: "supplies"
                parentName: "printer/" + printerItem.name
                displayName: qsTr("Supplies")
                description: qsTr("Toner and ink levels")
                icon: "printer"
                weight: 30
                pageType: DccObject.Menu
                page: PrinterSuppliesPage {}
                property string printerName: printerItem.printerName
                canSearch: false
            }

            DccObject {
                accessibleId: "PrinterTroubleshoot_" + index
                name: "troubleshoot"
                parentName: "printer/" + printerItem.name
                displayName: qsTr("Troubleshooting")
                description: qsTr("Check the printer and queue state")
                icon: "dialog-information"
                weight: 40
                pageType: DccObject.Menu
                page: PrinterTroubleshootPage {}
                property string printerName: printerItem.printerName
                property string printerModel: printerItem.printerModel
                property string printerUri: printerItem.printerUri
                property int printerState: printerItem.printerState
                property string printerReasons: printerItem.printerReasons
                property bool printerEnabled: printerItem.printerEnabled
                property bool printerAccepting: printerItem.printerAccepting
                canSearch: false
            }
        }
    }

    DccObject {
        accessibleId: "PrinterAllJobs"
        name: "jobs"
        parentName: "printer"
        displayName: qsTr("Print Jobs")
        description: qsTr("Active and completed print jobs")
        icon: "document-print"
        weight: 500
        pageType: DccObject.Menu
        page: PrinterJobsPage {}
    }

    DccObject {
        accessibleId: "PrinterHelpPage"
        name: "help"
        parentName: "printer"
        displayName: qsTr("Help")
        description: qsTr("CUPS and printer setup information")
        icon: "dialog-information"
        weight: 600
        pageType: DccObject.Menu
        page: PrinterHelpPage {}
    }

    DccObject {
        accessibleId: "PrinterListRefresh"
        name: "refresh"
        parentName: "printer"
        displayName: qsTr("Refresh")
        icon: "view-refresh"
        weight: 900
        pageType: DccObject.Editor
        canSearch: false
        page: D.Button {
            text: qsTr("Refresh")
            enabled: !dccData.busy
            onClicked: dccData.refresh()
        }
    }

    Component.onCompleted: dccData.init()
}
