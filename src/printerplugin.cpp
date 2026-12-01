// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "printerplugin.h"

#include "cupsclient.h"
#include "cupsservice.h"
#include "dccfactory.h"

#include <QThread>

PrinterPlugin::PrinterPlugin(QObject *parent)
    : QObject(parent)
    , m_printers(new MapListModel({
          QStringLiteral("name"),
          QStringLiteral("displayName"),
          QStringLiteral("modelName"),
          QStringLiteral("location"),
          QStringLiteral("uri"),
          QStringLiteral("info"),
          QStringLiteral("state"),
          QStringLiteral("stateReasons"),
          QStringLiteral("isDefault"),
          QStringLiteral("isShared"),
          QStringLiteral("isEnabled"),
          QStringLiteral("acceptingJobs"),
          QStringLiteral("statusIcon"),
      }, QStringLiteral("name"), this))
    , m_devices(new MapListModel({
          QStringLiteral("uri"),
          QStringLiteral("name"),
          QStringLiteral("makeModel"),
          QStringLiteral("location"),
          QStringLiteral("deviceId"),
          QStringLiteral("deviceClass"),
      }, QStringLiteral("uri"), this))
    , m_ppds(new MapListModel({
          QStringLiteral("name"),
          QStringLiteral("make"),
          QStringLiteral("makeModel"),
          QStringLiteral("label"),
          QStringLiteral("deviceId"),
          QStringLiteral("product"),
          QStringLiteral("type"),
          QStringLiteral("language"),
      }, QStringLiteral("name"), this))
    , m_jobs(new MapListModel({
          QStringLiteral("id"),
          QStringLiteral("name"),
          QStringLiteral("printer"),
          QStringLiteral("owner"),
          QStringLiteral("state"),
          QStringLiteral("size"),
          QStringLiteral("sizeText"),
          QStringLiteral("createdText"),
          QStringLiteral("priority"),
          QStringLiteral("canCancel"),
          QStringLiteral("canHold"),
          QStringLiteral("canRelease"),
      }, QStringLiteral("id"), this))
    , m_options(new MapListModel({
          QStringLiteral("group"),
          QStringLiteral("keyword"),
          QStringLiteral("label"),
          QStringLiteral("value"),
          QStringLiteral("defaultValue"),
          QStringLiteral("type"),
          QStringLiteral("choices"),
          QStringLiteral("choiceLabels"),
      }, QStringLiteral("keyword"), this))
    , m_supplies(new MapListModel({
          QStringLiteral("name"),
          QStringLiteral("color"),
          QStringLiteral("type"),
          QStringLiteral("level"),
          QStringLiteral("levelText"),
          QStringLiteral("known"),
      }, QStringLiteral("name"), this))
{
}

PrinterPlugin::~PrinterPlugin()
{
    if (m_thread && m_service) {
        QMetaObject::invokeMethod(m_service, [this] {
            delete m_service;
            m_service = nullptr;
        }, Qt::BlockingQueuedConnection);
    }
    if (m_thread) {
        m_thread->quit();
        m_thread->wait(5000);
    }
}

QString PrinterPlugin::cupsServer() const
{
    return PrinterCups::serverName();
}

QString PrinterPlugin::cupsUser() const
{
    return PrinterCups::userName();
}

void PrinterPlugin::init()
{
    if (m_initialized)
        return;
    m_initialized = true;

    m_thread = new QThread(this);
    m_service = new CupsService;
    m_service->moveToThread(m_thread);

    connect(m_thread, &QThread::finished, m_service, &QObject::deleteLater);
    connectService();

    m_thread->start();
    refresh();
}

