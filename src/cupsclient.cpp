// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "cupsclient.h"

#include <cups/adminutil.h>
#include <cups/cups.h>
#include <cups/ipp.h>
#include <cups/ppd.h>

#include <QDateTime>
#include <QFile>
#include <QLocale>

#include <cstring>
#include <functional>
#include <iterator>
#include <unistd.h>

namespace {

QString fromCString(const char *value)
{
    return value ? QString::fromUtf8(value) : QString();
}

const char *option(cups_dest_t *dest, const char *name)
{
    return cupsGetOption(name, dest->num_options, dest->options);
}

QString optionString(cups_dest_t *dest, const char *name)
{
    return fromCString(option(dest, name));
}

bool optionBool(cups_dest_t *dest, const char *name, bool defaultValue = false)
{
    const char *value = option(dest, name);
    if (!value)
        return defaultValue;
    return QString::fromLatin1(value).compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;
}

QString cleanReasons(const QString &reasons)
{
    if (reasons.isEmpty() || reasons == QLatin1String("none"))
        return {};
    return reasons;
}

QString printerIcon(int state, bool accepting)
{
    if (!accepting)
        return QStringLiteral("printer-paused");
    if (state == IPP_PRINTER_STOPPED)
        return QStringLiteral("printer-error");
    return QStringLiteral("printer");
}

QString jobSizeText(int size)
{
    if (size <= 0)
        return QStringLiteral("-");
    if (size >= 1024)
        return QStringLiteral("%1 MB").arg(QString::number(size / 1024.0, 'f', 1));
    return QStringLiteral("%1 KB").arg(size);
}

QString cupsStatusError(ipp_status_t status)
{
    if (status == IPP_STATUS_OK)
        return {};
    const char *message = ippErrorString(status);
    if (message && *message)
        return QString::fromUtf8(message);
    return QStringLiteral("CUPS error %1").arg(int(status));
}

bool checkResponse(ipp_t *response, QString *error)
{
    if (!response) {
        if (error)
            *error = PrinterCups::lastErrorString();
        return false;
    }

    const ipp_status_t status = ippGetStatusCode(response);
    if (status >= IPP_STATUS_ERROR_BAD_REQUEST) {
        if (error)
            *error = cupsStatusError(status);
        ippDelete(response);
        return false;
    }
    return true;
}

QString printerUri(const QString &printer)
{
    cups_dest_t *dest = cupsGetNamedDest(CUPS_HTTP_DEFAULT, printer.toUtf8().constData(), nullptr);
    QString uri;
    if (dest) {
        uri = optionString(dest, "printer-uri-supported");
        cupsFreeDests(1, dest);
    }
    if (uri.isEmpty())
        uri = QStringLiteral("ipp://localhost/printers/%1").arg(printer);
    return uri;
}

} // namespace

