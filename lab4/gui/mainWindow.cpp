#include "mainWindow.h"
#include "toastNotification.h"
#include "formulaCell.h"
#include <QWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QStringList>
#include <QFileDialog>
#include <QInputDialog>
#include <QLineEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <exception>
#include <memory>
#include <chrono>
#include <string>
#include <QColor>
#include <QBrush>
#include <QShortcut>
#include <QKeySequence>


MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent){
    setupUI();
    setupConnections();
}

void MainWindow::setupUI(){
    setWindowTitle("ETable");
    resize(900, 600);

    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    layout_ = new QVBoxLayout(centralWidget);
    layout_->setContentsMargins(12, 12, 12, 12);
    layout_->setSpacing(10);

    QHBoxLayout* buttonLayout = new QHBoxLayout();

    buttonCreateTable_ = new QPushButton("Создать");
    buttonSaveTables_ = new QPushButton("Сохранить");
    buttonLoadTables_ = new QPushButton("Загрузить");
    buttonDeleteTable_ = new QPushButton("Удалить");
    buttonResizeTable_ = new QPushButton("Изменить размер");
    buttonCompareCollections_ = new QPushButton("Сравнить коллекции");
    buttonGetIntersection_ = new QPushButton("Пересечение коллекций");
    buttonClearAll_ = new QPushButton(
        "Очистить коллекцию");

    buttonLayout->addWidget(buttonCreateTable_);
    buttonLayout->addWidget(buttonSaveTables_);
    buttonLayout->addWidget(buttonLoadTables_);
    buttonLayout->addWidget(buttonResizeTable_);
    buttonLayout->addWidget(buttonCompareCollections_);
    buttonLayout->addWidget(buttonGetIntersection_);
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonDeleteTable_);
    buttonLayout->addWidget(buttonClearAll_);

    layout_->addLayout(buttonLayout);

    setStyleSheet(R"(
    QPushButton {
            border-radius: 6px;
            padding: 6px 12px;
        }

        QPushButton:hover {
            background-color: #343232;
        }

        QPushButton:pressed {
            background-color: #1e2043;
        }
    )");

    splitter_ = new QSplitter(Qt::Horizontal, this);
    
    QWidget* listArea = new QWidget(splitter_);

    QVBoxLayout* listLayout = new QVBoxLayout(listArea);
    listLayout->setContentsMargins(0, 0, 0, 0);
    listLayout->setSpacing(5);

    tableList_ = new QListWidget(listArea);
    tableList_->setMinimumWidth(150);

    tableCount_ = new QLabel(listArea);

    listLayout->addWidget(tableList_, 1);
    listLayout->addWidget(tableCount_);

    updateTableCount();

    tableArea_ = new QWidget(splitter_);
    tableAreaLayout_ = new QVBoxLayout(tableArea_);

    tableAreaLayout_->setContentsMargins(5, 5, 5, 5);
    tableAreaLayout_->setSpacing(10);

    tableTitle_ = new QLabel("Таблица не выбрана", tableArea_);
    tableTitle_->setAlignment(Qt::AlignLeft);
    tableTitle_->setTextFormat(Qt::PlainText);
    tableTitle_->setStyleSheet(
        "font-size: 18px; font-weight: bold;"
    );

    tableTitle_->hide();
    tableAreaLayout_->addWidget(tableTitle_);

    // Строка с формулой над таблицей
    formulaBar_ = new QWidget(tableArea_);
    QHBoxLayout* formulaLayout = new QHBoxLayout(formulaBar_);
    formulaLayout->setContentsMargins(0, 0, 0, 0);
    cellAddress_ = new QLabel("", tableArea_);
    cellAddress_->setFixedWidth(60);
    cellAddress_->setAlignment(Qt::AlignCenter);

    QLabel* formulaLabel = new QLabel("fx", tableArea_);

    formulaEdit_ = new QLineEdit(tableArea_);
    formulaEdit_->setPlaceholderText("Введите значение или формулу");
    formulaEdit_->setEnabled(false);

    formulaLayout->addWidget(cellAddress_);
    formulaLayout->addWidget(formulaLabel);
    formulaLayout->addWidget(formulaEdit_, 1);

    tableAreaLayout_->addWidget(formulaBar_);
    formulaBar_->hide();

    // Таблица
    tableWidget_ = new QTableWidget(tableArea_);
    tableWidget_->hide();

    tableWidget_->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    tableWidget_->setEditTriggers(
        QAbstractItemView::DoubleClicked |
        QAbstractItemView::EditKeyPressed |
        QAbstractItemView::AnyKeyPressed
    );

    tableAreaLayout_->addWidget(tableWidget_, 1);

    splitter_->addWidget(listArea);
    splitter_->addWidget(tableArea_);

    splitter_->setSizes({200, 800});
    splitter_->setChildrenCollapsible(false);
    layout_->addWidget(splitter_, 1);
}

