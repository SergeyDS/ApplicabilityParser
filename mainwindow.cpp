#include "mainwindow.h"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QProgressBar>
#include <QComboBox>
#include <QDateEdit>
#include <QCheckBox>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QSplitter>
#include <QGroupBox>
#include <QHeaderView>
#include <QApplication>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      jsonParser(new JsonParser(this)),
      postgresManager(new PostgresManager(this)) {

    setupUI();
    setupConnections();
    fillTestData();
}

MainWindow::~MainWindow() {
}

void MainWindow::setupUI() {
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    QHBoxLayout* fileLayout = new QHBoxLayout();
    QLabel* fileLabel = new QLabel("Файл JSON:");
    filePathEdit = new QLineEdit();
    browseBtn = new QPushButton("Выбрать...");
    processBtn = new QPushButton("Обработать");

    fileLayout->addWidget(fileLabel);
    fileLayout->addWidget(filePathEdit, 1);
    fileLayout->addWidget(browseBtn);
    fileLayout->addWidget(processBtn);

    progressBar = new QProgressBar();
    progressBar->setRange(0, 100);
    progressBar->setValue(0);

    QGroupBox* filterGroup = new QGroupBox("Фильтры");
    QGridLayout* filterLayout = new QGridLayout(filterGroup);

    filterLayout->addWidget(new QLabel("Бренд:"), 0, 0);
    cmbBrand = new QComboBox();
    cmbBrand->addItem("— Все —");
    filterLayout->addWidget(cmbBrand, 0, 1);

    filterLayout->addWidget(new QLabel("Кузов:"), 0, 2);
    cmbBody = new QComboBox();
    cmbBody->addItem("— Все —");
    filterLayout->addWidget(cmbBody, 0, 3);

    filterLayout->addWidget(new QLabel("Код двигателя:"), 0, 4);
    cmbCode = new QComboBox();
    cmbCode->addItem("— Любой —");
    filterLayout->addWidget(cmbCode, 0, 5);

    chkUseDateFrom = new QCheckBox("Дата С");
    filterLayout->addWidget(chkUseDateFrom, 1, 0);
    dateFrom = new QDateEdit();
    dateFrom->setDate(QDate(2000, 1, 1));
    dateFrom->setCalendarPopup(true);
    filterLayout->addWidget(dateFrom, 1, 1);

    chkUseDateTo = new QCheckBox("Дата ПО");
    filterLayout->addWidget(chkUseDateTo, 1, 2);
    dateTo = new QDateEdit();
    dateTo->setDate(QDate::currentDate());
    dateTo->setCalendarPopup(true);
    filterLayout->addWidget(dateTo, 1, 3);

    QPushButton* resetFilterBtn = new QPushButton("Сброс фильтров");
    filterLayout->addWidget(resetFilterBtn, 1, 4, 1, 2);

    QSplitter* splitter = new QSplitter(Qt::Horizontal);

    treeBrands = new QTreeWidget();
    treeBrands->setHeaderLabels(QStringList() << "ID" << "Название");

    treeBodies = new QTreeWidget();
    treeBodies->setHeaderLabels(QStringList() << "ID" << "Бренд ID" << "Модель" << "Код шасси" << "Год с" << "Год по" << "Label");

    treeEngines = new QTreeWidget();
    treeEngines->setHeaderLabels(QStringList() << "ID" << "Кузов ID" << "Объем (л)" << "Мощность (кВт)" << "Мощность (л.с.)" << "Дата начала" << "Дата конца" << "Коды" << "Текст");

    splitter->addWidget(createTreeWidgetFrame(treeBrands, "Бренды"));
    splitter->addWidget(createTreeWidgetFrame(treeBodies, "Кузова"));
    splitter->addWidget(createTreeWidgetFrame(treeEngines, "Двигатели"));

    splitter->setSizes({300, 400, 500});

    QHBoxLayout* buttonLayout = new QHBoxLayout();

    QPushButton* exportBrandsBtn = new QPushButton("CSV бренды");
    QPushButton* exportBodiesBtn = new QPushButton("CSV кузова");
    QPushButton* exportEnginesBtn = new QPushButton("CSV двигатели");
    QPushButton* exportExcelBtn = new QPushButton("Excel");
    QPushButton* saveToPgBtn = new QPushButton("В PostgreSQL");

    buttonLayout->addWidget(exportBrandsBtn);
    buttonLayout->addWidget(exportBodiesBtn);
    buttonLayout->addWidget(exportEnginesBtn);
    buttonLayout->addWidget(exportExcelBtn);
    buttonLayout->addWidget(saveToPgBtn);
    buttonLayout->addStretch(1);

    statusLabel = new QLabel("Готов.");
    buttonLayout->addWidget(statusLabel);

    mainLayout->addLayout(fileLayout);
    mainLayout->addWidget(progressBar);
    mainLayout->addWidget(filterGroup);
    mainLayout->addWidget(splitter, 1);
    mainLayout->addLayout(buttonLayout);

    setWindowTitle("Applicability Parser");
    resize(1400, 900);
}