namespace PrinterCups {

QString lastErrorString()
{
    const char *message = cupsLastErrorString();
    if (message && *message)
        return QString::fromUtf8(message);
    return QStringLiteral("CUPS error %1").arg(int(cupsLastError()));
}

bool listPrinters(QVariantList *printers, QString *error)
{
    if (!printers)
        return false;
    printers->clear();

    cups_dest_t *dests = nullptr;
    const int count = cupsGetDests(&dests);
    if (count < 0 || (count == 0 && cupsLastError() != IPP_STATUS_OK)) {
        if (error)
            *error = lastErrorString();
        if (dests && count > 0)
            cupsFreeDests(count, dests);
        return false;
    }

    printers->reserve(count);
    for (int i = 0; i < count; ++i) {
        cups_dest_t *dest = dests + i;
        const QString name = fromCString(dest->name);
        const QString info = optionString(dest, "printer-info");
        const int state = optionString(dest, "printer-state").toInt();
        const bool accepting = optionBool(dest, "printer-is-accepting-jobs", true);
        const bool shared = optionBool(dest, "printer-is-shared");
        const QString reasons = cleanReasons(optionString(dest, "printer-state-reasons"));

        QVariantMap item;
        item.insert(QStringLiteral("name"), name);
        item.insert(QStringLiteral("displayName"), info.isEmpty() ? name : info);
        item.insert(QStringLiteral("modelName"), optionString(dest, "printer-make-and-model"));
        item.insert(QStringLiteral("location"), optionString(dest, "printer-location"));
        item.insert(QStringLiteral("info"), info);
        item.insert(QStringLiteral("uri"), optionString(dest, "device-uri").isEmpty()
                       ? optionString(dest, "printer-uri-supported")
                       : optionString(dest, "device-uri"));
        item.insert(QStringLiteral("state"), state);
        item.insert(QStringLiteral("stateReasons"), reasons);
        item.insert(QStringLiteral("isDefault"), dest->is_default != 0);
        item.insert(QStringLiteral("isShared"), shared);
        item.insert(QStringLiteral("isEnabled"), state != IPP_PRINTER_STOPPED);
        item.insert(QStringLiteral("acceptingJobs"), accepting);
        item.insert(QStringLiteral("statusIcon"), printerIcon(state, accepting));
        printers->append(item);
    }

    cupsFreeDests(count, dests);
    return true;
}

bool loadJobs(const QString &printer, int whichJobs, QVariantList *jobs, QString *error)
{
    if (!jobs)
        return false;
    jobs->clear();

    cups_job_t *cupsJobs = nullptr;
    const QByteArray printerName = printer.toUtf8();
    const int count = cupsGetJobs2(CUPS_HTTP_DEFAULT,
                                   &cupsJobs,
                                   printerName.isEmpty() ? nullptr : printerName.constData(),
                                   0,
                                   whichJobs);
    if (count < 0) {
        if (error)
            *error = lastErrorString();
        if (cupsJobs && count > 0)
            cupsFreeJobs(count, cupsJobs);
        return false;
    }

    jobs->reserve(count);
    for (int i = 0; i < count; ++i) {
        const cups_job_t *job = cupsJobs + i;
        QVariantMap item;
        item.insert(QStringLiteral("id"), job->id);
        item.insert(QStringLiteral("name"), fromCString(job->title));
        item.insert(QStringLiteral("printer"), fromCString(job->dest));
        item.insert(QStringLiteral("owner"), fromCString(job->user));
        item.insert(QStringLiteral("state"), int(job->state));
        item.insert(QStringLiteral("size"), job->size);
        item.insert(QStringLiteral("sizeText"), jobSizeText(job->size));
        item.insert(QStringLiteral("priority"), job->priority);
        item.insert(QStringLiteral("createdText"),
                    job->creation_time > 0
                        ? QLocale().toString(QDateTime::fromSecsSinceEpoch(qint64(job->creation_time)),
                                             QLocale::ShortFormat)
                        : QString());
        item.insert(QStringLiteral("canCancel"),
                    job->state >= IPP_JSTATE_PENDING && job->state <= IPP_JSTATE_STOPPED);
        item.insert(QStringLiteral("canHold"), job->state == IPP_JSTATE_PENDING
                       || job->state == IPP_JSTATE_PROCESSING);
        item.insert(QStringLiteral("canRelease"), job->state == IPP_JSTATE_HELD);
        jobs->append(item);
    }

    cupsFreeJobs(count, cupsJobs);
    return true;
}

bool loadOptions(const QString &printer, QVariantList *options, QString *error)
{
    if (!options)
        return false;
    options->clear();

    cups_dest_t *dest = cupsGetNamedDest(CUPS_HTTP_DEFAULT, printer.toUtf8().constData(), nullptr);
    if (!dest) {
        if (error)
            *error = lastErrorString();
        return false;
    }

    const char *ppdFile = cupsGetPPD(printer.toUtf8().constData());
    if (!ppdFile) {
        // cupsLastErrorString() can be "successful-ok" when the server has no
        // PPD for the queue (for example a raw queue); do not show that to
        // the user as the whole error.
        if (error) {
            const QString detail = lastErrorString();
            *error = QStringLiteral("Cannot read the PPD of %1").arg(printer);
            if (!detail.isEmpty() && detail != QLatin1String("successful-ok"))
                *error += QStringLiteral(": ") + detail;
        }
        cupsFreeDests(1, dest);
        return false;
    }

    const QString ppdPath = fromCString(ppdFile);
    ppd_file_t *ppd = ppdOpenFile(ppdPath.toUtf8().constData());
    if (!ppd) {
        if (error)
            *error = QStringLiteral("Cannot read the PPD of %1").arg(printer);
        unlink(ppdPath.toUtf8().constData());
        cupsFreeDests(1, dest);
        return false;
    }
    unlink(ppdPath.toUtf8().constData());

    std::function<void(const ppd_group_t *, const QString &)> appendOptions;
    appendOptions = [&](const ppd_group_t *group, const QString &fallbackGroup) {
        for (int i = 0; i < group->num_options; ++i) {
            const ppd_option_t *option = group->options + i;
            if (option->num_choices <= 0)
                continue;
            // The first version exposes single-choice and boolean options.
            // PICKMANY options are better represented by a dedicated editor.
            if (option->ui == PPD_UI_PICKMANY)
                continue;

            const QString keyword = fromCString(option->keyword);
            const QString label = option->text[0] ? fromCString(option->text) : keyword;
            const char *current = cupsGetOption(option->keyword, dest->num_options, dest->options);
            const QString value = current ? fromCString(current) : fromCString(option->defchoice);

            QVariantList values;
            QVariantList valueLabels;
            values.reserve(option->num_choices);
            valueLabels.reserve(option->num_choices);
            for (int j = 0; j < option->num_choices; ++j) {
                const ppd_choice_t *choice = option->choices + j;
                values.append(fromCString(choice->choice));
                valueLabels.append(choice->text[0] ? fromCString(choice->text)
                                                  : fromCString(choice->choice));
            }

            QVariantMap item;
            item.insert(QStringLiteral("group"),
                        group->text[0] ? fromCString(group->text) : fallbackGroup);
            item.insert(QStringLiteral("keyword"), keyword);
            item.insert(QStringLiteral("label"), label);
            item.insert(QStringLiteral("value"), value);
            item.insert(QStringLiteral("defaultValue"), fromCString(option->defchoice));
            item.insert(QStringLiteral("type"),
                        option->ui == PPD_UI_BOOLEAN ? QStringLiteral("boolean")
                                                     : QStringLiteral("pickone"));
            item.insert(QStringLiteral("choices"), values);
            item.insert(QStringLiteral("choiceLabels"), valueLabels);
            options->append(item);
        }

        for (int i = 0; i < group->num_subgroups; ++i) {
            const ppd_group_t *subgroup = group->subgroups + i;
            appendOptions(subgroup,
                          subgroup->text[0] ? fromCString(subgroup->text) : fallbackGroup);
        }
    };

    for (int i = 0; i < ppd->num_groups; ++i)
        appendOptions(ppd->groups + i, QStringLiteral("General"));

    ppdClose(ppd);
    cupsFreeDests(1, dest);
    return true;
}

bool loadSupplies(const QString &printer, QVariantList *supplies, QString *error)
{
    if (!supplies)
        return false;
    supplies->clear();

    ipp_t *request = ippNewRequest(IPP_OP_GET_PRINTER_ATTRIBUTES);
    const QByteArray uri = printerUri(printer).toUtf8();
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_URI, "printer-uri", nullptr, uri.constData());

