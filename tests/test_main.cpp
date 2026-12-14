#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <iostream>
#include "yaml/YamlEngine.h"
#include "database/Database.h"
#include "data/DataExchange.h"
static int fail(int code,const QString& message={}){if(!message.isEmpty())std::cerr<<message.toStdString()<<std::endl;return code;}
int main(int argc,char** argv){
 QCoreApplication app(argc,argv);QString error;
 const QString schema=R"(version: 1
table: inventory
columns:
  - name: HRN
    source: HRN
    type: Integer
    required: true
    unique: true
  - name: TOVAR
    source: TOVAR
    type: Text
    transform: uppercase
    required: true
)";
 nb::YamlEngine engine;if(!engine.loadText(schema,&error))return fail(1,error);
 auto good=engine.process("HRN:520 TOVAR:8shtuk");if(!good.ok()||good.records.size()!=1||!good.records[0].valid()||good.records[0].values["HRN"].toLongLong()!=520||good.records[0].values["TOVAR"].toString()!="8SHTUK")return fail(2);
 auto bad=engine.process("HRN:abc TOVAR:test");if(bad.records.isEmpty()||bad.records[0].valid())return fail(3);
 if(engine.loadText("columns: [",nullptr))return fail(4);
 QTemporaryDir dir;if(!dir.isValid())return fail(5);
 nb::Database db;if(!db.open(dir.filePath("test.sqlite"),&error))return fail(6,error);
 if(!db.ensureTable(engine.tableName(),engine.columns(),&error))return fail(7,error);
 if(!db.insert("inventory",good.records[0].values,&error))return fail(8,error);
 auto rows=db.select("inventory","HRN",false,50,&error);if(!rows.next()||rows.value(rows.record().indexOf("HRN")).toLongLong()!=520)return fail(9,error);
 const qint64 id=rows.value(rows.record().indexOf("id")).toLongLong();rows.finish();
 if(!db.update("inventory",id,{{"TOVAR","UPDATED"}},&error))return fail(10,error);
 auto filtered=db.selectWhere("inventory","TOVAR","LIKE","UPD%");if(!filtered.next()||filtered.value(filtered.record().indexOf("TOVAR")).toString()!="UPDATED")return fail(11);
 if(db.insert("inventory",good.records[0].values,&error))return fail(12,"UNIQUE constraint was not enforced");
 nb::Column extra;extra.name="NOTE";extra.source="NOTE";extra.type="Text";extra.defaultValue="new";auto columns=engine.columns();columns.push_back(extra);
 if(!db.ensureTable("inventory",columns,&error))return fail(13,error);
 auto migrated=db.select("inventory");if(!migrated.next()||migrated.value(migrated.record().indexOf("NOTE")).toString()!="new")return fail(14);
 const QString backup=dir.filePath("backup.sqlite");if(!db.backup(backup,&error))return fail(15,error);
 if(!db.remove("inventory",id,&error))return fail(16,error);
 auto empty=db.select("inventory");if(empty.next())return fail(17);empty.finish();
 if(!db.restore(backup,&error))return fail(18,error);
 auto restored=db.select("inventory");if(!restored.next()||restored.value(restored.record().indexOf("TOVAR")).toString()!="UPDATED")return fail(19);
 if(!db.tables().contains("inventory"))return fail(20);
 std::cout<<"All NextBase tests passed\n";return 0;
}