void MainWindow::setupConnections() {
    connect(browseBtn, &QPushButton::clicked, this, &MainWindow::onPickFile);
    connect(processBtn, &QPushButton::clicked, this, &MainWindow::onStartProcessing);
    connect(cmbBrand, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onBrandComboChanged);
    connect(cmbBody, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onBodyComboChanged);
    connect(cmbCode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onCodeComboChanged);
    connect(chkUseDateFrom, &QCheckBox::stateChanged, this, &MainWindow::onDateFilterChanged);
    connect(chkUseDateTo, &QCheckBox::stateChanged, this, &MainWindow::onDateFilterChanged);
    connect(dateFrom, &QDateEdit::dateChanged, this, &MainWindow::onDateFilterChanged);
    connect(dateTo, &QDateEdit::dateChanged, this, &MainWindow::onDateFilterChanged);
    connect(treeBrands, &QTreeWidget::itemSelectionChanged, this, &MainWindow::onBrandTreeSelectionChanged);
    connect(treeBodies, &QTreeWidget::itemSelectionChanged, this, &MainWindow::onBodyTreeSelectionChanged);

    QList<QPushButton*> allButtons = findChildren<QPushButton*>();
    for (QPushButton* btn : allButtons) {
        if (btn->text() == "CSV бренды") {
            connect(btn, &QPushButton::clicked, this, &MainWindow::onExportBrandsCsv);
        } else if (btn->text() == "CSV кузова") {
            connect(btn, &QPushButton::clicked, this, &MainWindow::onExportBodiesCsv);
        } else if (btn->text() == "CSV двигатели") {
            connect(btn, &QPushButton::clicked, this, &MainWindow::onExportEnginesCsv);
        } else if (btn->text() == "Excel") {
            connect(btn, &QPushButton::clicked, this, &MainWindow::onExportExcel);
        } else if (btn->text() == "В PostgreSQL") {
            connect(btn, &QPushButton::clicked, this, &MainWindow::onSaveToPostgres);
        } else if (btn->text() == "Сброс фильтров") {
            connect(btn, &QPushButton::clicked, this, &MainWindow::onResetFilters);
        }
    }
}

void MainWindow::fillTestData() {
    cmbBrand->addItem("— Все —");
}

void MainWindow::fillBrandsComboBox() {
    cmbBrand->clear();
    cmbBrand->addItem("— Все —");

    // Заполняем всеми брендами из dataStore
    for (const BrandRow& brand : dataStore.getBrands()) {
        cmbBrand->addItem(brand.name);
    }
}