void PrinterPlugin::connectService()
{
    connect(this, &PrinterPlugin::requestRefreshPrinters,
            m_service, &CupsService::refreshPrinters);
    connect(this, &PrinterPlugin::requestRefreshDevices,
            m_service, &CupsService::refreshDevices);
    connect(this, &PrinterPlugin::requestLoadPpds,
            m_service, &CupsService::loadPpds);
    connect(this, &PrinterPlugin::requestLoadJobs,
            m_service, &CupsService::loadJobs);
    connect(this, &PrinterPlugin::requestLoadOptions,
            m_service, &CupsService::loadOptions);
    connect(this, &PrinterPlugin::requestLoadSupplies,
            m_service, &CupsService::loadSupplies);
    connect(this, &PrinterPlugin::requestAddPrinter,
            m_service, &CupsService::addPrinter);
    connect(this, &PrinterPlugin::requestRemovePrinter,
            m_service, &CupsService::removePrinter);
    connect(this, &PrinterPlugin::requestRenamePrinter,
            m_service, &CupsService::renamePrinter);
    connect(this, &PrinterPlugin::requestSetDefaultPrinter,
            m_service, &CupsService::setDefaultPrinter);
    connect(this, &PrinterPlugin::requestSetPrinterEnabled,
            m_service, &CupsService::setPrinterEnabled);
    connect(this, &PrinterPlugin::requestSetPrinterAcceptJobs,
            m_service, &CupsService::setPrinterAcceptJobs);
    connect(this, &PrinterPlugin::requestSetPrinterShared,
            m_service, &CupsService::setPrinterShared);
    connect(this, &PrinterPlugin::requestApplyOptions,
            m_service, &CupsService::applyOptions);
    connect(this, &PrinterPlugin::requestPrintTestPage,
            m_service, &CupsService::printTestPage);
    connect(this, &PrinterPlugin::requestCancelJob,
            m_service, &CupsService::cancelJob);
    connect(this, &PrinterPlugin::requestHoldJob,
            m_service, &CupsService::holdJob);
    connect(this, &PrinterPlugin::requestReleaseJob,
            m_service, &CupsService::releaseJob);
    connect(this, &PrinterPlugin::requestRestartJob,
            m_service, &CupsService::restartJob);

    connect(m_service, &CupsService::printersRefreshed,
            this, &PrinterPlugin::onPrintersRefreshed);
    connect(m_service, &CupsService::devicesRefreshed,
            this, &PrinterPlugin::onDevicesRefreshed);
    connect(m_service, &CupsService::ppdsLoaded,
            this, &PrinterPlugin::onPpdsLoaded);
    connect(m_service, &CupsService::jobsLoaded,
            this, &PrinterPlugin::onJobsLoaded);
    connect(m_service, &CupsService::optionsLoaded,
            this, &PrinterPlugin::onOptionsLoaded);
    connect(m_service, &CupsService::suppliesLoaded,
            this, &PrinterPlugin::onSuppliesLoaded);
    connect(m_service, &CupsService::operationFinished,
            this, &PrinterPlugin::onOperationFinished);
    connect(m_service, &CupsService::testPageSent,
            this, &PrinterPlugin::onTestPageSent);
    connect(m_service, &CupsService::helperAvailabilityChanged,
            this, &PrinterPlugin::onHelperAvailabilityChanged);
}

void PrinterPlugin::refresh()
{
    setBusy(true);
    Q_EMIT requestRefreshPrinters();
}

void PrinterPlugin::refreshDevices()
{
    setBusy(true);
    Q_EMIT requestRefreshDevices();
}

void PrinterPlugin::loadPpds()
{
    setBusy(true);
    Q_EMIT requestLoadPpds();
}

void PrinterPlugin::loadJobs(const QString &printer, int whichJobs)
{
    setBusy(true);
    Q_EMIT requestLoadJobs(printer, whichJobs);
}

void PrinterPlugin::loadOptions(const QString &printer)
{
    setBusy(true);
    Q_EMIT requestLoadOptions(printer);
}

void PrinterPlugin::loadSupplies(const QString &printer)
{
    setBusy(true);
    Q_EMIT requestLoadSupplies(printer);
}

void PrinterPlugin::addPrinter(const QVariantMap &spec)
{
    setBusy(true);
    Q_EMIT requestAddPrinter(spec);
}

void PrinterPlugin::removePrinter(const QString &name)
{
    setBusy(true);
    Q_EMIT requestRemovePrinter(name);
}