void MainWindow::setupConnections(){
    connect(buttonCreateTable_, &QPushButton::clicked,
        this, &MainWindow::createTable);

    connect(buttonSaveTables_, &QPushButton::clicked,
        this, &MainWindow::saveTables);

    connect(buttonDeleteTable_, &QPushButton::clicked,
        this, &MainWindow::deleteTable);
    
    connect(buttonLoadTables_, &QPushButton::clicked,
        this, &MainWindow::loadTables);

    connect(buttonResizeTable_, &QPushButton::clicked,
        this, &MainWindow::resizeTable);

    connect(buttonCompareCollections_, &QPushButton::clicked,
        this, &MainWindow::compareCollections);
    
    connect(buttonGetIntersection_, &QPushButton::clicked,
        this, &MainWindow::saveFileIntersection);

    connect(buttonClearAll_, &QPushButton::clicked,
        this, &MainWindow::clearCollection);

    connect(tableList_,
        &QListWidget::currentItemChanged,
        this,
        [this](QListWidgetItem* current, QListWidgetItem*){
            if (!current) return;
            auto it = tableKeys_.find(current);

            if (it == tableKeys_.end()) return;

            displayTable(it->second);
        }
    );

    connect(tableWidget_,
        &QTableWidget::cellChanged,
        this,
        &MainWindow::onCellChanged
    );

    QShortcut* deleteShortcut = new QShortcut(
        QKeySequence(Qt::Key_Delete),
        tableWidget_
    );

    deleteShortcut->setContext(Qt::WidgetShortcut);

    connect(deleteShortcut, &QShortcut::activated,
        this, [this]() {
            for (QTableWidgetItem* item :
                tableWidget_->selectedItems()) {
                item->setText("");
            }
        }
    );

    connect(tableWidget_,
        &QTableWidget::currentCellChanged,
        this,
        [this](int row, int column, int, int) {
            updateFormulaBar(row, column);
        }
    );

    connect(formulaEdit_,
        &QLineEdit::returnPressed,
        this,
        &MainWindow::applyFormulaBar
    );
}

void MainWindow::createTable() try {
    bool ok = false;

    QString name = QInputDialog::getText(
        this, "Создание таблицы",
        "Название таблицы:",
        QLineEdit::Normal, "", &ok
    );

    if (!ok) return;
    if (name.trimmed().isEmpty()){
        showNotification("Введите название таблицы!");
        return;
    }

    int rows = QInputDialog::getInt(
        this, "Создание таблицы",
        "Количество строк:",
        10, 1, 100, 1, &ok
    );

    if (!ok) return;

    int cols = QInputDialog::getInt(
        this, "Создание таблицы",
        "Количество столбцов:",
        5, 1, 100, 1, &ok
    );

    if (!ok) return;

    DateTime key = DateTime::now();
    while (tables_.isKeyExist(key)) {
        key = key.nextSecond();
    }
    Table value(name.toStdString(), rows, cols);
    auto item = std::make_unique<QListWidgetItem>(name);
    auto entry = tableKeys_.emplace(item.get(), key).first;
    try {
        tables_.addNode(key, value);
    } catch (...){
        tableKeys_.erase(entry);
        throw;
    }

    auto* listItem = item.release();
    tableList_->insertItem(0, listItem);
    tableList_->setCurrentItem(listItem);
    updateTableCount();
    showNotification("Таблица успешно создана!");
} catch (const std::exception& error){
    showNotification(QString::fromUtf8(error.what()));
}

