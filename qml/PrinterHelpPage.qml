// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.deepin.dtk 1.0 as D

Flickable {
    id: page
    contentWidth: width
    contentHeight: layout.implicitHeight
    clip: true

    ColumnLayout {
        id: layout
        width: page.width
        spacing: 10

        D.Label {
            Layout.fillWidth: true
            Layout.margins: 10
            font: D.DTK.fontManager.t5
            text: qsTr("Printer Help")
        }

        D.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            font: D.DTK.fontManager.t7
            text: qsTr("This page manages printers through CUPS. It does not download vendor drivers; it uses the drivers already installed on the system, IPP Everywhere, or a PPD file you select.")
            wrapMode: Text.WordWrap
        }

        D.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            font: D.DTK.fontManager.t6
            text: qsTr("Adding a printer")
        }

        D.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            font: D.DTK.fontManager.t7
            text: qsTr("1. Connect the printer by USB or make sure it is on the same network.\n2. Choose Add Printer and let CUPS discover the device, or enter its IP address/URI.\n3. Prefer IPP Everywhere for modern network printers. If it is not supported, choose an installed system driver or a local PPD file.")
            wrapMode: Text.WordWrap
        }

        D.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            font: D.DTK.fontManager.t6
            text: qsTr("CUPS web interface")
        }

        D.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            font: D.DTK.fontManager.t7
            text: qsTr("For server-wide settings, raw queues, or advanced diagnostics, open the CUPS web interface at http://localhost:631.")
            wrapMode: Text.WordWrap
        }

        D.Button {
            Layout.leftMargin: 10
            text: qsTr("Open CUPS Web Interface")
            onClicked: Qt.openUrlExternally("http://localhost:631")
        }

        D.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            font: D.DTK.fontManager.t8
            opacity: 0.6
            text: qsTr("CUPS server: %1").arg(dccData.cupsServer) + "\n"
                  + qsTr("User: %1").arg(dccData.cupsUser)
            wrapMode: Text.WordWrap
        }

        Item { Layout.preferredHeight: 10 }
    }
}
