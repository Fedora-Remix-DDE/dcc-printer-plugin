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
        DccApp.showPage(dccObj.parentName + "/" + name)
    }

    ColumnLayout {
        id: layout
        width: page.width
        spacing: 8

        D.Label {
            Layout.fillWidth: true
            Layout.margins: 10
            font: D.DTK.fontManager.t5
            text: qsTr("Troubleshooting")
        }

        D.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            font: D.DTK.fontManager.t7
            opacity: 0.7
            text: qsTr("Check the queue state before changing the printer configuration.")
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            spacing: 0

            PrinterValueRow {
                Layout.fillWidth: true
                label: qsTr("Queue state")
                value: PrinterUtils.printerStatusText(dccObj.printerState,
                                                      dccObj.printerReasons,
                                                      dccObj.printerAccepting)
            }
            PrinterValueRow {
                Layout.fillWidth: true
                label: qsTr("Enabled")
                value: dccObj.printerEnabled ? qsTr("Yes") : qsTr("No")
            }
            PrinterValueRow {
                Layout.fillWidth: true
                label: qsTr("Accepting jobs")
                value: dccObj.printerAccepting ? qsTr("Yes") : qsTr("No")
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

        D.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            color: "#d64d4d"
            font: D.DTK.fontManager.t7
            text: PrinterUtils.errorText(dccData.error)
            visible: text.length > 0
            wrapMode: Text.WordWrap
        }

        D.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            font: D.DTK.fontManager.t7
            text: PrinterUtils.printerStatusDetail(dccObj.printerState, dccObj.printerReasons)
            visible: text.length > 0
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            Layout.topMargin: 6
            spacing: 10

            D.Button {
                Layout.fillWidth: true
                text: qsTr("Refresh")
                enabled: !dccData.busy
                onClicked: dccData.refresh()
            }

            D.Button {
                Layout.fillWidth: true
                text: qsTr("Print Test Page")
                enabled: !dccData.busy
                onClicked: dccData.printTestPage(dccObj.printerName)
            }
        }

        D.ItemDelegate {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            text: qsTr("Open Print Jobs")
            icon.name: "document-print"
            onClicked: page.openSubPage("jobs")
        }

        D.ItemDelegate {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            text: qsTr("Open Properties")
            icon.name: "document-properties"
            onClicked: page.openSubPage("properties")
        }

        D.Label {
            Layout.fillWidth: true
            Layout.margins: 10
            font: D.DTK.fontManager.t8
            opacity: 0.6
            text: qsTr("If the printer is stopped, check that it is powered on and connected, then use the CUPS web interface at http://localhost:631 for advanced diagnostics.")
            wrapMode: Text.WordWrap
        }

        Item { Layout.preferredHeight: 10 }
    }
}