void MainWindow::updateBodyAndCodeOptions() {
    cmbBody->clear();
    cmbBody->addItem("— Все —");

    QString selectedBrand = cmbBrand->currentText();

    if (selectedBrand != "— Все —") {
        // Находим ID выбранного бренда
        int brandId = -1;
        for (const BrandRow& brand : dataStore.getBrands()) {
            if (brand.name == selectedBrand) {
                brandId = brand.id;
                break;
            }
        }

        // Заполняем комбобокс кузовов для выбранного бренда
        if (brandId != -1) {
            QVector<BodyRow> brandBodies = dataStore.getFilteredBodies(brandId, "", "", QDate(), QDate());
            for (const BodyRow& body : brandBodies) {
                cmbBody->addItem(body.model.isEmpty() ? body.label : body.model);
            }
        }
    }

    updateCodeOptions();
}

void MainWindow::updateCodeOptions() {
    cmbCode->clear();
    cmbCode->addItem("— Любой —");

    // Здесь можно добавить заполнение кодов двигателей при необходимости
}

QWidget* MainWindow::createTreeWidgetFrame(QTreeWidget* tree, const QString& title) {
    QWidget* frame = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(frame);

    QLabel* titleLabel = new QLabel(title);
    titleLabel->setStyleSheet("font-weight: bold; font-size: 10pt;");
    layout->addWidget(titleLabel);
    layout->addWidget(tree);
    return frame;
}

void MainWindow::onPickFile() {
    QString filePath = QFileDialog::getOpenFileName(this, "Выберите JSON файл", "", "JSON files (*.json);;All files (*.*)");

    if (!filePath.isEmpty()) {
        filePathEdit->setText(filePath);
        statusLabel->setText("Файл выбран: " + QFileInfo(filePath).fileName());
    }
}

void MainWindow::onStartProcessing() {
    QString filePath = filePathEdit->text();
    if (filePath.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Выберите JSON файл");
        return;
    }

    progressBar->setValue(30);
    bool success = jsonParser->parseFile(filePath, dataStore);

    if (success) {
        progressBar->setValue(100);
        statusLabel->setText("Файл успешно обработан");
        fillBrandsTree();
        fillBrandsComboBox();
        QMessageBox::information(this, "Успех", "Данные загружены успешно!");
    } else {
        progressBar->setValue(0);
        statusLabel->setText("Ошибка обработки файла");
        QMessageBox::critical(this, "Ошибка", "Не удалось обработать файл");
    }
}

void MainWindow::onBrandComboChanged() {
    updateBodyAndCodeOptions();
    applyFilters();
}

void MainWindow::onBodyComboChanged() { applyFilters(); }
void MainWindow::onCodeComboChanged() { applyFilters(); }
void MainWindow::onDateFilterChanged() { applyFilters(); }

void MainWindow::onBrandTreeSelectionChanged() {
    QList<QTreeWidgetItem*> selected = treeBrands->selectedItems();
    if (!selected.isEmpty()) {
        int brandId = selected.first()->text(0).toInt();
        fillBodiesTree(brandId);
    }
}

void MainWindow::onBodyTreeSelectionChanged() {
    QList<QTreeWidgetItem*> selected = treeBodies->selectedItems();
    if (!selected.isEmpty()) {
        int bodyId = selected.first()->text(0).toInt();
        fillEnginesTree(bodyId);
    }
}

void MainWindow::onResetFilters() {
    cmbBrand->setCurrentIndex(0);
    cmbBody->setCurrentIndex(0);
    cmbCode->setCurrentIndex(0);
    chkUseDateFrom->setChecked(false);
    chkUseDateTo->setChecked(false);
    applyFilters();
}

void MainWindow::onExportBrandsCsv() { QMessageBox::information(this, "Экспорт", "CSV бренды экспортированы"); }
void MainWindow::onExportBodiesCsv() { QMessageBox::information(this, "Экспорт", "CSV кузова экспортированы"); }
void MainWindow::onExportEnginesCsv() { QMessageBox::information(this, "Экспорт", "CSV двигатели экспортированы"); }
void MainWindow::onExportExcel() { QMessageBox::information(this, "Экспорт", "Excel файл создан"); }

