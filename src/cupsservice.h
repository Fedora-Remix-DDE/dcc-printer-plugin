// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef CUPSSERVICE_H
#define CUPSSERVICE_H

#include "cupspkhelper.h"

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

// Lives in a worker thread.  UI never blocks on libcups or D-Bus.
class CupsService : public QObject
{
    Q_OBJECT

public:
    explicit CupsService(QObject *parent = nullptr);

    bool helperAvailable() const { return m_helper.available(); }

public Q_SLOTS:
    void refreshPrinters();
    void refreshDevices();
    void loadPpds();
    void loadJobs(const QString &printer, int whichJobs);
    void loadOptions(const QString &printer);
    void loadSupplies(const QString &printer);

    void addPrinter(const QVariantMap &spec);
    void removePrinter(const QString &name);
    void renamePrinter(const QString &oldName, const QString &newName);
    void setDefaultPrinter(const QString &name);
    void setPrinterEnabled(const QString &name, bool enabled);
    void setPrinterAcceptJobs(const QString &name, bool accept);
    void setPrinterShared(const QString &name, bool shared);
    void applyOptions(const QString &printer, const QVariantMap &values);
    void printTestPage(const QString &printer);

    void cancelJob(const QString &printer, int jobId);
    void holdJob(int jobId);
    void releaseJob(int jobId);
    void restartJob(int jobId);

Q_SIGNALS:
    void printersRefreshed(const QVariantList &printers, const QString &error);
    void devicesRefreshed(const QVariantList &devices, const QString &error);
    void ppdsLoaded(const QVariantList &ppds, const QString &error);
    void jobsLoaded(const QVariantList &jobs, const QString &error);
    void optionsLoaded(const QVariantList &options, const QString &error);
    void suppliesLoaded(const QVariantList &supplies, const QString &error);

    void operationFinished(const QString &operation, bool ok, const QString &error);
    void testPageSent(const QString &printer, int jobId, const QString &error);
    void helperAvailabilityChanged(bool available);

private:
    bool runLpadmin(const QStringList &arguments, QString *error);
    bool addPrinterWithLpadmin(const QVariantMap &spec, QString *error);
    bool applyOptionWithLpadmin(const QString &printer, const QString &key,
                                const QString &value, QString *error);
    void finishOperation(const QString &operation, bool ok, const QString &error);

    CupsPkHelper m_helper;
};

#endif // CUPSSERVICE_H