    const char *attributes[] = {
        "marker-levels",
        "marker-names",
        "marker-colors",
        "marker-types",
        "printer-state-reasons"
    };
    ippAddStrings(request, IPP_TAG_OPERATION, IPP_TAG_KEYWORD, "requested-attributes",
                  int(std::size(attributes)), nullptr, attributes);

    ipp_t *response = cupsDoRequest(CUPS_HTTP_DEFAULT, request, "/");
    if (!checkResponse(response, error))
        return false;

    ipp_attribute_t *levels = ippFindAttribute(response, "marker-levels", IPP_TAG_ZERO);
    if (!levels) {
        ippDelete(response);
        return true;
    }

    ipp_attribute_t *names = ippFindAttribute(response, "marker-names", IPP_TAG_ZERO);
    ipp_attribute_t *colors = ippFindAttribute(response, "marker-colors", IPP_TAG_ZERO);
    ipp_attribute_t *types = ippFindAttribute(response, "marker-types", IPP_TAG_ZERO);

    const int count = ippGetCount(levels);
    supplies->reserve(count);
    for (int i = 0; i < count; ++i) {
        const int level = ippGetInteger(levels, i);
        const QString name = names && i < ippGetCount(names)
                ? fromCString(ippGetString(names, i, nullptr))
                : QStringLiteral("Supply %1").arg(i + 1);
        const QString color = colors && i < ippGetCount(colors)
                ? fromCString(ippGetString(colors, i, nullptr))
                : QString();
        const QString type = types && i < ippGetCount(types)
                ? fromCString(ippGetString(types, i, nullptr))
                : QString();

        QVariantMap item;
        item.insert(QStringLiteral("name"), name);
        item.insert(QStringLiteral("color"), color);
        item.insert(QStringLiteral("type"), type);
        item.insert(QStringLiteral("level"), level);
        item.insert(QStringLiteral("known"), level >= 0);
        item.insert(QStringLiteral("levelText"),
                    level < 0 ? QStringLiteral("-") : QStringLiteral("%1%").arg(level));
        supplies->append(item);
    }

