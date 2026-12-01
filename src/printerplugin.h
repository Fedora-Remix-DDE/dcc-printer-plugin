// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef PRINTERPLUGIN_H
#define PRINTERPLUGIN_H

#include "maplistmodel.h"

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class QThread;
class CupsService;

class PrinterPlugin : public QObject
{
    Q_OBJECT
    Q_PROPERTY(MapListModel *printers READ printers CONSTANT FINAL)
    Q_PROPERTY(MapListModel *devices READ devices CONSTANT FINAL)
    Q_PROPERTY(MapListModel *ppds READ ppds CONSTANT FINAL)
    Q_PROPERTY(MapListModel *jobs READ jobs CONSTANT FINAL)
    Q_PROPERTY(MapListModel *options READ options CONSTANT FINAL)
    Q_PROPERTY(MapListModel *supplies READ supplies CONSTANT FINAL)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged FINAL)
    Q_PROPERTY(bool helperAvailable READ helperAvailable NOTIFY helperAvailableChanged FINAL)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged FINAL)
    Q_PROPERTY(QString cupsServer READ cupsServer CONSTANT FINAL)
    Q_PROPERTY(QString cupsUser READ cupsUser CONSTANT FINAL)

public:
    explicit PrinterPlugin(QObject *parent = nullptr);
    ~PrinterPlugin() override;

    MapListModel *printers() const { return m_printers; }
    MapListModel *devices() const { return m_devices; }
    MapListModel *ppds() const { return m_ppds; }
    MapListModel *jobs() const { return m_jobs; }
    MapListModel *options() const { return m_options; }
    MapListModel *supplies() const { return m_supplies; }

    bool busy() const { return m_busy; }
    bool helperAvailable() const { return m_helperAvailable; }
    QString error() const { return m_error; }
    QString cupsServer() const;
    QString cupsUser() const;

    Q_INVOKABLE void init();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void refreshDevices();
    Q_INVOKABLE void loadPpds();
    Q_INVOKABLE void loadJobs(const QString &printer, int whichJobs);
    Q_INVOKABLE void loadOptions(const QString &printer);
    Q_INVOKABLE void loadSupplies(const QString &printer);

    Q_INVOKABLE void addPrinter(const QVariantMap &spec);
    Q_INVOKABLE void removePrinter(const QString &name);
    Q_INVOKABLE void renamePrinter(const QString &oldName, const QString &newName);
    Q_INVOKABLE void setDefaultPrinter(const QString &name);
    Q_INVOKABLE void setPrinterEnabled(const QString &name, bool enabled);
    Q_INVOKABLE void setPrinterAcceptJobs(const QString &name, bool accept);
    Q_INVOKABLE void setPrinterShared(const QString &name, bool shared);
    Q_INVOKABLE void applyOptions(const QString &printer, const QVariantMap &values);
    Q_INVOKABLE void printTestPage(const QString &printer);

    Q_INVOKABLE void cancelJob(const QString &printer, int jobId);
    Q_INVOKABLE void holdJob(int jobId);
    Q_INVOKABLE void releaseJob(int jobId);
    Q_INVOKABLE void restartJob(int jobId);
    Q_INVOKABLE void clearError();

Q_SIGNALS:
    void busyChanged();
    void helperAvailableChanged();
    void errorChanged();
    void operationFinished(const QString &operation, bool ok, const QString &error);
    void testPageSent(const QString &printer, int jobId, const QString &error);
    void devicesRefreshed(const QVariantList &devices, const QString &error);

    void requestRefreshPrinters();
    void requestRefreshDevices();
    void requestLoadPpds();
    void requestLoadJobs(const QString &printer, int whichJobs);
    void requestLoadOptions(const QString &printer);
    void requestLoadSupplies(const QString &printer);
    void requestAddPrinter(const QVariantMap &spec);
    void requestRemovePrinter(const QString &name);
    void requestRenamePrinter(const QString &oldName, const QString &newName);
    void requestSetDefaultPrinter(const QString &name);
    void requestSetPrinterEnabled(const QString &name, bool enabled);
    void requestSetPrinterAcceptJobs(const QString &name, bool accept);
    void requestSetPrinterShared(const QString &name, bool shared);
    void requestApplyOptions(const QString &printer, const QVariantMap &values);
    void requestPrintTestPage(const QString &printer);
    void requestCancelJob(const QString &printer, int jobId);
    void requestHoldJob(int jobId);
    void requestReleaseJob(int jobId);
    void requestRestartJob(int jobId);

private Q_SLOTS:
    void onPrintersRefreshed(const QVariantList &printers, const QString &error);
    void onDevicesRefreshed(const QVariantList &devices, const QString &error);
    void onPpdsLoaded(const QVariantList &ppds, const QString &error);
    void onJobsLoaded(const QVariantList &jobs, const QString &error);
    void onOptionsLoaded(const QVariantList &options, const QString &error);
    void onSuppliesLoaded(const QVariantList &supplies, const QString &error);
    void onOperationFinished(const QString &operation, bool ok, const QString &error);
    void onTestPageSent(const QString &printer, int jobId, const QString &error);
    void onHelperAvailabilityChanged(bool available);

private:
    void setBusy(bool busy);
    void setError(const QString &error);
    void setHelperAvailable(bool available);
    void connectService();

    QThread *m_thread = nullptr;
    CupsService *m_service = nullptr;
    bool m_initialized = false;
    bool m_busy = false;
    bool m_helperAvailable = true;
    QString m_error;

    MapListModel *m_printers = nullptr;
    MapListModel *m_devices = nullptr;
    MapListModel *m_ppds = nullptr;
    MapListModel *m_jobs = nullptr;
    MapListModel *m_options = nullptr;
    MapListModel *m_supplies = nullptr;
};

#endif // PRINTERPLUGIN_H
