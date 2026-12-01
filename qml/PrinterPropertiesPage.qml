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

    property string printerName: dccObj && dccObj.printerName ? dccObj.printerName : ""
    property var pending: ({})
    property int pendingCount: 0

    function load() {
        pending = ({})
        pendingCount = 0
        if (printerName.length > 0)
            dccData.loadOptions(printerName)
    }

    function markChanged(key, value) {
        var copy = {}
        for (var k in pending)
            copy[k] = pending[k]
        copy[key] = value
        pending = copy
        pendingCount = Object.keys(pending).length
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
                    text: qsTr("Printer Properties")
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
            visible: dccData.options.count === 0 && !dccData.busy && dccData.error.length === 0
            horizontalAlignment: Text.AlignHCenter
            font: D.DTK.fontManager.t7
            opacity: 0.7
            text: qsTr("This printer does not expose configurable PPD options.")
            wrapMode: Text.WordWrap
        }

        ListView {
            id: optionList
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            clip: true
            model: dccData.options
            section.property: "group"
            section.criteria: ViewSection.FullString
            section.delegate: Item {
                width: optionList.width
                height: 30
                D.Label {
                    anchors.left: parent.left
                    anchors.leftMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    font: D.DTK.fontManager.t6
                    opacity: 0.7
                    text: section
                }
            }

            delegate: D.ItemDelegate {
                id: optionDelegate
                width: optionList.width
                implicitHeight: 48
                backgroundVisible: false

                property var choices: model.choices
                property var labels: model.choiceLabels
                property string optionKeyword: model.keyword
                property string optionValue: model.value
                property int currentIndex: Math.max(0, choices.indexOf(optionValue))
                property string trueChoice: {
                    for (var i = 0; i < choices.length; ++i) {
                        var value = choices[i].toLowerCase()
                        if (value === "true" || value === "yes" || value === "on")
                            return choices[i]
                    }
                    return choices.length > 0 ? choices[0] : "True"
                }
                property string falseChoice: {
                    for (var i = 0; i < choices.length; ++i) {
                        var value = choices[i].toLowerCase()
                        if (value === "false" || value === "no" || value === "off")
                            return choices[i]
                    }
                    return choices.length > 1 ? choices[1] : "False"
                }

                contentItem: RowLayout {
                    spacing: 10

                    D.Label {
                        Layout.fillWidth: true
                        font: D.DTK.fontManager.t7
                        text: model.label
                        elide: Text.ElideRight
                    }

                    D.Switch {
                        visible: model.type === "boolean"
                        checked: optionDelegate.optionValue === optionDelegate.trueChoice
                        onToggled: page.markChanged(optionDelegate.optionKeyword,
                                                    checked ? optionDelegate.trueChoice
                                                            : optionDelegate.falseChoice)
                    }

                    D.ComboBox {
                        visible: model.type !== "boolean"
                        Layout.preferredWidth: 190
                        model: optionDelegate.labels
                        currentIndex: optionDelegate.currentIndex
                        onActivated: function(index) {
                            page.markChanged(optionDelegate.optionKeyword,
                                             optionDelegate.choices[index])
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            height: 1
            color: Qt.rgba(0.5, 0.5, 0.5, 0.2)
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 10
            spacing: 10

            D.Label {
                Layout.fillWidth: true
                font: D.DTK.fontManager.t7
                opacity: 0.7
                text: page.pendingCount > 0
                      ? qsTr("%1 option(s) changed").arg(page.pendingCount)
                      : qsTr("No changes")
            }

            D.Button {
                text: qsTr("Reload")
                enabled: !dccData.busy
                onClicked: page.load()
            }

            D.Button {
                text: qsTr("Apply")
                enabled: page.pendingCount > 0 && !dccData.busy
                onClicked: dccData.applyOptions(page.printerName, page.pending)
            }
        }
    }

    Connections {
        target: dccData
        function onOperationFinished(operation, ok, error) {
            if (operation === "applyOptions" && ok) {
                page.pending = ({})
                page.pendingCount = 0
                dccData.loadOptions(page.printerName)
            }
        }
    }
}
