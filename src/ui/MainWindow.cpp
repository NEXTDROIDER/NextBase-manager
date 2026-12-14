#include "MainWindow.h"
#include "data/DataExchange.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFileInfo>
#include <xlsxdocument.h>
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
#include <QSqlTableModel>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QSortFilterProxyModel>
#include <QTableWidgetItem>
#include <QInputDialog>
#include <QRegularExpression>
#include <QItemSelectionModel>
#include <QFileInfo>
#include <algorithm>
#include <functional>
MainWindow::MainWindow(QWidget* p):QMainWindow(p){buildUi();setWindowTitle("NextBase Manager");resize(1180,760);}
void MainWindow::buildUi(){
 setStyleSheet("QMainWindow,QWidget{background:#171b20;color:#e7edf2;font-family:'Segoe UI';font-size:10pt} QToolBar{background:#20262d;border:0;padding:8px;spacing:8px} QPushButton{background:#26343a;border:1px solid #34464a;border-radius:7px;padding:9px 14px} QPushButton:hover{background:#176b5c} QPlainTextEdit,QTableWidget,QTableView,QLineEdit,QComboBox{background:#101419;border:1px solid #303a42;border-radius:8px;padding:6px;selection-background-color:#147d69} QHeaderView::section{background:#242d34;color:#c8d4d9;padding:7px;border:0} QLabel#heading{font-size:18pt;font-weight:600;color:#f4f7f8}");
 auto* bar=addToolBar("Main");bar->addAction("Открыть YAML",[this]{openYaml();});bar->addAction("База SQLite",[this]{openDatabase();});bar->addAction("Импорт TXT",[this]{importTxt();});bar->addAction("Импорт данных…",[this]{importData();});bar->addAction("Конструктор схемы",[this]{editSchema();});bar->addAction("Обозреватель БД",[this]{exploreDatabase();});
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
void MainWindow::importTxt(){auto p=QFileDialog::getOpenFileName(this,"Импорт TXT",{},"Text files (*.txt);;All files (*.*)");if(p.isEmpty())return;QFile f(p);if(!f.open(QIODevice::ReadOnly)){QMessageBox::critical(this,"Импорт",f.errorString());return;}QString fileText=QString::fromUtf8(f.readAll());if(!fileText.isEmpty()&&fileText.front()==QChar(0xFEFF))fileText.remove(0,1);m_input->setPlainText(fileText);processInput();}
void MainWindow::addRecords(){if(m_dbPath.isEmpty()){QMessageBox::information(this,"База","Сначала откройте или создайте SQLite-базу.");return;}if(m_result.records.isEmpty()){QMessageBox::information(this,"Импорт","Сначала обработайте входные данные.");return;}QString e;if(!m_db.ensureTable(m_engine.tableName(),m_engine.columns(),&e)){QMessageBox::critical(this,"SQLite",e);return;}int added=0;for(const auto& r:m_result.records)if(r.valid()){if(m_db.insert(m_engine.tableName(),r.values,&e))added++;else QMessageBox::warning(this,"SQLite",e);}setStatus("Добавлено записей: "+QString::number(added));}

void MainWindow::importData(){
 if(m_dbPath.isEmpty()){QMessageBox::information(this,"Импорт","Сначала открой или создай SQLite-базу.");return;}
 if(m_engine.columns().isEmpty()){QMessageBox::information(this,"Импорт","Сначала загрузи YAML-схему.");return;}
 const QString path=QFileDialog::getOpenFileName(this,"Импорт данных",{},"Поддерживаемые файлы (*.csv *.json *.txt *.xlsx);;CSV (*.csv);;JSON (*.json);;TXT (*.txt);;Excel (*.xlsx)");
 if(path.isEmpty())return;
 QString error;QString sheet;
 if(QFileInfo(path).suffix().compare("xlsx",Qt::CaseInsensitive)==0){
  QXlsx::Document book(path);const QStringList sheets=book.sheetNames();
  if(sheets.isEmpty()){QMessageBox::critical(this,"Excel","В книге нет листов или файл повреждён.");return;}
  bool ok=false;sheet=QInputDialog::getItem(this,"Лист Excel","Выбери лист:",sheets,0,false,&ok);if(!ok)return;
 }
 auto importedData=nb::DataExchange::readFile(path,sheet,{},&error);
 if(!error.isEmpty()){QMessageBox::critical(this,"Импорт",error);return;}
 if(importedData.headers.isEmpty()||importedData.rows.isEmpty()){QMessageBox::information(this,"Импорт","В файле нет строк с данными.");return;}
 QDialog dlg(this);dlg.setWindowTitle("Предпросмотр импорта · "+QFileInfo(path).fileName());dlg.resize(1050,650);
 auto* root=new QVBoxLayout(&dlg);root->addWidget(new QLabel(QString("Найдено строк: %1 · столбцов: %2").arg(importedData.rows.size()).arg(importedData.headers.size())));
 auto* mapping=new QTableWidget(m_engine.columns().size(),2);mapping->setHorizontalHeaderLabels({"Поле базы","Столбец файла"});mapping->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
 QVector<QComboBox*> combos;
 for(int i=0;i<m_engine.columns().size();++i){
  const auto& col=m_engine.columns()[i];mapping->setItem(i,0,new QTableWidgetItem(col.name));
  auto* combo=new QComboBox;combo->addItem("— не импортировать —",-1);
  for(int j=0;j<importedData.headers.size();++j)combo->addItem(importedData.headers[j],j);
  int found=-1;for(int j=0;j<importedData.headers.size();++j)if(importedData.headers[j].compare(col.source,Qt::CaseInsensitive)==0||importedData.headers[j].compare(col.name,Qt::CaseInsensitive)==0){found=j;break;}
  combo->setCurrentIndex(found<0?0:found+1);mapping->setCellWidget(i,1,combo);combos.push_back(combo);
 }
 root->addWidget(new QLabel("Сопоставление полей"));root->addWidget(mapping);
 auto* preview=new QTableWidget(qMin(100,importedData.rows.size()),importedData.headers.size());preview->setHorizontalHeaderLabels(importedData.headers);
 for(int r=0;r<preview->rowCount();++r)for(int col=0;col<importedData.headers.size();++col){const QString v=col<importedData.rows[r].size()?importedData.rows[r][col]:QString();preview->setItem(r,col,new QTableWidgetItem(v));}
 preview->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);preview->setAlternatingRowColors(true);
 root->addWidget(new QLabel("Первые 100 строк исходного файла"));root->addWidget(preview,1);
 auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);buttons->button(QDialogButtonBox::Ok)->setText("Импортировать");root->addWidget(buttons);
 connect(buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);connect(buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
 if(dlg.exec()!=QDialog::Accepted)return;
 if(!m_db.ensureTable(m_engine.tableName(),m_engine.columns(),&error)){QMessageBox::critical(this,"SQLite",error);return;}
 int inserted=0,skipped=0;QStringList problems;
 for(int r=0;r<importedData.rows.size();++r){
  QVariantMap values;bool valid=true;
  for(int i=0;i<m_engine.columns().size();++i){
   const int source=combos[i]->currentData().toInt();const auto& col=m_engine.columns()[i];
   QString value=(source>=0&&source<importedData.rows[r].size())?importedData.rows[r][source]:QString();
   if(source<0||value.isEmpty()){if(col.required&&col.defaultValue.isEmpty()){valid=false;break;}if(source<0)continue;if(value.isEmpty()&&!col.defaultValue.isEmpty())value=col.defaultValue;}
   if(col.transform=="uppercase")value=value.toUpper();else if(col.transform=="lowercase")value=value.toLower();
   QVariant v=value;
   if(col.type=="Integer"){bool ok=false;auto n=value.toLongLong(&ok);if(!ok){valid=false;break;}v=n;}
   else if(col.type=="Real"){bool ok=false;auto n=value.toDouble(&ok);if(!ok){valid=false;break;}v=n;}
   else if(col.type=="Boolean"){const QString b=value.trimmed().toLower();if(b=="true"||b=="1"||b=="yes"||b=="да")v=1;else if(b=="false"||b=="0"||b=="no"||b=="нет")v=0;else{valid=false;break;}}
   values.insert(col.name,v);
  }
  if(!valid){++skipped;if(problems.size()<5)problems<<QString("Строка %1: не удалось проверить обязательные поля или типы.").arg(r+2);continue;}
  if(m_db.insert(m_engine.tableName(),values,&error))++inserted;else{++skipped;if(problems.size()<5)problems<<QString("Строка %1: %2").arg(r+2).arg(error);}
 }
 QString message=QString("Импорт завершён.\nДобавлено: %1\nПропущено: %2").arg(inserted).arg(skipped);
 if(!problems.isEmpty())message+="\n\nПримеры ошибок:\n"+problems.join("\n");
 QMessageBox::information(this,"Импорт",message);setStatus(QString("Импортировано %1 · пропущено %2").arg(inserted).arg(skipped));
}

