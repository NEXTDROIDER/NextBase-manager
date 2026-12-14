#include "MainWindow.h"
#include <QApplication>
#include <QFileDialog>
#include <QMessageBox>
#include <QToolBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QFile>
#include <QStatusBar>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QTableView>
#include <QSqlQueryModel>
#include <QSqlQuery>
#include <QSqlError>
#include <QTableWidgetItem>
#include <QInputDialog>
#include <QRegularExpression>
MainWindow::MainWindow(QWidget* p):QMainWindow(p){buildUi();setWindowTitle("NextBase Manager");resize(1180,760);}
void MainWindow::buildUi(){
 setStyleSheet("QMainWindow,QWidget{background:#171b20;color:#e7edf2;font-family:'Segoe UI';font-size:10pt} QToolBar{background:#20262d;border:0;padding:8px;spacing:8px} QPushButton{background:#26343a;border:1px solid #34464a;border-radius:7px;padding:9px 14px} QPushButton:hover{background:#176b5c} QPlainTextEdit,QTableWidget,QTableView{background:#101419;border:1px solid #303a42;border-radius:8px;selection-background-color:#147d69} QHeaderView::section{background:#242d34;color:#c8d4d9;padding:7px;border:0} QLabel#heading{font-size:18pt;font-weight:600;color:#f4f7f8}");
 auto* bar=addToolBar("Main");bar->addAction("Открыть YAML",[this]{openYaml();});bar->addAction("База SQLite",[this]{openDatabase();});bar->addAction("Импорт TXT",[this]{importTxt();});bar->addAction("Конструктор схемы",[this]{editSchema();});bar->addAction("Обозреватель БД",[this]{exploreDatabase();});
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
void MainWindow::openYaml(){auto p=QFileDialog::getOpenFileName(this,"Открыть YAML",{},"YAML (*.yml *.yaml)");if(p.isEmpty())return;QString e;if(!m_engine.loadFile(p,&e)){QMessageBox::critical(this,"Ошибка YAML",e);return;}m_yamlPath=p;m_configLabel->setText("Конфигурация: "+p);setStatus("YAML загружен · столбцов: "+QString::number(m_engine.columns().size()));}
void MainWindow::openDatabase(){auto p=QFileDialog::getSaveFileName(this,"Открыть или создать SQLite",{},"SQLite (*.db *.sqlite)");if(p.isEmpty())return;QString e;if(!m_db.open(p,&e)){QMessageBox::critical(this,"SQLite",e);return;}m_dbPath=p;m_dbLabel->setText("База: "+p);if(!m_engine.columns().isEmpty()&&!m_db.ensureTable(m_engine.tableName(),m_engine.columns(),&e))QMessageBox::critical(this,"SQLite",e);setStatus("База данных открыта");}
void MainWindow::processInput(){m_result=m_engine.process(m_input->toPlainText());if(!m_result.ok()){QMessageBox::critical(this,"Обработка",m_result.error);return;}showPreview();int bad=0;for(const auto& r:m_result.records)if(!r.valid())bad++;setStatus(QString("Обработано строк: %1 · ошибок: %2 · предупреждений: %3").arg(m_result.records.size()).arg(bad).arg(m_result.warnings.size()));}
void MainWindow::showPreview(){auto cols=m_engine.columns();m_preview->clear();m_preview->setColumnCount(cols.size());QStringList headers;for(const auto& c:cols)headers<<c.name;m_preview->setHorizontalHeaderLabels(headers);m_preview->setRowCount(m_result.records.size());for(int r=0;r<m_result.records.size();++r){const auto& rec=m_result.records[r];for(int c=0;c<cols.size();++c){auto* item=new QTableWidgetItem(rec.valid()?rec.values.value(cols[c].name).toString():"ОШИБКА: "+rec.error);m_preview->setItem(r,c,item);}}m_preview->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);}
void MainWindow::importTxt(){auto p=QFileDialog::getOpenFileName(this,"Импорт TXT",{},"Text files (*.txt);;All files (*.*)");if(p.isEmpty())return;QFile f(p);if(!f.open(QIODevice::ReadOnly)){QMessageBox::critical(this,"Импорт",f.errorString());return;}QString data=QString::fromUtf8(f.readAll());if(!data.isEmpty()&&data.front()==QChar(0xFEFF))data.remove(0,1);m_input->setPlainText(data);processInput();}
void MainWindow::addRecords(){if(m_dbPath.isEmpty()){QMessageBox::information(this,"База","Сначала откройте или создайте SQLite-базу.");return;}if(m_result.records.isEmpty()){QMessageBox::information(this,"Импорт","Сначала обработайте входные данные.");return;}QString e;if(!m_db.ensureTable(m_engine.tableName(),m_engine.columns(),&e)){QMessageBox::critical(this,"SQLite",e);return;}int added=0;for(const auto& r:m_result.records)if(r.valid()){if(m_db.insert(m_engine.tableName(),r.values,&e))added++;else QMessageBox::warning(this,"SQLite",e);}setStatus("Добавлено записей: "+QString::number(added));}
void MainWindow::editSchema(){
 QDialog dlg(this);dlg.setWindowTitle("Конструктор структуры YAML");dlg.resize(900,500);auto* layout=new QVBoxLayout(&dlg);auto* name=new QLineEdit(m_engine.tableName());layout->addWidget(new QLabel("Имя таблицы SQLite"));layout->addWidget(name);
 auto* grid=new QTableWidget(0,7);grid->setHorizontalHeaderLabels({"Имя","Источник","Тип","Обязательное","Уникальное","По умолчанию","Преобразование"});grid->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);layout->addWidget(grid);
 auto fill=[&](int row,const nb::Column& c){grid->insertRow(row);grid->setItem(row,0,new QTableWidgetItem(c.name));grid->setItem(row,1,new QTableWidgetItem(c.source));grid->setItem(row,2,new QTableWidgetItem(c.type));auto* req=new QTableWidgetItem;req->setFlags(Qt::ItemIsUserCheckable|Qt::ItemIsEnabled);req->setCheckState(c.required?Qt::Checked:Qt::Unchecked);grid->setItem(row,3,req);auto* uq=new QTableWidgetItem;uq->setFlags(Qt::ItemIsUserCheckable|Qt::ItemIsEnabled);uq->setCheckState(c.unique?Qt::Checked:Qt::Unchecked);grid->setItem(row,4,uq);grid->setItem(row,5,new QTableWidgetItem(c.defaultValue));grid->setItem(row,6,new QTableWidgetItem(c.transform));};
 for(const auto& c:m_engine.columns())fill(grid->rowCount(),c);
 auto* controls=new QHBoxLayout;auto* plus=new QPushButton("Добавить столбец");auto* minus=new QPushButton("Удалить выбранный");controls->addWidget(plus);controls->addWidget(minus);layout->addLayout(controls);
 connect(plus,&QPushButton::clicked,&dlg,[&]{nb::Column c;c.name="new_field";c.source=c.name;fill(grid->rowCount(),c);});connect(minus,&QPushButton::clicked,&dlg,[&]{if(grid->currentRow()>=0)grid->removeRow(grid->currentRow());});
 auto* buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);layout->addWidget(buttons);connect(buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);connect(buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
 if(dlg.exec()!=QDialog::Accepted)return;
 QVector<nb::Column> cols;const QRegularExpression ident("^[A-Za-z_][A-Za-z0-9_]{0,62}$");const QStringList types{"Text","Integer","Real","Boolean","Date","DateTime","JSON"};
 for(int r=0;r<grid->rowCount();++r){nb::Column c;auto cell=[&](int col){auto* it=grid->item(r,col);return it?it->text().trimmed():QString();};c.name=cell(0);c.source=cell(1);c.type=cell(2);c.required=grid->item(r,3)->checkState()==Qt::Checked;c.unique=grid->item(r,4)->checkState()==Qt::Checked;c.defaultValue=cell(5);c.transform=cell(6);if(c.name.isEmpty())continue;if(!ident.match(c.name).hasMatch()||!types.contains(c.type)||(!c.transform.isEmpty()&&c.transform!="uppercase"&&c.transform!="lowercase")){QMessageBox::warning(this,"Схема","Проверьте имя, тип и трансформацию столбца "+c.name);return;}if(!ident.match(c.source).hasMatch()){QMessageBox::warning(this,"Схема","Недопустимое имя источника: "+c.source);return;}for(const auto& old:cols)if(old.name.compare(c.name,Qt::CaseInsensitive)==0){QMessageBox::warning(this,"Схема","Повтор имени столбца: "+c.name);return;}cols.push_back(c);}
 if(!ident.match(name->text().trimmed()).hasMatch()||cols.isEmpty()){QMessageBox::warning(this,"Схема","Укажите корректное имя таблицы и хотя бы один столбец.");return;}
 m_engine.setSchema(name->text().trimmed(),cols);QString path=m_yamlPath;if(path.isEmpty())path=QFileDialog::getSaveFileName(this,"Сохранить YAML",{},"YAML (*.yml *.yaml)");if(path.isEmpty())return;QString e;if(!m_engine.saveFile(path,&e)){QMessageBox::critical(this,"YAML",e);return;}m_yamlPath=path;m_configLabel->setText("Конфигурация: "+path);if(!m_dbPath.isEmpty()&&!m_db.ensureTable(m_engine.tableName(),m_engine.columns(),&e))QMessageBox::warning(this,"SQLite",e);setStatus("Структура YAML сохранена");
}
void MainWindow::exploreDatabase(){
 if(m_dbPath.isEmpty()){QMessageBox::information(this,"Database Explorer","Сначала откройте SQLite-базу.");return;}
 QDialog dlg(this);dlg.setWindowTitle("Database Explorer · "+m_dbPath);dlg.resize(900,600);auto* layout=new QVBoxLayout(&dlg);auto* tableName=new QLineEdit(m_engine.tableName());layout->addWidget(new QLabel("Таблица"));layout->addWidget(tableName);auto* view=new QTableView;auto* model=new QSqlQueryModel(&dlg);layout->addWidget(view);auto* refreshButton=new QPushButton("Обновить");layout->addWidget(refreshButton);
 auto refresh=[&]{if(!QRegularExpression("^[A-Za-z_][A-Za-z0-9_]{0,62}$").match(tableName->text()).hasMatch()){QMessageBox::warning(&dlg,"Таблица","Недопустимое имя таблицы.");return;}model->setQuery("SELECT * FROM \""+tableName->text()+"\" LIMIT 500",m_db.connection());if(model->lastError().isValid())QMessageBox::warning(&dlg,"SQLite",model->lastError().text());view->setModel(model);view->resizeColumnsToContents();};connect(refreshButton,&QPushButton::clicked,&dlg,refresh);refresh();
 auto* close=new QDialogButtonBox(QDialogButtonBox::Close);layout->addWidget(close);connect(close,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);dlg.exec();
}
