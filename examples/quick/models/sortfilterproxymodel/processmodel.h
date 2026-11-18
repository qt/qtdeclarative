// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#ifndef PROCESSMODEL_H
#define PROCESSMODEL_H

#include <QAbstractTableModel>
#include <QList>
#include <QString>
#include <QtQml/qqmlregistration.h>

class ProcessModel : public QAbstractTableModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ count CONSTANT FINAL)

public:
    //! [roles]
    enum Roles {
        PidRole = Qt::UserRole + 1,
        NameRole,
        UidRole,
        StateRole,
        CpuUsageRole,
        MemoryRole
    };
    Q_ENUM(Roles)
    //! [roles]

    explicit ProcessModel(QObject *parent = nullptr);

    int count() const { return int(m_processes.size()); }

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    struct Process {
        int pid;
        QString name;
        int uid;
        QString state;
        double cpuUsage;
        int memory;
    };
    QList<Process> m_processes;
};

#endif
