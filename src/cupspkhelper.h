// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef CUPSPKHELPER_H
#define CUPSPKHELPER_H

#include <QString>
#include <QVariantList>
#include <QVariantMap>

// Thin wrapper around cups-pk-helper (org.opensuse.CupsPkHelper.Mechanism).
// All methods return false and fill *error on failure.  The helper returns an
// empty error string on success; a non-empty string is a normal operation
// failure, while a D-Bus error means the helper or polkit is unavailable.
class CupsPkHelper
{
public:
    CupsPkHelper();

    bool available() const;
    void resetAvailability();

    bool printerAdd(const QString &name, const QString &uri, const QString &ppd,
                    const QString &info, const QString &location, QString *error);
    bool printerAddWithPpdFile(const QString &name, const QString &uri,
                               const QString &ppdFile, const QString &info,
                               const QString &location, QString *error);
    bool printerDelete(const QString &name, QString *error);
    bool printerRename(const QString &oldName, const QString &newName, QString *error);
    bool printerSetDefault(const QString &name, QString *error);
    bool printerSetEnabled(const QString &name, bool enabled, QString *error);
    bool printerSetAcceptJobs(const QString &name, bool accept, QString *error);
    bool printerSetShared(const QString &name, bool shared, QString *error);
    bool printerAddOption(const QString &name, const QString &option,
                          const QStringList &values, QString *error);

    bool devicesGet(QVariantList *devices, QString *error);
    bool serverGetSettings(QVariantMap *settings, QString *error);
    bool serverSetSettings(const QVariantMap &settings, QString *error);

    bool jobCancel(int jobId, QString *error);
    bool jobSetHoldUntil(int jobId, const QString &holdUntil, QString *error);
    bool jobRestart(int jobId, QString *error);

private:
    enum class ReplyKind { String, Map, Message };

    bool call(const QString &method, const QVariantList &arguments,
              ReplyKind kind, QVariant *value, QString *error);
    QString normalizeError(const QString &error) const;

    mutable bool m_available;
    mutable bool m_checked;
};

#endif // CUPSPKHELPER_H