    ippDelete(response);
    return true;
}

namespace {
void deviceCallback(const char *deviceClass, const char *deviceId,
                    const char *deviceInfo, const char *deviceMakeAndModel,
                    const char *deviceUri, const char *deviceLocation,
                    void *userData)
{
    auto *devices = static_cast<QVariantList *>(userData);
    if (!devices || !deviceUri || !*deviceUri)
        return;
    // cupsGetDevices() also enumerates backend schemes ("ipp", "socket",
    // ...).  Only entries with an actual device URI are addable.
    if (!strstr(deviceUri, "://"))
        return;

    QVariantMap item;
    item.insert(QStringLiteral("uri"), fromCString(deviceUri));
    item.insert(QStringLiteral("name"), fromCString(deviceInfo));
    item.insert(QStringLiteral("makeModel"), fromCString(deviceMakeAndModel));
    item.insert(QStringLiteral("location"), fromCString(deviceLocation));
    item.insert(QStringLiteral("deviceId"), fromCString(deviceId));
    item.insert(QStringLiteral("deviceClass"), fromCString(deviceClass));
    devices->append(item);
}
} // namespace

bool loadDevices(QVariantList *devices, QString *error)
{
    if (!devices)
        return false;
    devices->clear();

    const ipp_status_t status = cupsGetDevices(CUPS_HTTP_DEFAULT, 5, nullptr, nullptr,
                                               deviceCallback, devices);
    if (status >= IPP_STATUS_ERROR_BAD_REQUEST) {
        if (error) {
            const char *message = ippErrorString(status);
            *error = message && *message ? fromCString(message) : lastErrorString();
        }
        return false;
    }
    return true;
}

