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
    property int pendingCancelJob: -1
    property string pendingCancelPrinter: ""
    property string pendingCancelName: ""

    function load() {
        var which = filterCombo.currentIndex === 0 ? 0
                  : filterCombo.currentIndex === 1 ? 1
                  : -1
        dccData.loadJobs(printerName, which)
    }

    Component.onCompleted: load()
    onPrinterNameChanged: load()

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
                    text: printerName.length > 0
                          ? qsTr("Print Jobs — %1").arg(printerName)
                          : qsTr("Print Jobs")
                    elide: Text.ElideRight
                }

                D.Label {
                    Layout.fillWidth: true
                    font: D.DTK.fontManager.t7
                    opacity: 0.7
                    text: qsTr("Active and completed jobs")
                }
            }

            BusyIndicator {
                running: dccData.busy
                visible: running
                implicitWidth: 28
                implicitHeight: 28
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            spacing: 10

            D.ComboBox {
                id: filterCombo
                Layout.preferredWidth: 180
                model: [qsTr("Active"), qsTr("Completed"), qsTr("All")]
                currentIndex: 0
                onActivated: page.load()
            }

            Item { Layout.fillWidth: true }

            D.Button {
                text: qsTr("Refresh")
                enabled: !dccData.busy
                onClicked: page.load()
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
            visible: dccData.jobs.count === 0 && !dccData.busy && dccData.error.length === 0
            horizontalAlignment: Text.AlignHCenter
            font: D.DTK.fontManager.t7
            opacity: 0.7
            text: qsTr("There are no print jobs to show.")
        }

        ListView {
            id: jobList
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            clip: true
            model: dccData.jobs

            delegate: Rectangle {
                width: jobList.width
                height: jobLayout.implicitHeight + 20
                color: "transparent"

                ColumnLayout {
                    id: jobLayout
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.topMargin: 8
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        D.Label {
                            Layout.fillWidth: true
                            font: D.DTK.fontManager.t6
                            text: model.name.length > 0 ? model.name : qsTr("Untitled job")
                            elide: Text.ElideRight
                        }

                        D.Label {
                            font: D.DTK.fontManager.t7
                            opacity: 0.7
                            text: PrinterUtils.jobStateText(model.state)
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        D.Label {
                            Layout.fillWidth: true
                            font: D.DTK.fontManager.t8
                            opacity: 0.6
                            text: qsTr("%1 · %2 · %3")
                                      .arg(model.printer)
                                      .arg(model.owner)
                                      .arg(model.sizeText)
                            elide: Text.ElideRight
                        }

                        D.Label {
                            font: D.DTK.fontManager.t8
                            opacity: 0.6
                            text: model.createdText
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: 2
                        spacing: 8

                        D.Button {
                            text: qsTr("Cancel")
                            visible: model.canCancel
                            onClicked: {
                                page.pendingCancelJob = model.id
                                page.pendingCancelPrinter = model.printer
                                page.pendingCancelName = model.name
                                cancelDialog.open()
                            }
                        }
                        D.Button {
                            text: qsTr("Hold")
                            visible: model.canHold
                            onClicked: dccData.holdJob(model.id)
                        }
                        D.Button {
                            text: qsTr("Release")
                            visible: model.canRelease
                            onClicked: dccData.releaseJob(model.id)
                        }
                        D.Button {
                            text: qsTr("Restart")
                            visible: model.state === 9
                            onClicked: dccData.restartJob(model.id)
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1
                    color: Qt.rgba(0.5, 0.5, 0.5, 0.15)
                }
            }
        }
    }

    D.DialogWindow {
        id: cancelDialog
        width: 420
        modality: Qt.WindowModal
        title: qsTr("Cancel Print Job")

        ColumnLayout {
            width: parent.width - 20
            spacing: 10

            D.Label {
                Layout.fillWidth: true
                font: D.DTK.fontManager.t7
                text: qsTr("Cancel \"%1\"?").arg(page.pendingCancelName)
                wrapMode: Text.WordWrap
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 10
                D.Button {
                    Layout.fillWidth: true
                    text: qsTr("Keep Job")
                    onClicked: cancelDialog.close()
                }
                D.WarningButton {
                    Layout.fillWidth: true
                    text: qsTr("Cancel Job")
                    onClicked: {
                        dccData.cancelJob(page.pendingCancelPrinter, page.pendingCancelJob)
                        cancelDialog.close()
                    }
                }
            }
        }
    }

    Timer {
        interval: 5000
        repeat: true
        running: page.visible
        onTriggered: page.load()
    }

    Connections {
        target: dccData
        function onOperationFinished(operation, ok, error) {
            if (ok && (operation === "cancelJob"
                       || operation === "holdJob"
                       || operation === "releaseJob"
                       || operation === "restartJob")) {
                page.load()
            }
        }
    }
}
