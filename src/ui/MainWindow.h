#pragma once
#include <QMainWindow>
#include <QTableWidget>
#include <QPlainTextEdit>
#include <QLabel>
#include "yaml/YamlEngine.h"
#include "database/Database.h"
class MainWindow:public QMainWindow{
 Q_OBJECT
public: explicit MainWindow(QWidget* parent=nullptr);
private slots: void openYaml(); void openDatabase(); void processInput(); void importTxt(); void importData(); void addRecords(); void editSchema(); void exploreDatabase();
private:
 void buildUi(); void setStatus(const QString& text); void showPreview();
 nb::YamlEngine m_engine; nb::Database m_db; nb::ProcessResult m_result;
 QPlainTextEdit* m_input{}; QTableWidget* m_preview{}; QLabel* m_configLabel{}; QLabel* m_dbLabel{}; QLabel* m_hintLabel{}; QString m_dbPath; QString m_yamlPath;
};