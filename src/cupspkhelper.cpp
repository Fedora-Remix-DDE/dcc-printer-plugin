// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "cupspkhelper.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusError>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QMap>
#include <QStringList>

#include <utility>

namespace {
constexpr auto kService = "org.opensuse.CupsPkHelper.Mechanism";
constexpr auto kPath = "/";
constexpr auto kInterface = "org.opensuse.CupsPkHelper.Mechanism";

QString dbusErrorText(const QString &name, const QString &message)
{
    if (name.contains(QLatin1String("NotPrivileged"))
        || name.contains(QLatin1String("AccessDenied"))) {
        return QStringLiteral("Authorization required");
    }
    if (name == QLatin1String("org.freedesktop.DBus.Error.ServiceUnknown")
        || name == QLatin1String("org.freedesktop.DBus.Error.NameHasNoOwner")) {
        return QStringLiteral("cups-pk-helper is not available");
    }
    if (name == QLatin1String("org.freedesktop.DBus.Error.UnknownMethod")) {
        return QStringLiteral("cups-pk-helper does not support this operation");
    }
    return message.isEmpty() ? name : message;
}
} // namespace

CupsPkHelper::CupsPkHelper()
    : m_available(true)
    , m_checked(false)
{
}

bool CupsPkHelper::available() const
{
    return m_available;
}

void CupsPkHelper::resetAvailability()
{
    m_available = true;
    m_checked = false;
}

QString CupsPkHelper::normalizeError(const QString &error) const
{
    if (error.contains(QLatin1String("NotPrivileged"), Qt::CaseInsensitive)
        || error.contains(QLatin1String("AccessDenied"), Qt::CaseInsensitive)
        || error.contains(QLatin1String("not authorized"), Qt::CaseInsensitive)) {
        return QStringLiteral("Authorization required");
    }
    return error;
}

bool CupsPkHelper::call(const QString &method, const QVariantList &arguments,
                        ReplyKind kind, QVariant *value, QString *error)
{
    QDBusInterface iface(QString::fromLatin1(kService),
                         QString::fromLatin1(kPath),
                         QString::fromLatin1(kInterface),
                         QDBusConnection::systemBus());
    if (!iface.isValid()) {
        m_available = false;
        m_checked = true;
        if (error)
            *error = QStringLiteral("cups-pk-helper is not available");
        return false;
    }

    const QDBusMessage reply = iface.callWithArgumentList(QDBus::Block, method, arguments);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        const QString message = dbusErrorText(reply.errorName(), reply.errorMessage());
        if (message.contains(QLatin1String("not available"), Qt::CaseInsensitive)
            || message.contains(QLatin1String("does not support"), Qt::CaseInsensitive)) {
            m_available = false;
        }
        m_checked = true;
        if (error)
            *error = message;
        return false;
    }

    m_available = true;
    m_checked = true;

    const QVariantList replyArguments = reply.arguments();
    if (kind == ReplyKind::Map) {
        for (const QVariant &argument : replyArguments) {
            QVariantMap map;
            bool isMap = false;
            if (argument.metaType().id() == qMetaTypeId<QDBusArgument>()) {
                QDBusArgument dbusArgument = argument.value<QDBusArgument>();
                dbusArgument >> map;
                isMap = true;
            } else if (argument.canConvert<QVariantMap>()) {
                map = argument.toMap();
                isMap = true;
            }
            if (isMap) {
                if (value)
                    *value = map;
                return true;
            }
            // cups-pk-helper returns an error string in some builds.
            const QString text = argument.toString();
            if (!text.isEmpty()) {
                if (error)
                    *error = normalizeError(text);
                return false;
            }
        }
        if (error)
            *error = QStringLiteral("Unexpected reply from cups-pk-helper");
        return false;
    }

    const QString replyError = replyArguments.isEmpty()
            ? QString()
            : replyArguments.first().toString();
    if (!replyError.isEmpty()) {
        if (error)
            *error = normalizeError(replyError);
        return false;
    }
    if (value)
        *value = replyError;
    return true;
}