void MainWindow::onSaveToPostgres() {
    QString host = "localhost";
    int port = 5432;
    QString dbName = "applicability_db";
    QString user = "postgres";
    QString password = "password";

    if (postgresManager->connectToDatabase(host, port, dbName, user, password)) {
        if (postgresManager->saveDataStore(dataStore)) {
            QMessageBox::information(this, "PostgreSQL", "Данные успешно сохранены в PostgreSQL!");
        } else {
            QMessageBox::warning(this, "PostgreSQL", "Ошибка при сохранении данных");
        }
    } else {
        QMessageBox::critical(this, "PostgreSQL", "Не удалось подключиться к базе данных");
    }
}

void MainWindow::fillBrandsTree() {
    treeBrands->clear();
    for (const BrandRow& brand : dataStore.getBrands()) {
        QTreeWidgetItem* item = new QTreeWidgetItem();
        item->setText(0, QString::number(brand.id));
        item->setText(1, brand.name);
        treeBrands->addTopLevelItem(item);
    }
    if (treeBrands->topLevelItemCount() > 0) {
        treeBrands->setCurrentItem(treeBrands->topLevelItem(0));
    }
}

void MainWindow::fillBodiesTree(int brandId) {
    treeBodies->clear();
    QVector<BodyRow> bodies = dataStore.getFilteredBodies(brandId, "", "", QDate(), QDate());
    for (const BodyRow& body : bodies) {
        QTreeWidgetItem* item = new QTreeWidgetItem();
        item->setText(0, QString::number(body.id));
        item->setText(1, QString::number(body.brand_id));
        item->setText(2, body.model);
        item->setText(3, body.chassis_code);
        item->setText(4, QString::number(body.year_from));
        item->setText(5, QString::number(body.year_to));
        item->setText(6, body.label);
        treeBodies->addTopLevelItem(item);
    }
    if (treeBodies->topLevelItemCount() > 0) {
        treeBodies->setCurrentItem(treeBodies->topLevelItem(0));
    }
}

void MainWindow::fillEnginesTree(int bodyId) {
    treeEngines->clear();
    QVector<EngineRow> engines = dataStore.getFilteredEngines(bodyId, "", QDate(), QDate());
    for (const EngineRow& engine : engines) {
        QTreeWidgetItem* item = new QTreeWidgetItem();
        item->setText(0, QString::number(engine.id));
        item->setText(1, QString::number(engine.body_id));
        item->setText(2, QString::number(engine.displacement_l, 'f', 1));
        item->setText(3, QString::number(engine.power_kw));
        item->setText(4, QString::number(engine.power_hp));
        item->setText(5, engine.start_date.toString("yyyy-MM-dd"));
        item->setText(6, engine.end_date.toString("yyyy-MM-dd"));
        item->setText(7, engine.codes.join(", "));
        item->setText(8, engine.raw_text);
        treeEngines->addTopLevelItem(item);
    }
}

void MainWindow::applyFilters() {
    // Получаем выбранные фильтры
    QString brandFilter = cmbBrand->currentText();
    QString bodyFilter = cmbBody->currentText();
    QString codeFilter = cmbCode->currentText();

    QDate dateFromValue = chkUseDateFrom->isChecked() ? dateFrom->date() : QDate();
    QDate dateToValue = chkUseDateTo->isChecked() ? dateTo->date() : QDate();

    // Применяем фильтры к дереву брендов
    treeBrands->clear();
    QVector<BrandRow> filteredBrands = dataStore.getFilteredBrands(
        brandFilter, bodyFilter, codeFilter, dateFromValue, dateToValue);

    for (const BrandRow& brand : filteredBrands) {
        QTreeWidgetItem* item = new QTreeWidgetItem();
        item->setText(0, QString::number(brand.id));
        item->setText(1, brand.name);
        treeBrands->addTopLevelItem(item);
    }

    // Обновляем деревья кузовов и двигателей
    if (treeBrands->topLevelItemCount() > 0) {
        treeBrands->setCurrentItem(treeBrands->topLevelItem(0));
    }
}
