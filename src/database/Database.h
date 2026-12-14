#pragma once
#include "core/Types.h"
#include <QSqlDatabase>
#include <QStringList>
namespace nb {
class Database {
public:
 bool open(const QString& path,QString* error=nullptr);
 bool ensureTable(const QString& table,const QVector<Column>& columns,QString* error=nullptr);
 bool insert(const QString& table,const QVariantMap& values,QString* error=nullptr);
 QSqlDatabase connection() const { return m_db; }
private: QSqlDatabase m_db;
};
}