bool CupsPkHelper::printerAdd(const QString &name, const QString &uri, const QString &ppd,
                              const QString &info, const QString &location, QString *error)
{
    return call(QStringLiteral("PrinterAdd"),
                { name, uri, ppd, info, location },
                ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::printerAddWithPpdFile(const QString &name, const QString &uri,
                                         const QString &ppdFile, const QString &info,
                                         const QString &location, QString *error)
{
    return call(QStringLiteral("PrinterAddWithPpdFile"),
                { name, uri, ppdFile, info, location },
                ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::printerDelete(const QString &name, QString *error)
{
    return call(QStringLiteral("PrinterDelete"), { name }, ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::printerRename(const QString &oldName, const QString &newName, QString *error)
{
    return call(QStringLiteral("PrinterRename"), { oldName, newName },
                ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::printerSetDefault(const QString &name, QString *error)
{
    return call(QStringLiteral("PrinterSetDefault"), { name },
                ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::printerSetEnabled(const QString &name, bool enabled, QString *error)
{
    return call(QStringLiteral("PrinterSetEnabled"), { name, enabled },
                ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::printerSetAcceptJobs(const QString &name, bool accept, QString *error)
{
    return call(QStringLiteral("PrinterSetAcceptJobs"), { name, accept, QString() },
                ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::printerSetShared(const QString &name, bool shared, QString *error)
{
    return call(QStringLiteral("PrinterSetShared"), { name, shared },
                ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::printerAddOption(const QString &name, const QString &option,
                                    const QStringList &values, QString *error)
{
    return call(QStringLiteral("PrinterAddOption"),
                { name, option, QVariant::fromValue(values) },
                ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::devicesGet(QVariantList *devices, QString *error)
{
    if (!devices)
        return false;
    devices->clear();

    QVariant value;
    if (!call(QStringLiteral("DevicesGet"),
              { 5, 100, QVariant::fromValue(QStringList()), QVariant::fromValue(QStringList()) },
              ReplyKind::Map, &value, error)) {
        return false;
    }

    const QVariantMap raw = value.toMap();
    QMap<int, QVariantMap> grouped;
    for (auto it = raw.cbegin(); it != raw.cend(); ++it) {
        const QString key = it.key();
        const int separator = key.lastIndexOf(QLatin1Char(':'));
        int index = 0;
        QString base = key;
        if (separator >= 0) {
            bool ok = false;
            const int parsed = key.mid(separator + 1).toInt(&ok);
            if (ok) {
                index = parsed;
                base = key.left(separator);
            }
        }
        grouped[index].insert(base, it.value());
    }

    for (const QVariantMap &group : std::as_const(grouped)) {
        const QString uri = group.value(QStringLiteral("device-uri")).toString();
        if (uri.isEmpty())
            continue;

        QVariantMap item;
        item.insert(QStringLiteral("uri"), uri);
        item.insert(QStringLiteral("name"),
                    group.value(QStringLiteral("device-info")).toString());
        item.insert(QStringLiteral("makeModel"),
                    group.value(QStringLiteral("device-make-and-model")).toString());
        item.insert(QStringLiteral("location"),
                    group.value(QStringLiteral("device-location")).toString());
        item.insert(QStringLiteral("deviceId"),
                    group.value(QStringLiteral("device-id")).toString());
        item.insert(QStringLiteral("deviceClass"),
                    group.value(QStringLiteral("device-class")).toString());
        devices->append(item);
    }
    return true;
}

bool CupsPkHelper::serverGetSettings(QVariantMap *settings, QString *error)
{
    QVariant value;
    if (!call(QStringLiteral("ServerGetSettings"), {}, ReplyKind::Map, &value, error))
        return false;
    if (settings)
        *settings = value.toMap();
    return true;
}

bool CupsPkHelper::serverSetSettings(const QVariantMap &settings, QString *error)
{
    return call(QStringLiteral("ServerSetSettings"), { settings },
                ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::jobCancel(int jobId, QString *error)
{
    return call(QStringLiteral("JobCancel"), { jobId }, ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::jobSetHoldUntil(int jobId, const QString &holdUntil, QString *error)
{
    return call(QStringLiteral("JobSetHoldUntil"), { jobId, holdUntil },
                ReplyKind::String, nullptr, error);
}

bool CupsPkHelper::jobRestart(int jobId, QString *error)
{
    return call(QStringLiteral("JobRestart"), { jobId }, ReplyKind::String, nullptr, error);
}
