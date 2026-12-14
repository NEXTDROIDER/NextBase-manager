#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QSqlQuery>
#include <QSqlError>
#include <iostream>
#include "yaml/YamlEngine.h"
#include "database/Database.h"
int main(int argc,char** argv){
 QCoreApplication app(argc,argv);
 const QString schema=R"(version: 1
table: inventory
columns:
  - name: HRN
    source: HRN
    type: Integer
    required: true
  - name: TOVAR
    source: TOVAR
    type: Text
    transform: uppercase
    required: true
)";
 nb::YamlEngine engine;QString error;
 if(!engine.loadText(schema,&error)){std::cerr<<error.toStdString();return 1;}
 auto good=engine.process("HRN:520 TOVAR:8shtuk");
 if(!good.ok()||good.records.size()!=1||!good.records[0].valid()||good.records[0].values["HRN"].toLongLong()!=520||good.records[0].values["TOVAR"].toString()!="8SHTUK")return 2;
 auto bad=engine.process("HRN:abc TOVAR:test");
 if(bad.records.isEmpty()||bad.records[0].valid())return 3;
 if(engine.loadText("columns: [",nullptr))return 4;
 if(engine.loadText("table: 'bad-name'; columns: []",nullptr))return 5;
 QTemporaryDir dir;if(!dir.isValid())return 6;
 nb::Database db;if(!db.open(dir.filePath("test.sqlite"),&error)){std::cerr<<error.toStdString();return 7;}
 if(!db.ensureTable(engine.tableName(),engine.columns(),&error)){std::cerr<<error.toStdString();return 8;}
 if(!db.insert(engine.tableName(),good.records[0].values,&error)){std::cerr<<error.toStdString();return 9;}
 QSqlQuery q(db.connection());if(!q.exec("SELECT HRN,TOVAR FROM inventory")||!q.next())return 10;
 if(q.value(0).toLongLong()!=520||q.value(1).toString()!="8SHTUK")return 11;
 std::cout<<"All NextBase tests passed\n";return 0;
}
