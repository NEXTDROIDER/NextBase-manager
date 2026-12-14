#include "MainWindow.h"
#include <QApplication>
#include <QFileDialog>
#include <QMessageBox>
#include <QToolBar>
#include <QDockWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QFile>
#include <QStatusBar>
MainWindow::MainWindow(QWidget* p):QMainWindow(p){buildUi();setWindowTitle("NextBase Manager");resize(1180,760);}
void MainWindow::buildUi(){
 setStyleSheet("QMainWindow,QWidget{background:#171b20;color:#e7edf2;font-family:'Segoe UI';font-size:10pt} QToolBar{background:#20262d;border:0;padding:8px;spacing:8px} QPushButton{background:#26343a;border:1px solid #34464a;border-radius:7px;padding:9px 14px} QPushButton:hover{background:#176b5c} QPlainTextEdit,QTableWidget{background:#101419;border:1px solid #303a42;border-radius:8px;selection-background-color:#147d69} QHeaderView::section{background:#242d34;color:#c8d4d9;padding:7px;border:0} QLabel#heading{font-size:18pt;font-weight:600;color:#f4f7f8}");
 auto* bar=addToolBar("Main");bar->addAction("Открыть YAML",[this]{openYaml();});bar->addAction("База SQLite",[this]{openDatabase();});bar->addAction("Импорт TXT",[this]{importTxt();});
 auto* central=new QWidget;auto* root=new QVBoxLayout(central);auto* title=new QLabel("NextBase Manager");title->setObjectName("heading");root->addWidget(title);
 auto* info=new QHBoxLayout;m_configLabel=new QLabel("Конфигурация: не выбрана");m_dbLabel=new QLabel("База: не открыта");info->addWidget(m_configLabel);info->addStretch();info->addWidget(m_dbLabel);root->addLayout(info);
 root->addWidget(new QLabel("Входные данные — одна или несколько записей:"));
 m_input=new QPlainTextEdit;m_input->setPlaceholderText("HRN:520 TOVAR:8SHTUK");m_input->setMinimumHeight(170);root->addWidget(m_input);
 auto* actions=new QHBoxLayout;auto* run=new QPushButton("Обработать");auto* add=new QPushButton("Добавить в базу");actions->addWidget(run);actions->addWidget(add);actions->addStretch();root->addLayout(actions);
 root->addWidget(new QLabel("Предварительный просмотр"));m_preview=new QTableWidget;root->addWidget(m_preview,1);
 connect(run,&QPushButton::clicked,this,&MainWindow::processInput);connect(add,&QPushButton::clicked,this,&MainWindow::addRecords);setCentralWidget(central);
 statusBar()->showMessage("Готово · YAML-driven import");
}
void MainWindow::setStatus(const QString& s){statusBar()->showMessage(s,7000);}
void MainWindow::openYaml(){auto p=QFileDialog::getOpenFileName(this,"Открыть YAML",{},"YAML (*.yml *.yaml)");if(p.isEmpty())return;QString e;if(!m_engine.loadFile(p,&e)){QMessageBox::critical(this,"Ошибка YAML",e);return;}m_configLabel->setText("Конфигурация: "+p);setStatus("YAML загружен · столбцов: "+QString::number(m_engine.columns().size()));}
void MainWindow::openDatabase(){auto p=QFileDialog::getSaveFileName(this,"Открыть или создать SQLite",{},"SQLite (*.db *.sqlite)");if(p.isEmpty())return;QString e;if(!m_db.open(p,&e)){QMessageBox::critical(this,"SQLite",e);return;}m_dbPath=p;m_dbLabel->setText("База: "+p);if(!m_engine.columns().isEmpty()&&!m_db.ensureTable(m_engine.tableName(),m_engine.columns(),&e))QMessageBox::critical(this,"SQLite",e);setStatus("База данных открыта");}
void MainWindow::processInput(){m_result=m_engine.process(m_input->toPlainText());if(!m_result.ok()){QMessageBox::critical(this,"Обработка",m_result.error);return;}showPreview();int bad=0;for(const auto& r:m_result.records)if(!r.valid())bad++;setStatus(QString("Обработано строк: %1 · ошибок: %2 · предупреждений: %3").arg(m_result.records.size()).arg(bad).arg(m_result.warnings.size()));}
void MainWindow::showPreview(){auto cols=m_engine.columns();m_preview->clear();m_preview->setColumnCount(cols.size());QStringList headers;for(const auto& c:cols)headers<<c.name;m_preview->setHorizontalHeaderLabels(headers);m_preview->setRowCount(m_result.records.size());for(int r=0;r<m_result.records.size();++r){const auto& rec=m_result.records[r];for(int c=0;c<cols.size();++c){auto* item=new QTableWidgetItem(rec.valid()?rec.values.value(cols[c].name).toString():"ОШИБКА: "+rec.error);m_preview->setItem(r,c,item);}}m_preview->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);}
void MainWindow::importTxt(){auto p=QFileDialog::getOpenFileName(this,"Импорт TXT",{},"Text files (*.txt);;All files (*.*)");if(p.isEmpty())return;QFile f(p);if(!f.open(QIODevice::ReadOnly)){QMessageBox::critical(this,"Импорт",f.errorString());return;}m_input->setPlainText(QString::fromUtf8(f.readAll()));processInput();}
void MainWindow::addRecords(){if(m_dbPath.isEmpty()){QMessageBox::information(this,"База","Сначала откройте или создайте SQLite-базу.");return;}QString e;if(!m_db.ensureTable(m_engine.tableName(),m_engine.columns(),&e)){QMessageBox::critical(this,"SQLite",e);return;}int added=0;for(const auto& r:m_result.records)if(r.valid()&&m_db.insert(m_engine.tableName(),r.values,&e))added++;if(!e.isEmpty())QMessageBox::warning(this,"Импорт",e);setStatus("Добавлено записей: "+QString::number(added));}