void MainWindow::displayTable(const DateTime& key) {
    if (!tables_.isKeyExist(key)) {
        showNotification("Таблица не найдена!");
        return;
    }

    const Table& table = tables_[key];

    currentTableKey_ = key;
    currName_ = QString::fromStdString(table.getName());

    tableTitle_->setText("Таблица: " + currName_);
    tableTitle_->show();

    // Блокировка сигналов во время обновления
    QSignalBlocker blocker(tableWidget_);

    tableWidget_->clearContents();

    tableWidget_->setRowCount(table.getRows());
    tableWidget_->setColumnCount(table.getCols());

    QStringList headers;

    for (int col = 1; col <= table.getCols(); ++col) {
        CellName cell{1, col};

        QString address =
            QString::fromStdString(cell.toString());

        headers << address.chopped(1);
    }

    tableWidget_->setHorizontalHeaderLabels(headers);
    refreshCells(table);
    formulaBar_->show();
    tableWidget_->show();

    updateFormulaBar(
        tableWidget_->currentRow(),
        tableWidget_->currentColumn()
    );

    
}

void MainWindow::resizeTable(){
    if (!tableList_->currentItem() ||
        !tables_.isKeyExist(currentTableKey_)){

        showNotification("Выберите таблицу!");
        return;
    }

    Table& table = tables_[currentTableKey_];

    bool ok = false;
    int newRows = QInputDialog::getInt(this,
    "Изменение размера таблицы", 
    "Новое количество строк: ", 
    table.getRows(), 1, 100, 1, &ok);

    if (!ok) return;

    int newCols = QInputDialog::getInt(this,
    "Изменение размера таблицы", 
    "Новое количество столбцов: ", 
    table.getCols(), 1, 100, 1, &ok);

    if (!ok) return;

    if (newRows == table.getRows() &&
        newCols == table.getCols()){
        return;
    }

    if (newRows < table.getRows() ||
        newCols < table.getCols()){

        auto answer = QMessageBox::question(
            this,
            "Изменение размера",
            "Данные вне новых границ таблицы будут удалены. Продолжить?",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );

        if (answer != QMessageBox::Yes) return;
    }

    try {
        table.changeTableSize(newRows, newCols);

        displayTable(currentTableKey_);

        showNotification("Размер таблицы изменён!");
    } catch (const std::exception& error){
        showNotification(
            QString::fromUtf8(error.what())
        );
    }
}

void MainWindow::deleteTable() try {
    QListWidgetItem* current = tableList_->currentItem();

    if (current == nullptr) {
        showNotification("Выберите таблицу для удаления!");
        return;
    }

    auto it = tableKeys_.find(current);

    if (it == tableKeys_.end()) {
        showNotification("Таблица не найдена!");
        return;
    }

    DateTime key = it->second;

    const auto answer = QMessageBox::question(
        this,
        "Удаление таблицы",
        "Удалить выбранную таблицу?",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );
    if (answer != QMessageBox::Yes) return;

    if (!tables_.remove(key)) {
        showNotification("Не удалось удалить таблицу!");
        return;
    }

    tableKeys_.erase(it);

    // Удаляем элемент списка
    int row = tableList_->row(current);
    delete tableList_->takeItem(row);

    if (tableList_->count() == 0) {
        // Таблиц больше нет
        QSignalBlocker blocker(tableWidget_);
        tableWidget_->clearContents();
        tableWidget_->hide();
        tableTitle_->hide();
        formulaBar_->hide();
        currName_.clear();
        cellAddress_->clear();
        formulaEdit_->clear();
        formulaEdit_->setEnabled(false);
        
    } else {
        QListWidgetItem* selected = tableList_->item(0);
        QSignalBlocker blocker(tableList_);
        tableList_->setCurrentItem(selected);
        displayTable(tableKeys_.at(selected));
    }
    updateTableCount();
    showNotification("Таблица успешно удалена!");
} catch (const std::exception& error){
    showNotification(QString::fromUtf8(error.what()));
}

