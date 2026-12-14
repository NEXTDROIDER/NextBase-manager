#include "DataExchange.h"
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>
#include <QSet>
#include <QVariant>
#include <xlsxdocument.h>
namespace nb {
static QVector<QStringList> parseDelimited(const QString& text,QChar delimiter){
 QVector<QStringList> rows;QStringList row;QString cell;bool quoted=false;
 for(int i=0;i<text.size();++i){const QChar ch=text[i];
  if(ch=='"'){if(quoted&&i+1<text.size()&&text[i+1]=='"'){cell+='"';++i;}else quoted=!quoted;}
  else if(ch==delimiter&&!quoted){row<<cell;cell.clear();}
  else if((ch=='\n'||ch=='\r')&&!quoted){if(ch=='\r'&&i+1<text.size()&&text[i+1]=='\n')++i;row<<cell;cell.clear();if(!(row.size()==1&&row[0].isEmpty()))rows<<row;row.clear();}
  else cell+=ch;
 }
 if(!cell.isEmpty()||!row.isEmpty()){row<<cell;rows<<row;}return rows;
}
static QString csvCell(QString s){if(s.contains('"')||s.contains(',')||s.contains(';')||s.contains('\n')||s.contains('\r')){s.replace("\"","\"\"");return "\""+s+"\"";}return s;}
TabularData DataExchange::readFile(const QString& path,const QString& sheet,QChar delimiter,QString* error){
 TabularData out;const QString ext=QFileInfo(path).suffix().toLower();
 if(ext=="xlsx"){
  QXlsx::Document book(path);if(!book.load()){if(error)*error="Не удалось открыть XLSX. Проверь файл.";return out;}
  if(!sheet.isEmpty()&&!book.selectSheet(sheet)){if(error)*error="Не удалось выбрать лист Excel: "+sheet;return out;}
  const auto dim=book.dimension();if(!dim.isValid())return out;
  for(int col=dim.firstColumn();col<=dim.lastColumn();++col)out.headers<<book.read(dim.firstRow(),col).toString().trimmed();
  for(int row=dim.firstRow()+1;row<=dim.lastRow();++row){QStringList values;bool nonEmpty=false;for(int col=dim.firstColumn();col<=dim.lastColumn();++col){QString v=book.read(row,col).toString();if(!v.isEmpty())nonEmpty=true;values<<v;}if(nonEmpty)out.rows<<values;}
  return out;
 }
 QFile file(path);if(!file.open(QIODevice::ReadOnly)){if(error)*error=file.errorString();return out;}
 QString text=QString::fromUtf8(file.readAll());if(!text.isEmpty()&&text.front()==QChar(0xFEFF))text.remove(0,1);
 if(ext=="json"){
  QJsonParseError parseError;const auto doc=QJsonDocument::fromJson(text.toUtf8(),&parseError);
  if(parseError.error!=QJsonParseError::NoError){if(error)*error="Ошибка JSON: "+parseError.errorString();return out;}
  QJsonArray array=doc.isArray()?doc.array():doc.object().value("rows").toArray();
  if(array.isEmpty()&&doc.isObject())array=doc.object().value("data").toArray();
  if(array.isEmpty()||!array.first().isObject()){if(error)*error="JSON должен содержать массив объектов или объект с массивом rows/data.";return out;}
  QSet<QString> seen;for(const auto& value:array){const auto obj=value.toObject();for(auto it=obj.begin();it!=obj.end();++it)if(!seen.contains(it.key())){seen.insert(it.key());out.headers<<it.key();}}
  for(const auto& value:array){const auto obj=value.toObject();QStringList row;for(const auto& key:out.headers){const auto v=obj.value(key);row<< (v.isObject()||v.isArray()?QString::fromUtf8(QJsonDocument(v.isObject()?QJsonDocument(v.toObject()):QJsonDocument(v.toArray())).toJson(QJsonDocument::Compact)):v.toVariant().toString());}out.rows<<row;}
  return out;
 }
 if(ext=="txt"){
  const QRegularExpression fieldPattern("([A-Za-z_][A-Za-z0-9_]*)\\s*:\\s*(.*?)(?=\\s+[A-Za-z_][A-Za-z0-9_]*\\s*:|$)");
  QVector<QVariantMap> records;QSet<QString> keys;
  for(const QString& line:text.split(QRegularExpression("[\\r\\n]+"),Qt::SkipEmptyParts)){QVariantMap values;auto it=fieldPattern.globalMatch(line);while(it.hasNext()){auto m=it.next();values.insert(m.captured(1),m.captured(2).trimmed());keys.insert(m.captured(1));}if(!values.isEmpty())records<<values;}
  if(!records.isEmpty()){out.headers=keys.values();out.headers.sort(Qt::CaseInsensitive);for(const auto& record:records){QStringList row;for(const auto& key:out.headers)row<<record.value(key).toString();out.rows<<row;}return out;}
 }
 if(delimiter.isNull()){
  const QString first=text.section(QRegularExpression("[\\r\\n]"),0,0);const int commas=first.count(QStringLiteral(",")),semis=first.count(QStringLiteral(";")),tabs=first.count(QStringLiteral("\\t"));delimiter=(tabs>commas&&tabs>semis)?QChar('\t'):(semis>commas?QChar(';'):QChar(','));
 }
 auto rows=parseDelimited(text,delimiter);if(rows.isEmpty())return out;
 out.headers=rows.takeFirst();for(auto& header:out.headers)header=header.trimmed();
 for(auto& row:rows){while(row.size()<out.headers.size())row<<QString();if(row.size()>out.headers.size())row= row.mid(0,out.headers.size());out.rows<<row;}
 return out;
}
bool DataExchange::writeFile(const QString& path,const QStringList& headers,const QVector<QStringList>& rows,QString* error){
 const QString ext=QFileInfo(path).suffix().toLower();
 if(ext=="xlsx"){
  QXlsx::Document book;for(int c=0;c<headers.size();++c)book.write(1,c+1,headers[c]);for(int r=0;r<rows.size();++r)for(int c=0;c<headers.size()&&c<rows[r].size();++c)book.write(r+2,c+1,rows[r][c]);
  if(!book.saveAs(path)){if(error)*error="Не удалось сохранить Excel-файл.";return false;}return true;
 }
 QFile file(path);if(!file.open(QIODevice::WriteOnly|QIODevice::Truncate)){if(error)*error=file.errorString();return false;}
 QTextStream stream(&file);stream.setEncoding(QStringConverter::Utf8);
 if(ext=="json"){
  QJsonArray array;for(const auto& row:rows){QJsonObject obj;for(int c=0;c<headers.size();++c)obj.insert(headers[c],c<row.size()?QJsonValue(row[c]):QJsonValue(QString()));array.append(obj);}
  stream<<QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Indented));return true;
 }
 const QChar sep=(ext=="txt")?QChar('\t'):QChar(',');
 auto writeRow=[&](const QStringList& row){QStringList cells;for(const auto& value:row)cells<<csvCell(value);stream<<cells.join(sep)<<'\n';};
 writeRow(headers);for(const auto& row:rows)writeRow(row);return true;
}
}