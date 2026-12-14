#pragma once
#include "core/Types.h"
#include <QString>
#include <QStringList>
#include <QVector>
#include <yaml-cpp/yaml.h>
namespace nb {
class YamlEngine {
public:
 bool loadFile(const QString& path, QString* error=nullptr);
 bool loadText(const QString& text, QString* error=nullptr);
 bool saveFile(const QString& path, QString* error=nullptr) const;
 void setSchema(const QString& table,const QVector<Column>& columns);
 void setHint(const QString& hint);
 QString hint() const { return m_hint; }
 QVector<Column> columns() const { return m_columns; }
 QString tableName() const { return m_table; }
 ProcessResult process(const QString& input) const;
private:
 QString m_table{"records"};
 QString m_hint;
 QString m_fieldPattern{"([A-Za-z_][A-Za-z0-9_]*)\\s*:\\s*(.*?)(?=\\s+[A-Za-z_][A-Za-z0-9_]*\\s*:|$)"};
 QVector<Column> m_columns;
 YAML::Node m_root;
};
}