void MainWindow::saveTables(){
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Сохранить таблицы",
        "",
        "ETable files (*.dat);;All files (*)"
    );

    if (fileName.isEmpty()){
        return;
    }

    try{
        tables_.saveToFile(fileName.toStdWString());
        showNotification("Таблицы успешно сохранены!");
    }
    catch (const std::exception& error) {
        QMessageBox::critical(
            this,
            "Ошибка сохранения",
            error.what()
        );
    }
}

void MainWindow::loadTables(){
    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Загрузить таблицы",
        "",
        "ETable files (*.dat);;All files (*)"
    );

    if (fileName.isEmpty()){
        return;
    }

    try{
        tables_.loadFromFile(fileName.toStdWString());

        // Удаляем старые элементы интерфейса
        tableList_->clear();
        tableKeys_.clear();

        // Заполняем список из BinaryTree
        tables_.forEach([this](const DateTime& key, const Table& table) {
            QListWidgetItem* item = new QListWidgetItem(
                QString::fromStdString(table.getName())
            );

            tableKeys_.emplace(item, key);
            tableList_->insertItem(0, item);
        });

        // Выбираем первую таблицу
        if (tableList_->count() > 0) {
            tableList_->setCurrentRow(0);
        } else {
            QSignalBlocker blocker(tableWidget_);
            tableWidget_->clearContents();
            tableWidget_->hide();
            tableTitle_->hide();
            currName_.clear();
            cellAddress_->clear();
            formulaEdit_->clear();
            formulaEdit_->setEnabled(false);
            formulaBar_->hide();
        }

        updateTableCount();
        QMessageBox::information(
            this,
            "ETable",
            "Таблицы успешно загружены!"
        );
    }
    catch (const std::exception& error) {
        QMessageBox::critical(
            this,
            "Ошибка загрузки",
            error.what()
        );
    }
}

void MainWindow::showNotification(const QString& message){
    auto* toast = new ToastNotification(message, this);
    toast->showToast();
}

void MainWindow::refreshCells(const Table& table){
    QSignalBlocker blocker(tableWidget_);

    for (int row = 0; row < table.getRows(); ++row) {
        for (int col = 0; col < table.getCols(); ++col) {

            const Cell& cell =
                table.getCellByCellName({row + 1, col + 1});

            QString text;
            QString tooltip;
            bool hasError = false;

            if (cell.getType() == CellType::kFormula) {
                const auto& formula =
                    static_cast<const FormulaCell&>(cell);

                tooltip = QString::fromStdString(
                    formula.getFormula()
                );

                if (formula.hasError()) {
                    text = "#ERR";
                    hasError = true;

                    tooltip += "\n" + QString::fromStdString(
                        formula.getErrorMessage()
                    );
                } else {
                    text = QString::number(
                        formula.getResult(), 'g', 16
                    );
                }
            } else {
                text = QString::fromStdString(
                    cell.toRawString()
                );
            }

            QTableWidgetItem* item =
                tableWidget_->item(row, col);

            if (item == nullptr) {
                item = new QTableWidgetItem();
                tableWidget_->setItem(row, col, item);
            }

            item->setText(text);
            item->setToolTip(tooltip);

            if (hasError) {
                item->setForeground(QBrush(QColor("#ef4444")));
            } else {
                item->setForeground(QBrush());
            }
        }
    }

}

void MainWindow::onCellChanged(int row, int column){
    if (!tableList_->currentItem()) return;

    if (!tables_.isKeyExist(currentTableKey_)) return;

    QTableWidgetItem* item =
        tableWidget_->item(row, column);

    if (item == nullptr) return;

    Table& table = tables_[currentTableKey_];

    CellName cellName{row + 1, column + 1};

    QString text = item->text();

    try {
        if (text.startsWith("=")) {
            table.setFormulaCell(
                cellName.toString(),
                text.toStdString()
            );
        } else {
            table.setCell(
                cellName.toString(),
                text.toStdString()
            );
        }
    } catch (const std::exception& error) {
        showNotification(
            QString::fromUtf8(error.what())
        );
    }

    refreshCells(table);

    updateFormulaBar(
        tableWidget_->currentRow(),
        tableWidget_->currentColumn()
    );
}

