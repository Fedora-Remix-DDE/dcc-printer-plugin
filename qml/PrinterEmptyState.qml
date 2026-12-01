// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.deepin.dtk 1.0 as D
import org.deepin.dcc 1.0

import "PrinterUtils.js" as PrinterUtils

Item {
    id: root
    implicitHeight: 260

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 40, 360)
        spacing: 10

        D.DciIcon {
            name: "dcc_nav_printer"
            sourceSize: Qt.size(64, 64)
            Layout.alignment: Qt.AlignHCenter
        }

        D.Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            font: D.DTK.fontManager.t5
            text: dccData.error.length > 0
                  ? qsTr("Cannot connect to the print service")
                  : qsTr("No printers configured")
            wrapMode: Text.WordWrap
        }

        D.Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            font: D.DTK.fontManager.t7
            opacity: 0.7
            text: dccData.error.length > 0
                  ? PrinterUtils.errorText(dccData.error)
                  : qsTr("Connect a USB printer or add a network printer to get started.")
            wrapMode: Text.WordWrap
        }

        D.Button {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 10
            text: dccData.error.length > 0 ? qsTr("Retry") : qsTr("Add Printer")
            onClicked: {
                if (dccData.error.length > 0)
                    dccData.refresh()
                else
                    DccApp.showPage("printer/addPrinter")
            }
        }
    }
}
