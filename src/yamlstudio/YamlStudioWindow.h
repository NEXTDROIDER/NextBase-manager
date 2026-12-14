#pragma once
#include <QMainWindow>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QLabel>
#include "yaml/YamlEngine.h"
class YamlStudioWindow:public QMainWindow{
 Q_OBJECT
public:explicit YamlStudioWindow(QWidget* parent=nullptr);
private:
 void buildUi();void newSchema();void openSchema();void saveSchema();void addColumn();void removeColumn();bool collectSchema(QString* error=nullptr);void refreshPreview();
 QLineEdit* m_tableName{};QPlainTextEdit* m_hint{};QTableWidget* m_columns{};QPlainTextEdit* m_preview{};QLabel* m_status{};QString m_path;nb::YamlEngine m_engine;
};