bool loadPpds(QVariantList *ppds, QString *error)
{
    if (!ppds)
        return false;
    ppds->clear();

    ipp_t *request = ippNewRequest(IPP_OP_CUPS_GET_PPDS);
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_URI, "printer-uri", nullptr,
                 "ipp://localhost/printers/");
    ippAddInteger(request, IPP_TAG_OPERATION, IPP_TAG_INTEGER, "limit", 2000);

    const char *attributes[] = {
        "ppd-name",
        "ppd-make",
        "ppd-make-and-model",
        "ppd-device-id",
        "ppd-product",
        "ppd-type",
        "ppd-natural-language"
    };
    ippAddStrings(request, IPP_TAG_OPERATION, IPP_TAG_KEYWORD, "requested-attributes",
                  int(std::size(attributes)), nullptr, attributes);

    ipp_t *response = cupsDoRequest(CUPS_HTTP_DEFAULT, request, "/");
    if (!checkResponse(response, error))
        return false;

    QVariantMap current;
    auto flush = [&]() {
        if (current.isEmpty())
            return;
        ppds->append(current);
        current.clear();
    };

    for (ipp_attribute_t *attr = ippFirstAttribute(response); attr;
         attr = ippNextAttribute(response)) {
        if (ippGetGroupTag(attr) != IPP_TAG_PRINTER)
            continue;

        const QString name = fromCString(ippGetName(attr));
        const char *value = ippGetString(attr, 0, nullptr);
        if (!value)
            continue;

        if (name == QLatin1String("ppd-name")) {
            flush();
            current.insert(QStringLiteral("name"), fromCString(value));
        } else if (name == QLatin1String("ppd-make")) {
            current.insert(QStringLiteral("make"), fromCString(value));
        } else if (name == QLatin1String("ppd-make-and-model")) {
            const QString makeModel = fromCString(value);
            current.insert(QStringLiteral("makeModel"), makeModel);
            current.insert(QStringLiteral("label"), makeModel);
        } else if (name == QLatin1String("ppd-device-id")) {
            current.insert(QStringLiteral("deviceId"), fromCString(value));
        } else if (name == QLatin1String("ppd-product")) {
            current.insert(QStringLiteral("product"), fromCString(value));
        } else if (name == QLatin1String("ppd-type")) {
            current.insert(QStringLiteral("type"), fromCString(value));
        } else if (name == QLatin1String("ppd-natural-language")) {
            current.insert(QStringLiteral("language"), fromCString(value));
        }
    }
    flush();

    for (int i = 0; i < ppds->size(); ++i) {
        QVariantMap item = ppds->at(i).toMap();
        if (item.value(QStringLiteral("label")).toString().isEmpty()) {
            const QString name = item.value(QStringLiteral("name")).toString();
            item.insert(QStringLiteral("label"), name);
            (*ppds)[i] = item;
        }
    }

    ippDelete(response);
    return true;
}

bool printTestPage(const QString &printer, int *jobId, QString *error)
{
    const QString testFile = QStringLiteral("/usr/share/cups/data/testprint");
    if (!QFile::exists(testFile)) {
        if (error)
            *error = QStringLiteral("%1 not found").arg(testFile);
        return false;
    }

    const int id = cupsPrintFile(printer.toUtf8().constData(),
                                 testFile.toUtf8().constData(),
                                 "Test Page",
                                 0,
                                 nullptr);
    if (id <= 0) {
        if (error)
            *error = lastErrorString();
        return false;
    }
    if (jobId)
        *jobId = id;
    return true;
}

bool cancelJob(const QString &printer, int jobId, QString *error)
{
    const ipp_status_t status = cupsCancelJob2(CUPS_HTTP_DEFAULT,
                                               printer.toUtf8().constData(),
                                               jobId,
                                               0);
    if (status != IPP_STATUS_OK) {
        if (error)
            *error = cupsStatusError(status);
        return false;
    }
    return true;
}

bool setJobHoldUntil(int jobId, const QString &holdUntil, QString *error)
{
    ipp_t *request = ippNewRequest(IPP_OP_SET_JOB_ATTRIBUTES);
    const QByteArray uri = QStringLiteral("ipp://localhost/jobs/%1").arg(jobId).toUtf8();
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_URI, "job-uri", nullptr, uri.constData());
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_NAME, "requesting-user-name", nullptr,
                 cupsUser());
    ippAddString(request, IPP_TAG_JOB, IPP_TAG_KEYWORD, "job-hold-until", nullptr,
                 holdUntil.toUtf8().constData());

    ipp_t *response = cupsDoRequest(CUPS_HTTP_DEFAULT, request, "/jobs/");
    if (!checkResponse(response, error))
        return false;
    ippDelete(response);
    return true;
}

bool restartJob(int jobId, QString *error)
{
    ipp_t *request = ippNewRequest(IPP_OP_RESTART_JOB);
    const QByteArray uri = QStringLiteral("ipp://localhost/jobs/%1").arg(jobId).toUtf8();
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_URI, "job-uri", nullptr, uri.constData());
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_NAME, "requesting-user-name", nullptr,
                 cupsUser());

    ipp_t *response = cupsDoRequest(CUPS_HTTP_DEFAULT, request, "/jobs/");
    if (!checkResponse(response, error))
        return false;
    ippDelete(response);
    return true;
}

QString serverName()
{
    return fromCString(cupsServer());
}

QString userName()
{
    return fromCString(cupsUser());
}

} // namespace PrinterCups
