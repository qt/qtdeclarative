// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#include "processmodel.h"

#include <iterator>

using namespace Qt::StringLiterals;

static const char *const columnNames[] = { "PID", "Name", "User", "State", "CPU %", "Memory (MB)" };
static constexpr int columnTotal = int(std::size(columnNames));

ProcessModel::ProcessModel(QObject *parent)
    : QAbstractTableModel(parent)
    , m_processes({
          {    1, u"systemd"_s,               0, u"Sleeping"_s,   0.0,   12 },
          {  101, u"qtcreator"_s,          1000, u"Running"_s,   35.5,  850 },
          {  202, u"qmlscene"_s,           1000, u"Running"_s,   72.0,  320 },
          {  303, u"Xorg"_s,                  0, u"Running"_s,   12.0,  210 },
          {  404, u"qtdiag"_s,             1000, u"Sleeping"_s,   0.0,   45 },
          {  505, u"firefox"_s,            1000, u"Running"_s,   88.5, 1450 },
          {  606, u"sshd"_s,                  0, u"Sleeping"_s,   0.5,    8 },
          {  707, u"QtWebEngineProcess"_s, 1000, u"Running"_s,   55.0,  620 },
          {  808, u"backupd"_s,               0, u"Stopped"_s,  100.0,  540 },
          {  909, u"bash"_s,               1001, u"Sleeping"_s,   0.0,    5 },
          { 1010, u"cc1plus"_s,            1001, u"Running"_s,   97.0,  480 },
      })
{
}

int ProcessModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_processes.size());
}

int ProcessModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : columnTotal;
}

QVariant ProcessModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};

    const Process &p = m_processes.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case 0: return p.pid;
        case 1: return p.name;
        case 2: return p.uid;
        case 3: return p.state;
        case 4: return p.cpuUsage;
        case 5: return p.memory;
        }
        return {};
    case PidRole:      return p.pid;
    case NameRole:     return p.name;
    case UidRole:      return p.uid;
    case StateRole:    return p.state;
    case CpuUsageRole: return p.cpuUsage;
    case MemoryRole:   return p.memory;
    }
    return {};
}

QVariant ProcessModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return QAbstractTableModel::headerData(section, orientation, role);
    if (section < 0 || section >= columnTotal)
        return {};
    return QString::fromLatin1(columnNames[section]);
}

//! [role names]
QHash<int, QByteArray> ProcessModel::roleNames() const
{
    QHash<int, QByteArray> roles = QAbstractTableModel::roleNames();
    roles[PidRole] = "pid";
    roles[NameRole] = "name";
    roles[UidRole] = "uid";
    roles[StateRole] = "state";
    roles[CpuUsageRole] = "cpuUsage";
    roles[MemoryRole] = "memory";
    return roles;
}
//! [role names]
