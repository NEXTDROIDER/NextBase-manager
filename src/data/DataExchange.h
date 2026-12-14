#pragma once
#include <QString>
#include <QStringList>
#include <QVector>
namespace nb {
struct TabularData { QStringList headers; QVector<QStringList> rows; };
class DataExchange {
public:
 static TabularData readFile(const QString& path,const QString& sheet={},QChar delimiter=QChar(),QString* error=nullptr);
 static bool writeFile(const QString& path,const QStringList& headers,const QVector<QStringList>& rows,QString* error=nullptr);
};
}