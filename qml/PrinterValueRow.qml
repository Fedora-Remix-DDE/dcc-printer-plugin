// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import org.deepin.dtk 1.0 as D

Item {
    id: root
    property string label
    property string value
    property bool wrapValue: false

    implicitHeight: Math.max(32, row.implicitHeight + 8)

    RowLayout {
        id: row
        width: parent.width
        spacing: 16

        D.Label {
            Layout.preferredWidth: 110
            font: D.DTK.fontManager.t7
            opacity: 0.7
            text: root.label
            elide: Text.ElideRight
        }

        D.Label {
            Layout.fillWidth: true
            font: D.DTK.fontManager.t7
            text: root.value.length > 0 ? root.value : qsTr("-")
            elide: root.wrapValue ? Text.ElideNone : Text.ElideRight
            wrapMode: root.wrapValue ? Text.WordWrap : Text.NoWrap
        }
    }
}
