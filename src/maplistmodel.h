// SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef MAPLISTMODEL_H
#define MAPLISTMODEL_H

#include <QAbstractListModel>
#include <QHash>
#include <QVariantList>
#include <QVariantMap>

// A small role-based list model used for all CUPS data.  CUPS already returns
// flat attribute maps, so keeping the data as QVariantMap avoids a second set
// of C++ structs and keeps the QML side uniform (model.name, model.state, ...).
class MapListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged FINAL)

public:
    explicit MapListModel(const QStringList &roles, const QString &keyRole = QString(),
                          QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setItems(const QVariantList &items);
    void clear();

    Q_INVOKABLE QVariantMap get(int row) const;

Q_SIGNALS:
    void countChanged();

private:
    QVariantList m_items;
    QHash<int, QByteArray> m_roleNames;
    QString m_keyRole;
};

#endif // MAPLISTMODEL_H
