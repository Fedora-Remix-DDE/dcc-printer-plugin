// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "maplistmodel.h"

MapListModel::MapListModel(const QStringList &roles, const QString &keyRole, QObject *parent)
    : QAbstractListModel(parent)
    , m_keyRole(keyRole)
{
    int role = Qt::UserRole + 1;
    for (const QString &name : roles)
        m_roleNames.insert(role++, name.toUtf8());
}

int MapListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_items.size();
}

QVariant MapListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return {};

    const QVariantMap item = m_items.at(index.row()).toMap();
    const QByteArray name = m_roleNames.value(role);
    if (name.isEmpty())
        return {};
    return item.value(QString::fromUtf8(name));
}

QHash<int, QByteArray> MapListModel::roleNames() const
{
    return m_roleNames;
}

void MapListModel::setItems(const QVariantList &items)
{
    // DccRepeater destroys its delegates on a model reset.  Refreshing a
    // status must therefore update the existing rows in place: a reset while
    // the user is navigating into a generated printer page can invalidate the
    // object the control center is resolving.
    if (!m_keyRole.isEmpty() && m_items.size() == items.size()) {
        bool sameKeys = true;
        for (int i = 0; i < items.size(); ++i) {
            const QString oldKey = m_items.at(i).toMap().value(m_keyRole).toString();
            const QString newKey = items.at(i).toMap().value(m_keyRole).toString();
            if (oldKey != newKey) {
                sameKeys = false;
                break;
            }
        }
        if (sameKeys) {
            m_items = items;
            if (!m_items.isEmpty())
                Q_EMIT dataChanged(index(0), index(m_items.size() - 1));
            return;
        }
    }

    beginResetModel();
    m_items = items;
    endResetModel();
    Q_EMIT countChanged();
}

void MapListModel::clear()
{
    if (m_items.isEmpty())
        return;
    beginResetModel();
    m_items.clear();
    endResetModel();
    Q_EMIT countChanged();
}

QVariantMap MapListModel::get(int row) const
{
    if (row < 0 || row >= m_items.size())
        return {};
    return m_items.at(row).toMap();
}
