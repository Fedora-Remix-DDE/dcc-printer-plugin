// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "cupsservice.h"

#include "cupsclient.h"

#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QStandardPaths>

namespace {

bool isHelperUnavailable(const QString &error)
{
    return error.contains(QLatin1String("not available"), Qt::CaseInsensitive)
            || error.contains(QLatin1String("does not support"), Qt::CaseInsensitive);
}

QString processError(QProcess &process)
{
    QString message = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
    if (message.isEmpty())
        message = QString::fromLocal8Bit(process.readAllStandardOutput()).trimmed();
    if (message.isEmpty())
        message = QStringLiteral("%1 exited with code %2")
                          .arg(process.program())
                          .arg(process.exitCode());
    return message;
}

bool runProgram(const QString &program, const QStringList &arguments, QString *error)
{
    // Prefer the system locations.  Falling back to PATH is useful on
    // unusual layouts, but the desktop user's PATH must not be able to
    // replace a privileged CUPS administration tool with a look-alike.
    QString executable;
    const QStringList candidates = {
        QStringLiteral("/usr/sbin/%1").arg(program),
        QStringLiteral("/usr/bin/%1").arg(program),
        QStringLiteral("/sbin/%1").arg(program),
        QStringLiteral("/bin/%1").arg(program),
    };
    for (const QString &candidate : candidates) {
        const QFileInfo info(candidate);
        if (info.exists() && info.isExecutable()) {
            executable = candidate;
            break;
        }
    }
    if (executable.isEmpty())
        executable = QStandardPaths::findExecutable(program);
    if (executable.isEmpty()) {
        if (error)
            *error = QStringLiteral("%1 not found").arg(program);
        return false;
    }

    QProcess process;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    process.setProcessEnvironment(environment);
    process.start(executable, arguments);
    if (!process.waitForStarted(5000)) {
        if (error)
            *error = process.errorString();
        return false;
    }
    if (!process.waitForFinished(30000)) {
        process.kill();
        process.waitForFinished(2000);
        if (error)
            *error = QStringLiteral("%1 timed out").arg(program);
        return false;
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        if (error)
            *error = processError(process);
        return false;
    }
    return true;
}

QVariantMap printerSpec(const QVariantMap &spec)
{
    QVariantMap normalized;
    normalized.insert(QStringLiteral("name"),
                      spec.value(QStringLiteral("name")).toString().trimmed());
    normalized.insert(QStringLiteral("uri"),
                      spec.value(QStringLiteral("uri")).toString().trimmed());
    normalized.insert(QStringLiteral("ppd"),
                      spec.value(QStringLiteral("ppd")).toString().trimmed());
    normalized.insert(QStringLiteral("ppdFile"),
                      spec.value(QStringLiteral("ppdFile")).toString().trimmed());
    normalized.insert(QStringLiteral("info"),
                      spec.value(QStringLiteral("info")).toString().trimmed());
    normalized.insert(QStringLiteral("location"),
                      spec.value(QStringLiteral("location")).toString().trimmed());
    return normalized;
}

bool validPrinterName(const QString &name)
{
    static const QRegularExpression expression(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9_.-]{0,126}$"));
    return expression.match(name).hasMatch();
}

} // namespace

CupsService::CupsService(QObject *parent)
    : QObject(parent)
{
}

void CupsService::refreshPrinters()
{
    QVariantList printers;
    QString error;
    const bool ok = PrinterCups::listPrinters(&printers, &error);
    Q_EMIT printersRefreshed(ok ? printers : QVariantList(), ok ? QString() : error);
}

void CupsService::refreshDevices()
{
    QVariantList devices;
    QString error;
    bool ok = m_helper.devicesGet(&devices, &error);
    if (!ok && isHelperUnavailable(error)) {
        // cups-pk-helper is the Fedora path; direct CUPS discovery is a
        // useful fallback on systems where the helper is not installed.
        ok = PrinterCups::loadDevices(&devices, &error);
    }
    Q_EMIT helperAvailabilityChanged(m_helper.available());
    Q_EMIT devicesRefreshed(ok ? devices : QVariantList(), ok ? QString() : error);
}

