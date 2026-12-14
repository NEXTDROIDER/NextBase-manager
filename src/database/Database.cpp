#include "Database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
namespace nb {
static QString sqlType(const QString& t){if(t=="Integer"||t=="Boolean")return "INTEGER";if(t=="Real")return "REAL";return "TEXT";}
bool Database::open(const QString& path,QString* error){
 if(QSqlDatabase::contains("nextbase"))m_db=QSqlDatabase::database("nextbase");else m_db=QSqlDatabase::addDatabase("QSQLITE","nextbase");
 m_db.setDatabaseName(path);if(!m_db.open()){if(error)*error=m_db.lastError().text();return false;}return true;
}
bool Database::ensureTable(const QString& table,const QVector<Column>& cols,QString* error){
 QStringList defs{"id INTEGER PRIMARY KEY AUTOINCREMENT"};
 for(const auto& c:cols){QString d="\""+c.name+"\" "+sqlType(c.type);if(c.required)d+=" NOT NULL";if(c.unique)d+=" UNIQUE";if(!c.defaultValue.isEmpty())d+=" DEFAULT '"+QString(c.defaultValue).replace("'","''")+"'";defs<<d;}
 QSqlQuery q(m_db);if(!q.exec("CREATE TABLE IF NOT EXISTS \""+table+"\" ("+defs.join(",")+")")){if(error)*error=q.lastError().text();return false;}return true;
}
bool Database::insert(const QString& table,const QVariantMap& values,QString* error){
 if(values.isEmpty()){if(error)*error="Нет данных для записи.";return false;}
 QStringList names,marks;for(auto i=values.cbegin();i!=values.cend();++i){names<<"\""+i.key()+"\"";marks<<"?";}
 QSqlQuery q(m_db);q.prepare("INSERT INTO \""+table+"\" ("+names.join(",")+") VALUES ("+marks.join(",")+")");
 for(auto i=values.cbegin();i!=values.cend();++i)q.addBindValue(i.value());
 if(!q.exec()){if(error)*error=q.lastError().text();return false;}return true;
}
}