void MainWindow::updateFormulaBar(int row, int column){
    if (row < 0 || column < 0 ||
        !tableList_->currentItem() ||
        !tables_.isKeyExist(currentTableKey_)) {

        cellAddress_->clear();
        formulaEdit_->clear();
        formulaEdit_->setEnabled(false);
        return;
    }

    const Table& table = tables_[currentTableKey_];

    if (row >= table.getRows() ||
        column >= table.getCols()) {
        cellAddress_->clear();
        formulaEdit_->clear();
        formulaEdit_->setEnabled(false);
        return;
    }

    CellName name{row + 1, column + 1};

    const Cell& cell = table.getCellByCellName(name);

    cellAddress_->setText(
        QString::fromStdString(name.toString())
    );

    formulaEdit_->setText(
        QString::fromStdString(cell.toRawString())
    );

    formulaEdit_->setEnabled(true);
}

void MainWindow::applyFormulaBar(){
    int row = tableWidget_->currentRow();
    int column = tableWidget_->currentColumn();

    if (row < 0 || column < 0 ||
        !tableList_->currentItem() ||
        !tables_.isKeyExist(currentTableKey_)) {
        return;
    }

    QTableWidgetItem* item =
        tableWidget_->item(row, column);

    if (item == nullptr) return;

    {
        QSignalBlocker blocker(tableWidget_);
        item->setText(formulaEdit_->text());
    }

    onCellChanged(row, column);
}

void MainWindow::compareCollections(){
    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Выберите коллекцию для сравнения",
        "",
        "ETable files (*.dat);;All files (*)"
    );

    if (fileName.isEmpty()) return;

    BinaryTree<DateTime, Table> other;
    try{
        other.loadFromFile(fileName.toStdWString());

        if (other == tables_){
            showNotification("Коллекции совпадают!");
        } else{
            showNotification("Коллекции различаются!");
        }
    } catch (const std::exception& error){
        QMessageBox::critical(
            this,
            "Ошибка сравнения",
            error.what()
        );
    }
    
} 

void MainWindow::saveFileIntersection(){
    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Введите название файла,"
        " чтобы создать новую коллекцию из"
        " совпадающих элементов этого файла с текущим",
        "",
        "ETable files (*.dat);;All files (*)"
    );

    if (fileName.isEmpty()) return;

    
    try{
        BinaryTree<DateTime, Table> other;
        other.loadFromFile(fileName.toStdWString());
        BinaryTree<DateTime, Table> intersection = tables_ && other;
        if (intersection.getSize() == 0){
            showNotification(
                "Пересечение коллекций пусто. "
                "Файл не был создан."
            );
            return;
        }
        QString fileIntersec =
            QFileDialog::getSaveFileName(
                this,
                "Сохранить результат пересечения",
                "",
                "ETable files (*.dat);;All files (*)"
            );

        if (fileIntersec.isEmpty()) return;

        intersection.saveToFile(
            fileIntersec.toStdWString()
        );

        showNotification("Коллекция сохранена!");

    } catch(std::exception& error){
        QMessageBox::critical(
            this,
            "Ошибка чтения файла",
            error.what()
        );
    }
}

void MainWindow::clearCollection(){
    if (tables_.getSize() == 0){
        showNotification("Коллекция уже пуста!");
        return;
    }
    auto answer = QMessageBox::question(
        this,
        "Очистка коллекции",
        "Удалить все таблицы?",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (answer != QMessageBox::Yes) return;

    QSignalBlocker listBlocker(tableList_);
    QSignalBlocker tableBlocker(tableWidget_);

    tables_.clearAll();
    tableKeys_.clear();
    tableList_->clear();
    tableWidget_->clearContents();
    tableWidget_->hide();
    tableTitle_->hide();
    formulaBar_->hide();
    currName_.clear();
    cellAddress_->clear();
    formulaEdit_->clear();
    formulaEdit_->setEnabled(false);

    updateTableCount();
    showNotification("Коллекция очищена!");
}

void MainWindow::updateTableCount(){
    tableCount_->setText(
            "Всего таблиц: " +
            QString::number(tables_.getSize())
        );
}