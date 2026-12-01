// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef CUPPCLIENT_H
#define CUPPCLIENT_H

#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace PrinterCups {

QString lastErrorString();

bool listPrinters(QVariantList *printers, QString *error);
bool loadJobs(const QString &printer, int whichJobs, QVariantList *jobs, QString *error);
bool loadOptions(const QString &printer, QVariantList *options, QString *error);
bool loadSupplies(const QString &printer, QVariantList *supplies, QString *error);
bool loadPpds(QVariantList *ppds, QString *error);
bool loadDevices(QVariantList *devices, QString *error);

bool printTestPage(const QString &printer, int *jobId, QString *error);
bool cancelJob(const QString &printer, int jobId, QString *error);
bool setJobHoldUntil(int jobId, const QString &holdUntil, QString *error);
bool restartJob(int jobId, QString *error);

QString serverName();
QString userName();

} // namespace PrinterCups

#endif // CUPPCLIENT_H
