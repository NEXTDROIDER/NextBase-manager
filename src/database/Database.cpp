#include "Database.h"
#include <QSqlError>
#include <QSqlRecord>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <sqlite3.h>
namespace nb {
bool Database::validIdentifier(const QString& s){return QRegularExpression("^[A-Za-z_][A-Za-z0-9_]{0,62}$").match(s).hasMatch();}
QString Database::quoteIdentifier(const QString& s){return "\""+s+"\"";}
QString Database::sqlType(const QString& t){if(t=="Integer"||t=="Boolean")return "INTEGER";if(t=="Real")return "REAL";return "TEXT";}
bool Database::open(const QString& path,QString* error){
 if(path.trimmed().isEmpty()){if(error)*error="Не указан путь к SQLite-файлу.";return false;}
 if(m_db.isValid()&&m_db.isOpen())m_db.close();
 const QString name="nextbase";
 if(QSqlDatabase::contains(name))m_db=QSqlDatabase::database(name);else m_db=QSqlDatabase::addDatabase("QSQLITE",name);
 m_path=QFileInfo(path).absoluteFilePath();m_db.setDatabaseName(m_path);m_db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=5000");
 if(!m_db.open()){if(error)*error=m_db.lastError().text();return false;}
 QSqlQuery pragma(m_db);if(!pragma.exec("PRAGMA foreign_keys=ON")||!pragma.exec("PRAGMA journal_mode=WAL")){if(error)*error=pragma.lastError().text();return false;}return true;
}
bool Database::ensureTable(const QString& table,const QVector<Column>& cols,QString* error){
 if(!m_db.isOpen()){if(error)*error="База данных не открыта.";return false;}
 if(!validIdentifier(table)||cols.isEmpty()){if(error)*error="Некорректное имя таблицы или пустая схема.";return false;}
 QSet<QString> seen;QStringList defs{"id INTEGER PRIMARY KEY AUTOINCREMENT"};
 for(const auto& c:cols){if(!validIdentifier(c.name)||seen.contains(c.name.toLower())){if(error)*error="Некорректное или повторяющееся имя столбца: "+c.name;return false;}seen.insert(c.name.toLower());QString d=quoteIdentifier(c.name)+" "+sqlType(c.type);if(c.required)d+=" NOT NULL";if(!c.defaultValue.isEmpty())d+=" DEFAULT '"+QString(c.defaultValue).replace("'","''")+"'";defs<<d;}
 QSqlQuery create(m_db);if(!create.exec("CREATE TABLE IF NOT EXISTS "+quoteIdentifier(table)+" ("+defs.join(", ")+")")){if(error)*error=create.lastError().text();return false;}
 QSet<QString> existing;QSqlQuery info(m_db);if(!info.exec("PRAGMA table_info("+quoteIdentifier(table)+")")){if(error)*error=info.lastError().text();return false;}while(info.next())existing.insert(info.value(info.record().indexOf("name")).toString().toLower());
 for(const auto& c:cols){if(existing.contains(c.name.toLower()))continue;
  if(c.required&&c.defaultValue.isEmpty()){QSqlQuery count(m_db);if(!count.exec("SELECT COUNT(*) FROM "+quoteIdentifier(table))||!count.next()){if(error)*error=count.lastError().text();return false;}if(count.value(0).toLongLong()>0){if(error)*error="Нельзя добавить обязательный столбец "+c.name+" без значения по умолчанию: таблица уже содержит записи.";return false;}}
  QString d=quoteIdentifier(c.name)+" "+sqlType(c.type);if(c.required)d+=" NOT NULL";if(!c.defaultValue.isEmpty())d+=" DEFAULT '"+QString(c.defaultValue).replace("'","''")+"'";QSqlQuery alter(m_db);if(!alter.exec("ALTER TABLE "+quoteIdentifier(table)+" ADD COLUMN "+d)){if(error)*error=alter.lastError().text();return false;}
 }
 for(const auto& c:cols)if(c.unique){QSqlQuery index(m_db);const QString name="ux_"+table+"_"+c.name;if(!index.exec("CREATE UNIQUE INDEX IF NOT EXISTS "+quoteIdentifier(name)+" ON "+quoteIdentifier(table)+" ("+quoteIdentifier(c.name)+")")){if(error)*error=index.lastError().text();return false;}}
 return true;
}
bool Database::insert(const QString& table,const QVariantMap& values,QString* error){
 if(!validIdentifier(table)||values.isEmpty()){if(error)*error="Некорректная таблица или пустая запись.";return false;}QStringList names,marks;for(auto i=values.cbegin();i!=values.cend();++i){if(!validIdentifier(i.key())){if(error)*error="Недопустимое имя столбца: "+i.key();return false;}names<<quoteIdentifier(i.key());marks<<"?";}
 QSqlQuery q(m_db);q.prepare("INSERT INTO "+quoteIdentifier(table)+" ("+names.join(",")+") VALUES ("+marks.join(",")+")");for(auto i=values.cbegin();i!=values.cend();++i)q.addBindValue(i.value());if(!q.exec()){if(error)*error=q.lastError().text();return false;}return true;
}
bool Database::update(const QString& table,qint64 id,const QVariantMap& values,QString* error){
 if(!validIdentifier(table)||values.isEmpty()){if(error)*error="Некорректная таблица или пустое изменение.";return false;}QStringList sets;for(auto i=values.cbegin();i!=values.cend();++i){if(!validIdentifier(i.key())||i.key()=="id"){if(error)*error="Недопустимое имя столбца для изменения.";return false;}sets<<quoteIdentifier(i.key())+"=?";}
 QSqlQuery q(m_db);q.prepare("UPDATE "+quoteIdentifier(table)+" SET "+sets.join(",")+" WHERE id=?");for(auto i=values.cbegin();i!=values.cend();++i)q.addBindValue(i.value());q.addBindValue(id);if(!q.exec()){if(error)*error=q.lastError().text();return false;}if(q.numRowsAffected()==0){if(error)*error="Запись не найдена или значения не изменились.";return false;}return true;
}
bool Database::remove(const QString& table,qint64 id,QString* error){if(!validIdentifier(table)){if(error)*error="Недопустимое имя таблицы.";return false;}QSqlQuery q(m_db);q.prepare("DELETE FROM "+quoteIdentifier(table)+" WHERE id=?");q.addBindValue(id);if(!q.exec()){if(error)*error=q.lastError().text();return false;}if(q.numRowsAffected()==0){if(error)*error="Запись не найдена.";return false;}return true;}
QSqlQuery Database::select(const QString& table,const QString& orderBy,bool descending,int limit,QString* error) const{
 QSqlQuery q(m_db);if(!validIdentifier(table)){if(error)*error="Недопустимое имя таблицы.";return q;}QString sql="SELECT * FROM "+quoteIdentifier(table);if(!orderBy.isEmpty()){if(!validIdentifier(orderBy)){if(error)*error="Недопустимое поле сортировки.";return q;}sql+=" ORDER BY "+quoteIdentifier(orderBy)+(descending?" DESC":" ASC");}sql+=" LIMIT "+QString::number(qBound(1,limit,10000));if(!q.exec(sql)&&error)*error=q.lastError().text();return q;
}
QSqlQuery Database::selectWhere(const QString& table,const QString& column,const QString& operation,const QVariant& value,const QString& orderBy,bool descending,int limit,QString* error) const{
 QSqlQuery q(m_db);static const QSet<QString> ops{"=","!=","<",">","<=",">=","LIKE"};if(!validIdentifier(table)||!validIdentifier(column)||!ops.contains(operation.toUpper())){if(error)*error="Недопустимое условие фильтра.";return q;}QString sql="SELECT * FROM "+quoteIdentifier(table)+" WHERE "+quoteIdentifier(column)+" "+operation.toUpper()+" ?";if(!orderBy.isEmpty()){if(!validIdentifier(orderBy)){if(error)*error="Недопустимое поле сортировки.";return q;}sql+=" ORDER BY "+quoteIdentifier(orderBy)+(descending?" DESC":" ASC");}sql+=" LIMIT "+QString::number(qBound(1,limit,10000));q.prepare(sql);q.addBindValue(value);if(!q.exec()&&error)*error=q.lastError().text();return q;
}
QStringList Database::tables(QString* error) const{QStringList result;QSqlQuery q(m_db);if(!q.exec("SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%' ORDER BY name")){if(error)*error=q.lastError().text();return result;}while(q.next())result<<q.value(0).toString();return result;}
bool Database::backup(const QString& destination,QString* error){
 if(!m_db.isOpen()||destination.isEmpty()){if(error)*error="База не открыта или не указан путь резервной копии.";return false;}
 const QString target=QFileInfo(destination).absoluteFilePath();if(target==m_path||QFile::exists(target)){if(error)*error="Файл уже существует или совпадает с текущей базой.";return false;}
 sqlite3* source=nullptr;sqlite3* output=nullptr;const QByteArray sourcePath=QFile::encodeName(m_path),targetPath=QFile::encodeName(target);
 int rc=sqlite3_open_v2(sourcePath.constData(),&source,SQLITE_OPEN_READONLY|SQLITE_OPEN_FULLMUTEX,nullptr);
 if(rc!=SQLITE_OK){if(error)*error=QString::fromUtf8(source?sqlite3_errmsg(source):"Не удалось открыть исходную базу.");if(source)sqlite3_close(source);return false;}
 sqlite3_busy_timeout(source,5000);rc=sqlite3_open_v2(targetPath.constData(),&output,SQLITE_OPEN_READWRITE|SQLITE_OPEN_CREATE|SQLITE_OPEN_FULLMUTEX,nullptr);
 if(rc!=SQLITE_OK){if(error)*error=QString::fromUtf8(output?sqlite3_errmsg(output):"Не удалось создать файл резервной копии.");if(output)sqlite3_close(output);sqlite3_close(source);QFile::remove(target);return false;}
 sqlite3_busy_timeout(output,5000);sqlite3_backup* backup=sqlite3_backup_init(output,"main",source,"main");
 if(!backup){if(error)*error=QString::fromUtf8(sqlite3_errmsg(output));sqlite3_close(output);sqlite3_close(source);QFile::remove(target);return false;}
 rc=sqlite3_backup_step(backup,-1);const int finishRc=sqlite3_backup_finish(backup);
 const bool ok=(rc==SQLITE_DONE||rc==SQLITE_OK)&&finishRc==SQLITE_OK;
 if(!ok&&error)*error=QString::fromUtf8(sqlite3_errmsg(output));
 sqlite3_close(output);sqlite3_close(source);if(!ok)QFile::remove(target);return ok;
}
bool Database::restore(const QString& source,QString* error){
 const QString from=QFileInfo(source).absoluteFilePath();if(!QFileInfo::exists(from)||from==m_path){if(error)*error="Файл восстановления не найден или совпадает с текущей базой.";return false;}
 const QString validationName="nextbase_restore_validation";if(QSqlDatabase::contains(validationName)){auto old=QSqlDatabase::database(validationName);old.close();old=QSqlDatabase();}
 bool valid=false;{
  auto check=QSqlDatabase::addDatabase("QSQLITE",validationName);check.setDatabaseName(from);
  if(check.open()){QSqlQuery integrity(check);valid=integrity.exec("PRAGMA integrity_check")&&integrity.next()&&integrity.value(0).toString()=="ok";if(!valid&&error)*error="Резервная копия SQLite не прошла integrity_check.";integrity.finish();check.close();}
  else if(error)*error="Не удалось открыть резервную копию: "+check.lastError().text();
 }
 QSqlDatabase::removeDatabase(validationName);if(!valid)return false;
 if(m_db.isOpen())m_db.close();QFile::remove(m_path+"-wal");QFile::remove(m_path+"-shm");
 if(QFile::exists(m_path)&&!QFile::remove(m_path)){if(error)*error="Не удалось заменить текущий файл базы.";return false;}
 if(!QFile::copy(from,m_path)){if(error)*error="Не удалось скопировать резервную копию.";return false;}
 if(!m_db.open()){if(error)*error="Не удалось открыть восстановленную базу: "+m_db.lastError().text();return false;}QSqlQuery pragma(m_db);pragma.exec("PRAGMA foreign_keys=ON");return true;
}
}