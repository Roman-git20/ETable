#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include "collection.h"
#include "dateTime.h"
#include "table.h"
#include "tableIO.h"
#include <QMainWindow>
#include <QTableWidget>
#include <QListWidget>
#include <QSplitter>
#include <QLabel>
#include <map>


class QVBoxLayout;
class QPushButton;
class QTableWidget;
class QLineEdit;


class MainWindow : public QMainWindow {
    public:
        explicit MainWindow(QWidget* parent = nullptr);

    private:
        QVBoxLayout* layout_ = nullptr;
        QPushButton* buttonCreateTable_ = nullptr;
        QPushButton* buttonSaveTables_ = nullptr;
        QPushButton* buttonLoadTables_ = nullptr;
        QPushButton* buttonDeleteTable_ = nullptr;
        QPushButton* buttonResizeTable_ = nullptr;
        QPushButton* buttonCompareCollections_ = nullptr;
        QPushButton* buttonGetIntersection_ = nullptr;
        QPushButton* buttonClearAll_ = nullptr;
        QTableWidget* tableWidget_ = nullptr;
        QLabel* tableTitle_ = nullptr;
        QWidget* formulaBar_ = nullptr;

        BinaryTree<DateTime, Table> tables_;
        std::map<QListWidgetItem*, DateTime> tableKeys_;
        DateTime currentTableKey_;
        QString currName_;

        QListWidget* tableList_ = nullptr;
        QLabel* tableCount_ = nullptr;
        QSplitter* splitter_ = nullptr;
        QWidget* tableArea_ = nullptr;
        QVBoxLayout* tableAreaLayout_ = nullptr;

        QLabel* cellAddress_ = nullptr;
        QLineEdit* formulaEdit_ = nullptr;  

        void setupUI();
        void setupConnections();
        void createTable();
        void displayTable(const DateTime& key);
        void resizeTable();
        void deleteTable();
        void saveTables();
        void loadTables();

        void showNotification(const QString& message);

        void refreshCells(const Table& table);
        void onCellChanged(int row, int column);
        void updateFormulaBar(int row, int column);
        void applyFormulaBar();
        
        void compareCollections();
        void saveFileIntersection();

        void clearCollection();
        void updateTableCount();
};

#endif