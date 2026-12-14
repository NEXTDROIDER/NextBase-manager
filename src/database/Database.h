#pragma once
#include "core/Types.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStringList>
namespace nb {
class Database {
public:
 bool open(const QString& path,QString* error=nullptr);
 bool ensureTable(const QString& table,const QVector<Column>& columns,QString* error=nullptr);
 bool insert(const QString& table,const QVariantMap& values,QString* error=nullptr);
 bool update(const QString& table,qint64 id,const QVariantMap& values,QString* error=nullptr);
 bool remove(const QString& table,qint64 id,QString* error=nullptr);
 QSqlQuery select(const QString& table,const QString& orderBy={},bool descending=false,int limit=500,QString* error=nullptr) const;
 QSqlQuery selectWhere(const QString& table,const QString& column,const QString& operation,const QVariant& value,const QString& orderBy={},bool descending=false,int limit=500,QString* error=nullptr) const;
 QStringList tables(QString* error=nullptr) const;
 bool backup(const QString& destination,QString* error=nullptr);
 bool restore(const QString& source,QString* error=nullptr);
 bool isOpen() const { return m_db.isOpen(); }
 QString databasePath() const { return m_path; }
 QSqlDatabase connection() const { return m_db; }
private:
 static bool validIdentifier(const QString& value);
 static QString quoteIdentifier(const QString& value);
 static QString sqlType(const QString& type);
 QSqlDatabase m_db;
 QString m_path;
};
}