void CupsService::loadPpds()
{
    QVariantList ppds;
    QString error;
    const bool ok = PrinterCups::loadPpds(&ppds, &error);
    Q_EMIT ppdsLoaded(ok ? ppds : QVariantList(), ok ? QString() : error);
}

void CupsService::loadJobs(const QString &printer, int whichJobs)
{
    QVariantList jobs;
    QString error;
    const bool ok = PrinterCups::loadJobs(printer, whichJobs, &jobs, &error);
    Q_EMIT jobsLoaded(ok ? jobs : QVariantList(), ok ? QString() : error);
}

void CupsService::loadOptions(const QString &printer)
{
    QVariantList options;
    QString error;
    const bool ok = PrinterCups::loadOptions(printer, &options, &error);
    Q_EMIT optionsLoaded(ok ? options : QVariantList(), ok ? QString() : error);
}

void CupsService::loadSupplies(const QString &printer)
{
    QVariantList supplies;
    QString error;
    const bool ok = PrinterCups::loadSupplies(printer, &supplies, &error);
    Q_EMIT suppliesLoaded(ok ? supplies : QVariantList(), ok ? QString() : error);
}

void CupsService::addPrinter(const QVariantMap &rawSpec)
{
    const QVariantMap spec = printerSpec(rawSpec);
    const QString name = spec.value(QStringLiteral("name")).toString();
    const QString uri = spec.value(QStringLiteral("uri")).toString();
    const QString ppd = spec.value(QStringLiteral("ppd")).toString();
    const QString ppdFile = spec.value(QStringLiteral("ppdFile")).toString();
    const QString info = spec.value(QStringLiteral("info")).toString();
    const QString location = spec.value(QStringLiteral("location")).toString();

    if (!validPrinterName(name)) {
        finishOperation(QStringLiteral("addPrinter"), false,
                        QStringLiteral("Printer name may contain letters, numbers, '.', '_' and '-' only"));
        return;
    }
    if (uri.isEmpty()) {
        finishOperation(QStringLiteral("addPrinter"), false,
                        QStringLiteral("A printer address is required"));
        return;
    }

    QString error;
    bool ok = false;
    if (m_helper.available()) {
        if (!ppdFile.isEmpty())
            ok = m_helper.printerAddWithPpdFile(name, uri, ppdFile, info, location, &error);
        else
            ok = m_helper.printerAdd(name, uri, ppd.isEmpty() ? QStringLiteral("everywhere") : ppd,
                                     info, location, &error);
    } else {
        error = QStringLiteral("cups-pk-helper is not available");
    }

    if (!ok && isHelperUnavailable(error)) {
        ok = addPrinterWithLpadmin(spec, &error);
    }

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("addPrinter"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to add printer") : error));
}

void CupsService::removePrinter(const QString &name)
{
    QString error;
    bool ok = false;
    if (m_helper.available())
        ok = m_helper.printerDelete(name, &error);
    else
        error = QStringLiteral("cups-pk-helper is not available");

    if (!ok && isHelperUnavailable(error))
        ok = runProgram(QStringLiteral("lpadmin"), { QStringLiteral("-x"), name }, &error);

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("removePrinter"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to remove printer") : error));
}

void CupsService::renamePrinter(const QString &oldName, const QString &newName)
{
    if (!validPrinterName(newName)) {
        finishOperation(QStringLiteral("renamePrinter"), false,
                        QStringLiteral("Printer name may contain letters, numbers, '.', '_' and '-' only"));
        return;
    }

    QString error;
    const bool hadHelper = m_helper.available();
    const bool ok = hadHelper ? m_helper.printerRename(oldName, newName, &error) : false;
    if (!hadHelper)
        error = QStringLiteral("Renaming a printer requires cups-pk-helper");

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("renamePrinter"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to rename printer") : error));
}

void CupsService::setDefaultPrinter(const QString &name)
{
    QString error;
    bool ok = false;
    if (m_helper.available())
        ok = m_helper.printerSetDefault(name, &error);
    else
        error = QStringLiteral("cups-pk-helper is not available");

    if (!ok && isHelperUnavailable(error))
        ok = runProgram(QStringLiteral("lpadmin"), { QStringLiteral("-d"), name }, &error);

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("setDefaultPrinter"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to set default printer") : error));
}

void CupsService::setPrinterEnabled(const QString &name, bool enabled)
{
    QString error;
    bool ok = false;
    if (m_helper.available())
        ok = m_helper.printerSetEnabled(name, enabled, &error);
    else
        error = QStringLiteral("cups-pk-helper is not available");

    if (!ok && isHelperUnavailable(error)) {
        ok = runProgram(enabled ? QStringLiteral("cupsenable") : QStringLiteral("cupsdisable"),
                        { name }, &error);
    }

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("setPrinterEnabled"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to change printer state") : error));
}

void CupsService::setPrinterAcceptJobs(const QString &name, bool accept)
{
    QString error;
    bool ok = false;
    if (m_helper.available())
        ok = m_helper.printerSetAcceptJobs(name, accept, &error);
    else
        error = QStringLiteral("cups-pk-helper is not available");

    if (!ok && isHelperUnavailable(error)) {
        ok = runProgram(accept ? QStringLiteral("cupsaccept") : QStringLiteral("cupsreject"),
                        { name }, &error);
    }

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("setPrinterAcceptJobs"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to change printer state") : error));
}

void CupsService::setPrinterShared(const QString &name, bool shared)
{
    QString error;
    bool ok = false;
    if (m_helper.available())
        ok = m_helper.printerSetShared(name, shared, &error);
    else
        error = QStringLiteral("cups-pk-helper is not available");

    if (!ok && isHelperUnavailable(error)) {
        ok = runProgram(QStringLiteral("lpadmin"),
                        { QStringLiteral("-p"), name,
                          QStringLiteral("-o"),
                          QStringLiteral("printer-is-shared=%1").arg(shared ? QStringLiteral("true")
                                                                           : QStringLiteral("false")) },
                        &error);
    }

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("setPrinterShared"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to change sharing") : error));
}

void CupsService::applyOptions(const QString &printer, const QVariantMap &values)
{
    if (values.isEmpty()) {
        finishOperation(QStringLiteral("applyOptions"), true, QString());
        return;
    }

    for (auto it = values.cbegin(); it != values.cend(); ++it) {
        const QString key = it.key();
        QStringList optionValues;
        if (it.value().canConvert<QStringList>())
            optionValues = it.value().toStringList();
        else
            optionValues.append(it.value().toString());
        if (optionValues.isEmpty())
            continue;

        QString error;
        bool ok = false;
        if (m_helper.available())
            ok = m_helper.printerAddOption(printer, key, optionValues, &error);
        else
            error = QStringLiteral("cups-pk-helper is not available");

        if (!ok && isHelperUnavailable(error))
            ok = applyOptionWithLpadmin(printer, key, optionValues.first(), &error);

        if (!ok) {
            Q_EMIT helperAvailabilityChanged(m_helper.available());
            finishOperation(QStringLiteral("applyOptions"), false,
                            error.isEmpty() ? QStringLiteral("Failed to apply option %1").arg(key) : error);
            return;
        }
    }

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("applyOptions"), true, QString());
}

void CupsService::printTestPage(const QString &printer)
{
    int jobId = 0;
    QString error;
    const bool ok = PrinterCups::printTestPage(printer, &jobId, &error);
    Q_EMIT testPageSent(printer, ok ? jobId : 0, ok ? QString() : error);
}

void CupsService::cancelJob(const QString &printer, int jobId)
{
    QString error;
    bool ok = PrinterCups::cancelJob(printer, jobId, &error);

    if (!ok && m_helper.available()) {
        QString helperError;
        if (m_helper.jobCancel(jobId, &helperError)) {
            ok = true;
            error.clear();
        } else if (!helperError.isEmpty()) {
            error = helperError;
        }
    }

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("cancelJob"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to cancel job") : error));
}

void CupsService::holdJob(int jobId)
{
    QString error;
    bool ok = m_helper.available() && m_helper.jobSetHoldUntil(jobId, QStringLiteral("indefinite"), &error);
    if (!ok) {
        QString fallbackError;
        if (PrinterCups::setJobHoldUntil(jobId, QStringLiteral("indefinite"), &fallbackError)) {
            ok = true;
            error.clear();
        } else if (!fallbackError.isEmpty()) {
            error = fallbackError;
        }
    }

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("holdJob"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to hold job") : error));
}

void CupsService::releaseJob(int jobId)
{
    QString error;
    bool ok = m_helper.available() && m_helper.jobSetHoldUntil(jobId, QStringLiteral("no-hold"), &error);
    if (!ok) {
        QString fallbackError;
        if (PrinterCups::setJobHoldUntil(jobId, QStringLiteral("no-hold"), &fallbackError)) {
            ok = true;
            error.clear();
        } else if (!fallbackError.isEmpty()) {
            error = fallbackError;
        }
    }

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("releaseJob"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to release job") : error));
}

void CupsService::restartJob(int jobId)
{
    QString error;
    bool ok = m_helper.available() && m_helper.jobRestart(jobId, &error);
    if (!ok) {
        QString fallbackError;
        if (PrinterCups::restartJob(jobId, &fallbackError)) {
            ok = true;
            error.clear();
        } else if (!fallbackError.isEmpty()) {
            error = fallbackError;
        }
    }

    Q_EMIT helperAvailabilityChanged(m_helper.available());
    finishOperation(QStringLiteral("restartJob"), ok,
                    ok ? QString() : (error.isEmpty() ? QStringLiteral("Failed to restart job") : error));
}

bool CupsService::runLpadmin(const QStringList &arguments, QString *error)
{
    return runProgram(QStringLiteral("lpadmin"), arguments, error);
}

bool CupsService::addPrinterWithLpadmin(const QVariantMap &spec, QString *error)
{
    const QString name = spec.value(QStringLiteral("name")).toString();
    const QString uri = spec.value(QStringLiteral("uri")).toString();
    const QString ppd = spec.value(QStringLiteral("ppd")).toString();
    const QString ppdFile = spec.value(QStringLiteral("ppdFile")).toString();
    const QString info = spec.value(QStringLiteral("info")).toString();
    const QString location = spec.value(QStringLiteral("location")).toString();

    QStringList arguments = {
        QStringLiteral("-p"), name,
        QStringLiteral("-E"),
        QStringLiteral("-v"), uri,
    };
    if (!ppdFile.isEmpty())
        arguments << QStringLiteral("-P") << ppdFile;
    else
        arguments << QStringLiteral("-m")
                  << (ppd.isEmpty() ? QStringLiteral("everywhere") : ppd);
    if (!info.isEmpty())
        arguments << QStringLiteral("-D") << info;
    if (!location.isEmpty())
        arguments << QStringLiteral("-L") << location;

    return runLpadmin(arguments, error);
}

bool CupsService::applyOptionWithLpadmin(const QString &printer, const QString &key,
                                         const QString &value, QString *error)
{
    return runLpadmin({ QStringLiteral("-p"), printer,
                        QStringLiteral("-o"),
                        QStringLiteral("%1=%2").arg(key, value) },
                      error);
}

void CupsService::finishOperation(const QString &operation, bool ok, const QString &error)
{
    Q_EMIT operationFinished(operation, ok, error);
    if (ok && (operation == QLatin1String("addPrinter")
               || operation == QLatin1String("removePrinter")
               || operation == QLatin1String("renamePrinter")
               || operation == QLatin1String("setDefaultPrinter")
               || operation == QLatin1String("setPrinterEnabled")
               || operation == QLatin1String("setPrinterAcceptJobs")
               || operation == QLatin1String("setPrinterShared")
               || operation == QLatin1String("applyOptions"))) {
        refreshPrinters();
    }
}
