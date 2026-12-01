// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later

function printerStatusText(state, reasons, accepting) {
    if (!accepting)
        return qsTr("Paused")
    switch (state) {
    case 3:
        return qsTr("Ready")
    case 4:
        return qsTr("Printing")
    case 5:
        return qsTr("Stopped")
    default:
        return qsTr("Unknown")
    }
}

function printerStatusDetail(state, reasons) {
    if (!reasons || reasons === "none")
        return ""
    return reasons.replace(/,/g, ", ")
}

function jobStateText(state) {
    switch (state) {
    case 3:
        return qsTr("Pending")
    case 4:
        return qsTr("Held")
    case 5:
        return qsTr("Processing")
    case 6:
        return qsTr("Stopped")
    case 7:
        return qsTr("Canceled")
    case 8:
        return qsTr("Aborted")
    case 9:
        return qsTr("Completed")
    default:
        return qsTr("Unknown")
    }
}

function jobStateIcon(state) {
    switch (state) {
    case 5:
        return "document-print"
    case 9:
        return "emblem-ok-symbolic"
    case 7:
    case 8:
        return "dialog-error-symbolic"
    default:
        return "document"
    }
}

function sanitizePrinterName(value) {
    var text = (value || "").toString().trim()
    if (text.length === 0)
        return "printer"
    text = text.replace(/[^A-Za-z0-9_.-]+/g, "_")
    text = text.replace(/^[^A-Za-z0-9]+/, "")
    if (text.length === 0)
        return "printer"
    return text.substring(0, 64)
}

function hostFromUri(uri) {
    var text = (uri || "").toString()
    var match = text.match(/:\/\/([^\/]+)/)
    if (!match)
        return ""
    return match[1].replace(/:\d+$/, "")
}

function errorText(text) {
    if (!text)
        return ""
    if (text === "cups-pk-helper is not available")
        return qsTr("cups-pk-helper is not available. Install it or check the CUPS administration permissions.")
    if (text === "Authorization required")
        return qsTr("Administrator authorization is required.")
    if (text.indexOf("Cannot read the PPD of ") === 0)
        return qsTr("Cannot read the printer PPD: %1").arg(text.substring("Cannot read the PPD of ".length))
    if (text.indexOf("Printer name may contain") === 0)
        return qsTr("Printer name may contain letters, numbers, '.', '_' and '-' only.")
    if (text === "A printer address is required")
        return qsTr("Enter a printer address.")
    if (text.indexOf("Renaming a printer requires") === 0)
        return qsTr("Renaming a printer requires cups-pk-helper.")
    return text
}
