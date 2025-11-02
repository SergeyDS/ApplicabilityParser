#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTreeWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QProgressBar>
#include <QDateEdit>
#include <QCheckBox>
#include <QLabel>
#include "datastore.h"
#include "jsonparser.h"
#include "postgresmanager.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onPickFile();
    void onStartProcessing();
    void onBrandComboChanged();
    void onBodyComboChanged();
    void onCodeComboChanged();
    void onDateFilterChanged();
    void onBrandTreeSelectionChanged();
    void onBodyTreeSelectionChanged();
    void onResetFilters();
    void onExportBrandsCsv();
    void onExportBodiesCsv();
    void onExportEnginesCsv();
    void onExportExcel();
    void onSaveToPostgres();

private:
    void setupUI();
    void setupConnections();
    void fillTestData();
    void fillBrandsComboBox();
    void updateBodyAndCodeOptions();
    void updateCodeOptions();
    QWidget* createTreeWidgetFrame(QTreeWidget* tree, const QString& title);

    void fillBrandsTree();
    void fillBodiesTree(int brandId = -1);
    void fillEnginesTree(int bodyId = -1);
    void applyFilters();

    QLineEdit* filePathEdit;
    QPushButton* browseBtn;
    QPushButton* processBtn;
    QProgressBar* progressBar;

    QComboBox* cmbBrand;
    QComboBox* cmbBody;
    QComboBox* cmbCode;

    QCheckBox* chkUseDateFrom;
    QCheckBox* chkUseDateTo;
    QDateEdit* dateFrom;
    QDateEdit* dateTo;

    QTreeWidget* treeBrands;
    QTreeWidget* treeBodies;
    QTreeWidget* treeEngines;

    QLabel* statusLabel;

    DataStore dataStore;
    JsonParser* jsonParser;
    PostgresManager* postgresManager;
};

#endif
