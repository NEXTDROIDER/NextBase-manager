#include "YamlEngine.h"
#include <QFile>
#include <QRegularExpression>
#include <QDate>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonParseError>
#include <algorithm>
#include <stdexcept>
namespace nb {
bool YamlEngine::loadFile(const QString& path, QString* error) {
 QFile f(path); if(!f.open(QIODevice::ReadOnly|QIODevice::Text)){if(error)*error=f.errorString();return false;}
 return loadText(QString::fromUtf8(f.readAll()),error);
}
bool YamlEngine::loadText(const QString& text, QString* error) {
 try {
  m_root=YAML::Load(text.toStdString());
  if(!m_root.IsMap() || !m_root["columns"] || !m_root["columns"].IsSequence()) throw std::runtime_error("YAML должен содержать массив columns.");
  m_table=QString::fromStdString(m_root["table"] ? m_root["table"].as<std::string>() : "records");
  const QRegularExpression identifier("^[A-Za-z_][A-Za-z0-9_]{0,62}$");
  if(!identifier.match(m_table).hasMatch()) throw std::runtime_error("Недопустимое имя таблицы.");
  m_columns.clear();
  for(const auto& n:m_root["columns"]) {
   if(!n.IsMap() || !n["name"]) throw std::runtime_error("У каждого столбца должно быть поле name.");
   Column c; c.name=QString::fromStdString(n["name"].as<std::string>());
   if(!identifier.match(c.name).hasMatch()) throw std::runtime_error(("Недопустимое имя столбца: "+c.name).toStdString());
   c.type=QString::fromStdString(n["type"] ? n["type"].as<std::string>() : "Text");
   c.required=n["required"] ? n["required"].as<bool>() : false;
   c.unique=n["unique"] ? n["unique"].as<bool>() : false;
   c.defaultValue=QString::fromStdString(n["default"] ? n["default"].as<std::string>() : "");
   c.source=QString::fromStdString(n["source"] ? n["source"].as<std::string>() : c.name.toStdString());
   c.transform=QString::fromStdString(n["transform"] ? n["transform"].as<std::string>() : "");
   c.description=QString::fromStdString(n["description"] ? n["description"].as<std::string>() : "");
   static const QStringList types{"Text","Integer","Real","Boolean","Date","DateTime","JSON"};
   if(!types.contains(c.type)) throw std::runtime_error(("Неизвестный тип: "+c.type).toStdString());
   if(!c.transform.isEmpty() && c.transform!="uppercase" && c.transform!="lowercase") throw std::runtime_error(("Неподдерживаемая трансформация: "+c.transform).toStdString());
   for(const auto& old:m_columns)if(old.name.compare(c.name,Qt::CaseInsensitive)==0)throw std::runtime_error(("Повтор имени столбца: "+c.name).toStdString());
   m_columns.push_back(c);
  }
  if(m_columns.isEmpty()) throw std::runtime_error("Добавьте хотя бы один столбец.");
  return true;
 } catch(const std::exception& e){if(error)*error=QString::fromUtf8(e.what());return false;}
}
void YamlEngine::setSchema(const QString& table,const QVector<Column>& columns) {
 m_table=table;m_columns=columns;m_root=YAML::Node(YAML::NodeType::Map);m_root["version"]=1;m_root["table"]=table.toStdString();m_root["columns"]=YAML::Node(YAML::NodeType::Sequence);
 for(const auto& c:columns){YAML::Node n;n["name"]=c.name.toStdString();n["source"]=c.source.toStdString();n["type"]=c.type.toStdString();n["required"]=c.required;n["unique"]=c.unique;if(!c.defaultValue.isEmpty())n["default"]=c.defaultValue.toStdString();if(!c.transform.isEmpty())n["transform"]=c.transform.toStdString();if(!c.description.isEmpty())n["description"]=c.description.toStdString();m_root["columns"].push_back(n);}
}
bool YamlEngine::saveFile(const QString& path, QString* error) const {
 try { YAML::Emitter out; out << m_root; QFile f(path); if(!f.open(QIODevice::WriteOnly|QIODevice::Text)){if(error)*error=f.errorString();return false;} f.write(QByteArray(out.c_str())); return true; }
 catch(const std::exception& e){if(error)*error=QString::fromUtf8(e.what());return false;}
}
ProcessResult YamlEngine::process(const QString& input) const {
 ProcessResult result; if(m_columns.isEmpty()){result.error="Сначала загрузите YAML-конфигурацию.";return result;}
 QRegularExpression rx(m_fieldPattern); if(!rx.isValid()){result.error="Некорректное регулярное выражение полей.";return result;}
 const auto lines=input.split(QRegularExpression("\\r?\\n"),Qt::SkipEmptyParts);
 for(int lineNo=0;lineNo<lines.size();++lineNo) {
  const QString line=lines[lineNo].trimmed(); if(line.isEmpty())continue;
  QVariantMap raw; auto it=rx.globalMatch(line);
  while(it.hasNext()){auto m=it.next();raw.insert(m.captured(1),m.captured(2).trimmed());}
  if(raw.isEmpty()){Record r;r.error=QString("Строка %1: не найдены пары ключ:значение.").arg(lineNo+1);result.records.push_back(r);continue;}
  Record rec;
  for(const auto& c:m_columns) {
   QVariant v=raw.value(c.source);
   if(!v.isValid() && !c.defaultValue.isEmpty())v=c.defaultValue;
   if(!v.isValid() || v.toString().isEmpty()) { if(c.required){rec.error=QString("Строка %1: обязательно поле %2 (источник %3).").arg(lineNo+1).arg(c.name,c.source);break;} rec.values.insert(c.name,QVariant());continue; }
   QString s=v.toString().trimmed();
   if(c.transform=="uppercase")s=s.toUpper(); else if(c.transform=="lowercase")s=s.toLower();
   if(c.type=="Integer"){bool ok=false;qlonglong n=s.toLongLong(&ok);if(!ok){rec.error=QString("Строка %1: поле %2 не является Integer.").arg(lineNo+1).arg(c.name);break;}v=n;}
   else if(c.type=="Real"){bool ok=false;double n=s.toDouble(&ok);if(!ok){rec.error=QString("Строка %1: поле %2 не является Real.").arg(lineNo+1).arg(c.name);break;}v=n;}
   else if(c.type=="Boolean"){QString b=s.toLower();if(b=="true"||b=="1"||b=="yes"||b=="да")v=true;else if(b=="false"||b=="0"||b=="no"||b=="нет")v=false;else{rec.error=QString("Строка %1: неверное Boolean в %2.").arg(lineNo+1).arg(c.name);break;}}
   else if(c.type=="Date"&&!QDate::fromString(s,Qt::ISODate).isValid()){rec.error=QString("Строка %1: дата %2 должна быть YYYY-MM-DD.").arg(lineNo+1).arg(c.name);break;}
   else if(c.type=="DateTime"&&!QDateTime::fromString(s,Qt::ISODate).isValid()){rec.error=QString("Строка %1: неверный DateTime в %2.").arg(lineNo+1).arg(c.name);break;}
   else if(c.type=="JSON"){QJsonParseError pe;auto doc=QJsonDocument::fromJson(s.toUtf8(),&pe);if(pe.error!=QJsonParseError::NoError||doc.isNull()){rec.error=QString("Строка %1: поле %2 содержит некорректный JSON-объект или массив.").arg(lineNo+1).arg(c.name);break;}v=s;}
   else v=s;
   rec.values.insert(c.name,v);
  }
  for(auto i=raw.cbegin();i!=raw.cend();++i){bool known=false;for(const auto& c:m_columns)if(c.source==i.key())known=true;if(!known)result.warnings<<QString("Строка %1: неизвестное поле %2 пропущено.").arg(lineNo+1).arg(i.key());}
  result.records.push_back(rec);
 }
 return result;
}
}