// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.deepin.dtk 1.0 as D

import "PrinterUtils.js" as PrinterUtils

Item {
    id: page

    property string printerName: dccObj && dccObj.printerName !== undefined ? dccObj.printerName : ""

    function load() {
        if (printerName.length > 0)
            dccData.loadSupplies(printerName)
    }

    Component.onCompleted: load()
    onPrinterNameChanged: load()

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 10

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t5
                    text: qsTr("Supplies")
                    elide: Text.ElideRight
                }

                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t7
                    opacity: 0.7
                    text: printerName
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

        D.Label {
            Layout.fillWidth: true
            Layout.margins: 20
            visible: dccData.supplies.count === 0 && !dccData.busy && dccData.error.length === 0
            horizontalAlignment: Text.AlignHCenter
            font: D.DTK.fontManager.t7
            opacity: 0.7
            text: qsTr("This printer does not report toner or ink levels.")
            wrapMode: Text.WordWrap
        }

        ListView {
            id: supplyList
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            clip: true
            model: dccData.supplies

            delegate: Item {
                width: supplyList.width
                height: 58

                RowLayout {
                    anchors.fill: parent
                    spacing: 10

                    Rectangle {
                        width: 16
                        height: 16
                        radius: 8
                        color: model.color && model.color.length > 0 ? model.color : "transparent"
                        border.width: 1
                        border.color: Qt.rgba(0.5, 0.5, 0.5, 0.4)
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        D.Label {
                            Layout.fillWidth: true
                            font: D.DTK.fontManager.t7
                            text: model.name
                            elide: Text.ElideRight
                        }

                        ProgressBar {
                            Layout.fillWidth: true
                            from: 0
                            to: 100
                            value: model.known ? model.level : 0
                        }
                    }

                    D.Label {
                        Layout.preferredWidth: 54
                        horizontalAlignment: Text.AlignRight
                        font: D.DTK.fontManager.t7
                        opacity: model.known ? 1 : 0.6
                        text: model.levelText
                    }
                }
            }
        }
    }

    Timer {
        interval: 30000
        repeat: true
        running: page.visible
        onTriggered: page.load()
    }
}