void MainWindow::editSchema(){
 QDialog dlg(this);dlg.setWindowTitle("Конструктор структуры YAML");dlg.resize(900,500);auto* layout=new QVBoxLayout(&dlg);auto* name=new QLineEdit(m_engine.tableName());layout->addWidget(new QLabel("Имя таблицы SQLite"));layout->addWidget(name);
 auto* grid=new QTableWidget(0,7);grid->setHorizontalHeaderLabels({"Имя","Источник","Тип","Обязательное","Уникальное","По умолчанию","Преобразование"});grid->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);layout->addWidget(grid);
 auto fill=[&](int row,const nb::Column& c){grid->insertRow(row);grid->setItem(row,0,new QTableWidgetItem(c.name));grid->setItem(row,1,new QTableWidgetItem(c.source));grid->setItem(row,2,new QTableWidgetItem(c.type));auto* req=new QTableWidgetItem;req->setFlags(Qt::ItemIsUserCheckable|Qt::ItemIsEnabled);req->setCheckState(c.required?Qt::Checked:Qt::Unchecked);grid->setItem(row,3,req);auto* uq=new QTableWidgetItem;uq->setFlags(Qt::ItemIsUserCheckable|Qt::ItemIsEnabled);uq->setCheckState(c.unique?Qt::Checked:Qt::Unchecked);grid->setItem(row,4,uq);grid->setItem(row,5,new QTableWidgetItem(c.defaultValue));grid->setItem(row,6,new QTableWidgetItem(c.transform));};
 for(const auto& c:m_engine.columns())fill(grid->rowCount(),c);
 auto* controls=new QHBoxLayout;auto* plus=new QPushButton("Добавить столбец");auto* minus=new QPushButton("Удалить выбранный");controls->addWidget(plus);controls->addWidget(minus);layout->addLayout(controls);
 connect(plus,&QPushButton::clicked,&dlg,[&]{nb::Column c;int n=grid->rowCount()+1;c.name="field_"+QString::number(n);c.source=c.name;c.type="Text";fill(grid->rowCount(),c);});connect(minus,&QPushButton::clicked,&dlg,[&]{if(grid->currentRow()>=0)grid->removeRow(grid->currentRow());});
 auto* buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);layout->addWidget(buttons);connect(buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);connect(buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
 if(dlg.exec()!=QDialog::Accepted)return;
 QVector<nb::Column> cols;const QRegularExpression ident("^[A-Za-z_][A-Za-z0-9_]{0,62}$");const QStringList types{"Text","Integer","Real","Boolean","Date","DateTime","JSON"};
 for(int r=0;r<grid->rowCount();++r){nb::Column c;auto cell=[&](int col){auto* it=grid->item(r,col);return it?it->text().trimmed():QString();};c.name=cell(0);c.source=cell(1);c.type=cell(2);c.required=grid->item(r,3)->checkState()==Qt::Checked;c.unique=grid->item(r,4)->checkState()==Qt::Checked;c.defaultValue=cell(5);c.transform=cell(6);if(c.name.isEmpty())continue;if(!ident.match(c.name).hasMatch()||!types.contains(c.type)||(!c.transform.isEmpty()&&c.transform!="uppercase"&&c.transform!="lowercase")){QMessageBox::warning(this,"Схема","Проверьте имя, тип и трансформацию столбца "+c.name);return;}if(!ident.match(c.source).hasMatch()){QMessageBox::warning(this,"Схема","Недопустимое имя источника: "+c.source);return;}for(const auto& old:cols)if(old.name.compare(c.name,Qt::CaseInsensitive)==0){QMessageBox::warning(this,"Схема","Повтор имени столбца: "+c.name);return;}cols.push_back(c);}
 if(!ident.match(name->text().trimmed()).hasMatch()||cols.isEmpty()){QMessageBox::warning(this,"Схема","Укажите корректное имя таблицы и хотя бы один столбец.");return;}
 m_engine.setSchema(name->text().trimmed(),cols);QString path=m_yamlPath;if(path.isEmpty())path=QFileDialog::getSaveFileName(this,"Сохранить YAML",{},"YAML (*.yml *.yaml)");if(path.isEmpty())return;QString e;if(!m_engine.saveFile(path,&e)){QMessageBox::critical(this,"YAML",e);return;}m_yamlPath=path;m_configLabel->setText("Конфигурация: "+path);if(!m_dbPath.isEmpty()&&!m_db.ensureTable(m_engine.tableName(),m_engine.columns(),&e))QMessageBox::warning(this,"SQLite",e);setStatus("Структура YAML сохранена");
}
void MainWindow::exploreDatabase(){
 if(m_dbPath.isEmpty()){QMessageBox::information(this,"Database Explorer","Сначала откройте SQLite-базу.");return;}
 QDialog dlg(this);dlg.setWindowTitle("Database Explorer 2.0 · "+QFileInfo(m_dbPath).fileName());dlg.resize(1180,720);
 auto* root=new QVBoxLayout(&dlg);
 auto* top=new QHBoxLayout;auto* tableBox=new QComboBox;tableBox->setMinimumWidth(190);auto* search=new QLineEdit;search->setPlaceholderText("Поиск по всем столбцам…");search->setClearButtonEnabled(true);top->addWidget(new QLabel("Таблица"));top->addWidget(tableBox);top->addWidget(search,1);root->addLayout(top);
 auto* view=new QTableView;view->setAlternatingRowColors(true);view->setSelectionBehavior(QAbstractItemView::SelectRows);view->setSelectionMode(QAbstractItemView::ExtendedSelection);view->setSortingEnabled(true);view->setEditTriggers(QAbstractItemView::DoubleClicked|QAbstractItemView::EditKeyPressed|QAbstractItemView::AnyKeyPressed);view->horizontalHeader()->setStretchLastSection(true);view->verticalHeader()->setDefaultSectionSize(30);root->addWidget(view,1);
 auto* actions=new QHBoxLayout;auto* add=new QPushButton("＋ Добавить строку");auto* remove=new QPushButton("Удалить выбранные");auto* save=new QPushButton("Сохранить изменения");auto* undo=new QPushButton("Отменить");auto* refresh=new QPushButton("Обновить");auto* backup=new QPushButton("Backup");auto* restore=new QPushButton("Restore");auto* exportSelected=new QPushButton("Экспорт выбранных");for(auto* b:{add,remove,save,undo,refresh,backup,restore,exportSelected})actions->addWidget(b);root->addLayout(actions);
 auto* status=new QLabel("Готово");root->addWidget(status);
 auto* model=new QSqlTableModel(&dlg,m_db.connection());model->setEditStrategy(QSqlTableModel::OnManualSubmit);
 auto* proxy=new QSortFilterProxyModel(&dlg);proxy->setSourceModel(model);proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);proxy->setFilterKeyColumn(-1);proxy->setSortCaseSensitivity(Qt::CaseInsensitive);view->setModel(proxy);
 auto refreshTables=[&](){QString e;const QString keep=tableBox->currentText();tableBox->blockSignals(true);tableBox->clear();tableBox->addItems(m_db.tables(&e));int idx=tableBox->findText(keep);if(idx>=0)tableBox->setCurrentIndex(idx);else if(tableBox->count())tableBox->setCurrentIndex(0);tableBox->blockSignals(false);if(!e.isEmpty())status->setText("Ошибка: "+e);};
 auto loadTable=[&](){const QString table=tableBox->currentText();if(table.isEmpty())return;model->clear();model->setTable(table);model->setSort(-1,Qt::AscendingOrder);model->select();if(model->lastError().isValid()){status->setText("Ошибка SQLite: "+model->lastError().text());return;}for(int c=0;c<model->columnCount();++c){const QString field=model->headerData(c,Qt::Horizontal).toString();model->setHeaderData(c,Qt::Horizontal,field);}view->resizeColumnsToContents();status->setText(QString("%1 · %2 записей · %3 столбцов").arg(table).arg(model->rowCount()).arg(model->columnCount()));};
 refreshTables();loadTable();
 connect(tableBox,&QComboBox::currentTextChanged,&dlg,[&](const QString&){loadTable();});
 connect(search,&QLineEdit::textChanged,proxy,&QSortFilterProxyModel::setFilterFixedString);
 connect(add,&QPushButton::clicked,&dlg,[&](){if(tableBox->currentText().isEmpty())return;const int row=model->rowCount();if(!model->insertRow(row)){QMessageBox::warning(&dlg,"Добавление",model->lastError().text());return;}const QModelIndex idx=proxy->mapFromSource(model->index(row,0));if(idx.isValid()){view->setCurrentIndex(idx);view->edit(idx);}status->setText("Новая строка добавлена. Заполни поля и нажми «Сохранить изменения».");});
 connect(remove,&QPushButton::clicked,&dlg,[&](){auto selected=view->selectionModel()->selectedRows();if(selected.isEmpty()){QMessageBox::information(&dlg,"Удаление","Сначала выбери строки.");return;}if(QMessageBox::question(&dlg,"Удаление",QString("Удалить выбранные строки (%1)?").arg(selected.size()))!=QMessageBox::Yes)return;QVector<int> rows;for(const auto& idx:selected)rows.push_back(proxy->mapToSource(idx).row());std::sort(rows.begin(),rows.end(),std::greater<int>());for(int row:rows)model->removeRow(row);status->setText(QString("Помечено к удалению строк: %1. Нажми «Сохранить изменения».").arg(rows.size()));});
 connect(save,&QPushButton::clicked,&dlg,[&](){if(model->submitAll()){model->select();status->setText(QString("Изменения сохранены · %1 записей").arg(model->rowCount()));}else{QMessageBox::critical(&dlg,"SQLite",model->lastError().text());}});
 connect(undo,&QPushButton::clicked,&dlg,[&](){model->revertAll();model->select();status->setText("Несохранённые изменения отменены.");});
 connect(refresh,&QPushButton::clicked,&dlg,[&](){model->select();view->resizeColumnsToContents();status->setText(QString("Обновлено · %1 записей").arg(model->rowCount()));});
 connect(backup,&QPushButton::clicked,&dlg,[&](){const QString p=QFileDialog::getSaveFileName(&dlg,"Сохранить резервную копию",QFileInfo(m_dbPath).completeBaseName()+"_backup.sqlite","SQLite (*.sqlite *.db)");if(p.isEmpty())return;if(!model->submitAll()){QMessageBox::critical(&dlg,"Backup",model->lastError().text());return;}QString e;if(!m_db.backup(p,&e))QMessageBox::critical(&dlg,"Backup",e);else status->setText("Резервная копия создана: "+p);});
 
 connect(exportSelected,&QPushButton::clicked,&dlg,[&](){
  const auto selected=view->selectionModel()->selectedRows();
  if(selected.isEmpty()){QMessageBox::information(&dlg,"Экспорт","Выбери одну или несколько строк в таблице.");return;}
  const QString path=QFileDialog::getSaveFileName(&dlg,"Экспорт выбранных записей",tableBox->currentText()+".csv","CSV (*.csv);;JSON (*.json);;TXT (*.txt);;Excel (*.xlsx)");
  if(path.isEmpty())return;
  QStringList headers;for(int col=0;col<model->columnCount();++col)headers<<model->headerData(col,Qt::Horizontal).toString();
  QVector<QStringList> rows;for(const auto& proxyIndex:selected){const int row=proxyIndex.row();QStringList values;for(int col=0;col<proxy->columnCount();++col)values<<proxy->data(proxy->index(row,col)).toString();rows.push_back(values);}
  QString e;if(!nb::DataExchange::writeFile(path,headers,rows,&e)){QMessageBox::critical(&dlg,"Экспорт",e);return;}
  status->setText(QString("Экспортировано выбранных записей: %1").arg(rows.size()));
 });

 connect(restore,&QPushButton::clicked,&dlg,[&](){const QString p=QFileDialog::getOpenFileName(&dlg,"Выбрать резервную копию",{},"SQLite (*.sqlite *.db)");if(p.isEmpty())return;if(QMessageBox::warning(&dlg,"Восстановление","Текущая база будет заменена содержимым выбранной копии. Продолжить?",QMessageBox::Yes|QMessageBox::No)!=QMessageBox::Yes)return;model->revertAll();model->clear();QString e;if(!m_db.restore(p,&e)){QMessageBox::critical(&dlg,"Restore",e);model->select();return;}refreshTables();loadTable();status->setText("База восстановлена из: "+p);});
 auto* close=new QDialogButtonBox(QDialogButtonBox::Close);root->addWidget(close);connect(close,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
 dlg.exec();model->revertAll();
}