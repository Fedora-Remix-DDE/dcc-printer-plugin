// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
import org.deepin.dcc 1.0

// Plugin metadata.  This file must not use dccData: the C++ part is loaded
// only after the module object has been accepted by the loader.
DccObject {
    accessibleId: "PrinterRoot"
    name: "printer"
    parentName: "device"
    displayName: qsTr("Printers")
    description: qsTr("Manage printers, print queues and print options")
    icon: "dcc_nav_printer"
    weight: 30
}