void PrinterPlugin::renamePrinter(const QString &oldName, const QString &newName)
{
    setBusy(true);
    Q_EMIT requestRenamePrinter(oldName, newName);
}

void PrinterPlugin::setDefaultPrinter(const QString &name)
{
    setBusy(true);
    Q_EMIT requestSetDefaultPrinter(name);
}

void PrinterPlugin::setPrinterEnabled(const QString &name, bool enabled)
{
    setBusy(true);
    Q_EMIT requestSetPrinterEnabled(name, enabled);
}

void PrinterPlugin::setPrinterAcceptJobs(const QString &name, bool accept)
{
    setBusy(true);
    Q_EMIT requestSetPrinterAcceptJobs(name, accept);
}

void PrinterPlugin::setPrinterShared(const QString &name, bool shared)
{
    setBusy(true);
    Q_EMIT requestSetPrinterShared(name, shared);
}

void PrinterPlugin::applyOptions(const QString &printer, const QVariantMap &values)
{
    setBusy(true);
    Q_EMIT requestApplyOptions(printer, values);
}

void PrinterPlugin::printTestPage(const QString &printer)
{
    setBusy(true);
    Q_EMIT requestPrintTestPage(printer);
}

void PrinterPlugin::cancelJob(const QString &printer, int jobId)
{
    setBusy(true);
    Q_EMIT requestCancelJob(printer, jobId);
}

void PrinterPlugin::holdJob(int jobId)
{
    setBusy(true);
    Q_EMIT requestHoldJob(jobId);
}

void PrinterPlugin::releaseJob(int jobId)
{
    setBusy(true);
    Q_EMIT requestReleaseJob(jobId);
}

void PrinterPlugin::restartJob(int jobId)
{
    setBusy(true);
    Q_EMIT requestRestartJob(jobId);
}

void PrinterPlugin::clearError()
{
    setError(QString());
}

void PrinterPlugin::onPrintersRefreshed(const QVariantList &printers, const QString &error)
{
    m_printers->setItems(printers);
    setBusy(false);
    setError(error);
}

void PrinterPlugin::onDevicesRefreshed(const QVariantList &devices, const QString &error)
{
    m_devices->setItems(devices);
    setBusy(false);
    setError(error);
    Q_EMIT devicesRefreshed(devices, error);
}

void PrinterPlugin::onPpdsLoaded(const QVariantList &ppds, const QString &error)
{
    m_ppds->setItems(ppds);
    setBusy(false);
    setError(error);
}

void PrinterPlugin::onJobsLoaded(const QVariantList &jobs, const QString &error)
{
    m_jobs->setItems(jobs);
    setBusy(false);
    setError(error);
}

void PrinterPlugin::onOptionsLoaded(const QVariantList &options, const QString &error)
{
    m_options->setItems(options);
    setBusy(false);
    setError(error);
}

void PrinterPlugin::onSuppliesLoaded(const QVariantList &supplies, const QString &error)
{
    m_supplies->setItems(supplies);
    setBusy(false);
    setError(error);
}

void PrinterPlugin::onOperationFinished(const QString &operation, bool ok, const QString &error)
{
    setBusy(false);
    setError(ok ? QString() : error);
    Q_EMIT operationFinished(operation, ok, error);
}

void PrinterPlugin::onTestPageSent(const QString &printer, int jobId, const QString &error)
{
    setBusy(false);
    setError(error);
    Q_EMIT testPageSent(printer, jobId, error);
}

void PrinterPlugin::onHelperAvailabilityChanged(bool available)
{
    setHelperAvailable(available);
}

void PrinterPlugin::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    Q_EMIT busyChanged();
}

void PrinterPlugin::setError(const QString &error)
{
    if (m_error == error)
        return;
    m_error = error;
    Q_EMIT errorChanged();
}

void PrinterPlugin::setHelperAvailable(bool available)
{
    if (m_helperAvailable == available)
        return;
    m_helperAvailable = available;
    Q_EMIT helperAvailableChanged();
}

DCC_FACTORY_CLASS(PrinterPlugin)
#include "printerplugin.moc"
