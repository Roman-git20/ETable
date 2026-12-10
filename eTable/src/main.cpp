/**
 * @file main.cpp
 * @brief Точка входа: тесты или консольный интерфейс
 * @author Kapustin Roman (rosekapustin@edu.hse.ru)
 * @date 2026-09-19
 */

#include "cell.h"
#include "formulaCell.h"
#include "table.h"
#include "cellName.h"
#include "collection.h"
#include "dateTime.h"
#include "tableIO.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <utility>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>

void runConsoleInterface();

#ifndef RUN_TESTS
#include <QApplication>
#include "mainWindow.h"
#endif

namespace{
    std::string digitsToLetters(int col){
        std::string name = CellName{1, col}.toString();
        return name.substr(0, name.size() - 1);
    }

    void printCell(const Cell& cell) {
        if (cell.getType() == CellType::kFormula) {
            const auto& fc = static_cast<const FormulaCell&>(cell);
            std::cout << "Formula: " << fc.getFormula() << '\n';
            std::cout << "Range:   " << fc.getStartCell().toString() << ":"
                    << fc.getEndCell().toString() << '\n';
            if (fc.hasError()) {
                std::cout << "Error: " << fc.getErrorMessage() << '\n';
            } else {
                std::cout << "Result: " << fc.getResult() << '\n';
            }
        } else if (cell.isEmpty()) {
            std::cout << "Value: (empty)\n";
        } else if (cell.isNumber()) {
            std::cout << "Value: " << cell.getNumber() << '\n';
        } else {
            std::cout << "Value: " << cell.getText() << '\n';
        }
    }

    void drawTable(const Table& table){
        std::cout << table.getName() << '\n';
        int rows = table.getRows();
        int cols = table.getCols();
        int space = 7;
        std::cout << std::setw(3) << " ";
        for (int i = 1; i <= cols; ++i){
            std::cout << std::setw(space) << digitsToLetters(i);
        }
        for (int i = 1; i <= rows; ++i){
            std::cout << '\n' << std::setw(3) << i;
            for (int j = 1; j <= cols; ++j){
                const Cell& cell = table.getCellByCellName({i, j});

                if (cell.getType() == CellType::kFormula){
                    const auto& fc = static_cast<const FormulaCell&>(cell);
                    if (fc.hasError()){
                        std::cout << std::setw(space) << "#ERR";
                    } else{
                        std::cout << std::setw(space) << fc.getResult();
                    }
                } else if (cell.isEmpty()){
                    std::cout << std::setw(space) << " ";
                } else if (cell.isNumber()){
                    std::cout << std::setw(space) << cell.getNumber();
                } else{
                    std::cout << std::setw(space) << cell.getText();
                }
            }
        }
        std::cout << '\n';
    }

    // Объём памяти, занимаемой процессом
    void printMemoryUsage(){
        PROCESS_MEMORY_COUNTERS counters;
        if (GetProcessMemoryInfo(GetCurrentProcess(), &counters,
                                 sizeof(counters))){
            std::cout << "Memory usage: "
                      << counters.WorkingSetSize / 1024 << " KB\n";
        }
    }
}


#ifdef RUN_TESTS
#include <cassert>
#ifdef NDEBUG
#error RUN_TESTS requires active assertions
#endif

// Проверяет, что вызов action бросает исключение типа Exception
template <typename Exception, typename Action>
bool throwsException(Action action){
    try {
        action();
    } catch (const Exception&){
        return true;
    }
    return false;
}

const FormulaCell& getFormula(const Table& table, const std::string& name){
    return static_cast<const FormulaCell&>(table.getCellByStrName(name));
}


// Cell

void testEmpty() {
    Cell cell;
    assert(cell.isEmpty());
    assert(!cell.isNumber());
}

void testText() {
    Cell cell("This is text.");
    Cell cellTextLikeNum("123 4");
    assert(!cell.isEmpty());
    assert(!cell.isNumber());
    assert(cell.getText() == "This is text.");
    assert(cellTextLikeNum.getText() == "123 4");
}

void testCopyNumber() {
    Cell cell0(" 123 ");
    Cell cell1(cell0);
    assert(cell1.isNumber());
    assert(cell0.getNumber() == 123);
    assert(cell1.getNumber() == 123);
}

void testSetNumber() {
    Cell cellNum("12345");
    assert(cellNum.isNumber());
    assert(cellNum.getNumber() == 12345.0);

    Cell cellNegative("-12");
    assert(cellNegative.getNumber() == -12.0);

    Cell cellWithE("-1.5E+2");
    assert(cellWithE.getNumber() == -150.0);

    Cell cellWithNegDegreeE("1.5e-3");
    assert(cellWithNegDegreeE.getNumber() == 0.0015);

    Cell cellNumWithSpaces("  123   ");
    assert(cellNumWithSpaces.getNumber() == 123.0);
}

void testOutOfRange() {
    Cell cellUnvailableNum("1e400");
    assert(!cellUnvailableNum.isNumber() && !cellUnvailableNum.isEmpty());
    assert(cellUnvailableNum.getText() == "1e400");
}

void testUpdateValue() {
    Cell cell("abcd 123");
    cell.updateValue("abcd123");
    assert(cell.getText() == "abcd123");

    cell.updateValue("123");
    assert(cell.getNumber() == 123);

    cell.updateValue("");
    assert(cell.isEmpty());
}

void testCellClone() {
    Cell cell("5");
    std::unique_ptr<Cell> cellCopy = cell.clone();
    assert(cellCopy->getType() == CellType::kValue);
    assert(cellCopy->getNumber() == 5);

    Table table("testCellClone Table", 2, 2);
    table.setCell("A1", "4");
    table.setFormulaCell("B1", "=sum(A1:A1)");
    std::unique_ptr<Cell> formulaCopy = getFormula(table, "B1").clone();
    assert(formulaCopy->getType() == CellType::kFormula);
    assert(static_cast<const FormulaCell&>(*formulaCopy).getResult() == 4);
}

// Одни и те же вызовы через ссылку на базовый класс
void testCellTypeDependentMethods() {
    Table table("testCellTypeDependentMethods Table", 2, 2);
    table.setCell("A1", "1");
    table.setFormulaCell("B1", "=sum(A1:A1)");

    Cell emptyCell;
    FormulaCell emptyFormula;
    const Cell& baseOfCell = emptyCell;
    const Cell& baseOfEmptyFormula = emptyFormula;
    const Cell& baseOfFormula = table.getCellByStrName("B1");
    assert(baseOfCell.getType() == CellType::kValue);
    assert(baseOfFormula.getType() == CellType::kFormula);
    assert(baseOfCell.isEmpty());
    // Формула без результата (с ошибкой) считается пустой
    assert(baseOfEmptyFormula.isEmpty());
    assert(!baseOfFormula.isEmpty());
}


// FormulaCell

void testFormulaCellDefault() {
    FormulaCell fc;
    assert(fc.hasError());
    assert(fc.getErrorMessage() == "Empty formula");
    assert(throwsException<std::runtime_error>([&](){ fc.getResult(); }));
}

void testFormulaCellGetters(){
    Table table("testFormulaCellGetters Table", 5, 6);
    FormulaCell fc("=sum(A2:B4)", table);
    assert(fc.getStartCell().row == 2);
    assert(fc.getEndCell().row == 4);
    assert(fc.getEndCell().column == 2);
    assert(fc.getFormula() == "=sum(A2:B4)");
    assert(fc.getOperation() == Operation::kSum);
    assert(!fc.hasError());
    assert(fc.getResult() == 0);
}

void testFormulaCellRangeVariants() {
    Table table("testFormulaCellRangeVariants Table", 4, 5);

    FormulaCell whole("=sum(:)", table);
    assert(whole.getStartCell().column == 1);
    assert(whole.getEndCell().row == 4);
    assert(whole.getEndCell().column == 5);

    FormulaCell toTableEnd("=avg(B2:)", table);
    assert(toTableEnd.getStartCell().row == 2);
    assert(toTableEnd.getEndCell().column == 5);
    assert(toTableEnd.getOperation() == Operation::kAvg);

    FormulaCell fromTableStart("=prod(:C3)", table);
    assert(fromTableStart.getStartCell().column == 1);
    assert(fromTableStart.getEndCell().row == 3);
    assert(fromTableStart.getOperation() == Operation::kProd);
}

void testFormulaCellParseErrors() {
    Table table("testFormulaCellParseErrors Table", 3, 3);
    const std::vector<std::string> incorrectFormulas = {
        "", "=sum(A1: A2)", "=sum((A1:A2)", "=sum(A1:A2))",
        "=sum(A1:A2)x", "==sum(A1:A2)", "=max(A1:A2)", "=sum(A1A2)",
        "x=sum(A1:A2)", "=sum(B2:A1)", "=sum(1A:B2)", "=sum(A1:Z9)"
    };
    for (const std::string& formula : incorrectFormulas){
        assert(throwsException<std::invalid_argument>([&](){
            FormulaCell fc(formula, table);
        }));
    }
}

void testFormulaCellEmptyRange() {
    Table table("testFormulaCellEmptyRange Table", 3, 3);
    FormulaCell prod("=prod(A1:A3)", table);
    FormulaCell avg("=avg(A1:A3)", table);
    assert(prod.getErrorMessage() == "Empty computation range");
    assert(avg.getErrorMessage() == "Empty computation range");
}


// CellName

void testCellNameFromString() {
    assert(CellName::fromString("B3").row == 3);
    assert(CellName::fromString("B3").column == 2);
    assert(CellName::fromString("aa1").column == 27);

    const std::vector<std::string> incorrectNames = {
        "", "1A", "A", "A+1", "A1x", "A0"
    };
    for (const std::string& name : incorrectNames){
        assert(throwsException<std::invalid_argument>([&](){
            CellName::fromString(name);
        }));
    }
    assert(throwsException<std::out_of_range>([](){
        CellName::fromString("A99999999999");
    }));
}

void testCellNameToString() {
    CellName twoLetters{3, 53};
    CellName incorrect{0, 1};
    assert(twoLetters.toString() == "BA3");
    assert(CellName::fromString("Z1").toString() == "Z1");
    assert(throwsException<std::invalid_argument>([&](){
        incorrect.toString();
    }));
}


// Table

void testTableConstructors(){
    Table empty;
    assert(empty.getRows() == 0);
    assert(empty.getName().empty());

    Table t("test", 3, 4);
    assert(t.getRows() == 3);
    assert(t.getCols() == 4);
    assert(t.getName() == "test");

    assert(throwsException<std::invalid_argument>([](){
        Table t("test", 0, 3);
    }));
}

void testTableSetCell(){
    Table t("test", 2, 2);
    t.setCell("A1", "42");
    t.setCell("B2", "hello");
    assert(t.getCellByStrName("A1").getNumber() == 42.0);
    assert(t.getCellByStrName("B2").getText() == "hello");
    assert(t.getCellByStrName("A2").isEmpty());

    assert(throwsException<std::out_of_range>([&](){
        t.getCellByStrName("Z99");
    }));
    assert(throwsException<std::out_of_range>([&](){
        t.setCell("C3", "1");
    }));
    assert(throwsException<std::invalid_argument>([&](){
        t.setCell("3C", "1");
    }));
}

void testTableOperations(){
    Table t("test", 3, 3);
    t.setCell("A1", "2");
    t.setCell("A2", "4");
    t.setCell("A3", "6");
    t.setFormulaCell("B1", "=sum(A1:A3)");
    t.setFormulaCell("B2", "=prod(A1:A3)");
    t.setFormulaCell("B3", "=avg(A1:A3)");
    assert(getFormula(t, "B1").getResult() == 12.0);
    assert(getFormula(t, "B2").getResult() == 48.0);
    assert(getFormula(t, "B3").getResult() == 4.0);

    t.setCell("A1", "hello");
    assert(getFormula(t, "B1").getErrorMessage()
           == "Cell A1 is not a number");
    assert(throwsException<std::runtime_error>([&](){
        getFormula(t, "B1").getResult();
    }));

    // После исправления ячейки ошибка пропадает
    t.setCell("A1", "1");
    assert(!getFormula(t, "B1").hasError());
    assert(getFormula(t, "B1").getResult() == 11.0);
}

void testTableFormulaChain(){
    Table t("test", 3, 3);
    t.setCell("A1", "2");
    t.setFormulaCell("B1", "=sum(A1:A1)");
    t.setFormulaCell("C1", "=sum(A1:B1)");
    assert(getFormula(t, "C1").getResult() == 4);

    t.setCell("A2", "abc");
    t.setFormulaCell("B2", "=sum(A2:A2)");
    t.setFormulaCell("C2", "=sum(B2:B2)");
    assert(getFormula(t, "C2").getErrorMessage()
           == "Cell B2 contains an error");
}

void testTableCircularReference(){
    Table t("test", 3, 4);
    t.setFormulaCell("A1", "=sum(A1:A2)");
    assert(getFormula(t, "A1").getErrorMessage() == "Circular reference");

    t.setFormulaCell("B2", "=sum(C2:C2)");
    t.setFormulaCell("C2", "=sum(B2:B2)");
    t.setFormulaCell("D2", "=sum(B2:B2)");
    assert(getFormula(t, "B2").getErrorMessage() == "Circular reference");
    assert(getFormula(t, "C2").getErrorMessage() == "Circular reference");
    assert(getFormula(t, "D2").hasError());
}

void testTableChangeSize(){
    Table t("test", 2, 2);
    t.setCell("A1", "1");
    t.setCell("B2", "2");
    t.changeTableSize(3, 4);
    assert(t.getRows() == 3);
    assert(t.getCols() == 4);
    assert(t.getCellByStrName("B2").getNumber() == 2);
    assert(t.getCellByStrName("D3").isEmpty());

    t.setFormulaCell("D1", "=sum(A1:B3)");
    assert(getFormula(t, "D1").getResult() == 3);

    // Часть диапазона формулы оказывается за границей таблицы
    t.changeTableSize(2, 4);
    assert(getFormula(t, "D1").hasError());
    assert(throwsException<std::invalid_argument>([&](){
        t.changeTableSize(0, 2);
    }));
}

void testTableCopy(){
    Table original("original", 2, 2);
    original.setCell("A1", "3");
    original.setFormulaCell("B1", "=sum(A1:A1)");

    Table copy(original);
    copy.setCell("A1", "10");
    assert(getFormula(copy, "B1").getResult() == 10);
    assert(getFormula(original, "B1").getResult() == 3);

    Table other("other", 4, 4);
    other = original;
    assert(other.getName() == "original");
    assert(other.getRows() == 2);
    assert(getFormula(other, "B1").getResult() == 3);

    // Самоприсваивание не портит данные
    Table& sameTable = other;
    other = sameTable;
    assert(other.getCellByStrName("A1").getNumber() == 3);
}

// Время обработки данных
void testTablePerformance(){
    const int size = 50;
    auto start = std::chrono::steady_clock::now();

    Table t("test", size, size);
    for (int row = 1; row <= size; ++row){
        for (int col = 1; col < size; ++col){
            t.setCell(CellName{row, col}.toString(), "1");
        }
        // В последнем столбце сумма строки
        std::string first = CellName{row, 1}.toString();
        std::string last = CellName{row, size - 1}.toString();
        t.setFormulaCell(CellName{row, size}.toString(),
                         "=sum(" + first + ":" + last + ")");
    }
    t.changeTableSize(size + 10, size + 10);
    Table copy(t);

    auto elapsed = std::chrono::steady_clock::now() - start;
    assert(elapsed < std::chrono::milliseconds(500));
    assert(getFormula(copy, CellName{1, size}.toString()).getResult()
           == size - 1);
}

void testCellToRawString(){
    assert(Cell().toRawString().empty());
    assert(Cell("5").toRawString() == "5");
    assert(Cell("0.1").toRawString() == "0.1");
    assert(Cell("hello world").toRawString() == "hello world");
    // Число без потерь: запись и обратное чтение дают то же значение
    assert(Cell(Cell("-1.5e-7").toRawString()).getNumber() == -1.5e-7);

    Table t("test", 2, 2);
    t.setFormulaCell("B1", "=sum(A1:A2)");
    const Cell& formula = t.getCellByStrName("B1");
    assert(formula.toRawString() == "=sum(A1:A2)");
}

void testTableEquality(){
    Table first("t", 2, 2);
    first.setCell("A1", "1");
    first.setFormulaCell("B1", "=sum(A1:A1)");
    Table second(first);
    assert(first == second);
    assert(!(first != second));

    second.setCell("A2", "x");
    assert(first != second);

    Table otherSize(first);
    otherSize.changeTableSize(3, 2);
    assert(first != otherSize);

    Table otherName("other", 2, 2);
    otherName.setCell("A1", "1");
    otherName.setFormulaCell("B1", "=sum(A1:A1)");
    assert(first != otherName);

    // Одинаковый текст, но разный тип ячейки
    Table textInstead(first);
    textInstead.setCell("B1", "=sum(A1:A1)");
    assert(first != textInstead);
}


// DateTime

void testDateTimeConstructors(){
    DateTime defaultDate;
    assert(defaultDate.toString() == "1970-01-01 00:00:00");

    DateTime date(2024, 2, 29, 23, 59, 58);
    assert(date.getYear() == 2024);
    assert(date.getMonth() == 2);
    assert(date.getDay() == 29);
    assert(date.getHour() == 23);
    assert(date.getMinute() == 59);
    assert(date.getSecond() == 58);

    DateTime copy(date);
    assert(copy == date);
    DateTime assigned;
    assigned = date;
    assert(assigned == date);

    assert(DateTime::now().getYear() >= 2024);

    const int incorrectDates[][6] = {
        {2023, 2, 29, 0, 0, 0}, {1900, 2, 29, 0, 0, 0},
        {2024, 13, 1, 0, 0, 0}, {2024, 0, 1, 0, 0, 0},
        {2024, 4, 31, 0, 0, 0}, {2024, 1, 0, 0, 0, 0},
        {2024, 1, 1, 24, 0, 0}, {2024, 1, 1, -1, 0, 0},
        {2024, 1, 1, 0, 60, 0}, {2024, 1, 1, 0, -1, 0},
        {2024, 1, 1, 0, 0, 60}, {2024, 1, 1, 0, 0, -1},
        {999, 1, 1, 0, 0, 0}, {10000, 1, 1, 0, 0, 0}
    };
    for (const auto& d : incorrectDates){
        assert(throwsException<std::invalid_argument>([&](){
            DateTime(d[0], d[1], d[2], d[3], d[4], d[5]);
        }));
    }
}

void testDateTimeStrings(){
    DateTime date(2026, 1, 5, 9, 3, 7);
    assert(date.toString() == "2026-01-05 09:03:07");
    assert(DateTime::fromString(date.toString()) == date);

    const std::vector<std::string> incorrectTexts = {
        "", "garbage", "2026-01-05", "2026/01/05 09:03:07",
        "2026-13-01 00:00:00", "2026-01-05 09:03:07x"
    };
    for (const std::string& text : incorrectTexts){
        assert(throwsException<std::invalid_argument>([&](){
            DateTime::fromString(text);
        }));
    }
}

void testDateTimeNextSecond(){
    DateTime simple(2026, 1, 1, 0, 0, 0);
    assert(simple.nextSecond().toString() == "2026-01-01 00:00:01");

    DateTime endOfMinute(2026, 1, 1, 0, 0, 59);
    assert(endOfMinute.nextSecond().toString() == "2026-01-01 00:01:00");

    DateTime endOfHour(2026, 1, 1, 0, 59, 59);
    assert(endOfHour.nextSecond().toString() == "2026-01-01 01:00:00");

    DateTime leapDay(2024, 2, 28, 23, 59, 59);
    assert(leapDay.nextSecond().toString() == "2024-02-29 00:00:00");

    DateTime endOfMonth(2024, 2, 29, 23, 59, 59);
    assert(endOfMonth.nextSecond().toString() == "2024-03-01 00:00:00");

    DateTime endOfYear(2023, 12, 31, 23, 59, 59);
    assert(endOfYear.nextSecond().toString() == "2024-01-01 00:00:00");

    DateTime last(9999, 12, 31, 23, 59, 59);
    assert(throwsException<std::out_of_range>([&](){ last.nextSecond(); }));
}

void testDateTimeCompare(){
    DateTime earlier(2026, 1, 1, 0, 0, 0);
    DateTime later(2026, 1, 1, 0, 0, 1);
    DateTime nextYear(2027, 1, 1, 0, 0, 0);
    assert(earlier < later);
    assert(later < nextYear);
    assert(!(later < earlier));
    assert(!(earlier < earlier));
    assert(earlier != later);
    assert(earlier == DateTime(2026, 1, 1, 0, 0, 0));
}

void testDateTimeStream(){
    DateTime date(2026, 3, 4, 5, 6, 7);
    std::stringstream stream;
    stream << date;
    DateTime loaded;
    stream >> loaded;
    assert(stream);
    assert(loaded == date);

    // Неверная дата: ошибка чтения, значение не меняется
    std::stringstream incorrect("2026-99-01 00:00:00");
    incorrect >> loaded;
    assert(!incorrect);
    assert(loaded == date);

    std::stringstream empty("");
    empty >> loaded;
    assert(!empty);
}


// BinaryTree

using IntTree = BinaryTree<int, std::string>;

// Ключи 50, 30, 70, 20, 40, 60, 80, 65
IntTree makeIntTree(){
    IntTree tree;
    const int keys[] = {50, 30, 70, 20, 40, 60, 80, 65};
    for (int key : keys){
        tree.addNode(key, "v" + std::to_string(key));
    }
    return tree;
}

// Ключи в порядке обхода
std::string collectKeys(const IntTree& tree){
    std::string keys;
    tree.forEach([&](const int& key, const std::string&){
        keys += std::to_string(key) + " ";
    });
    return keys;
}

void testTreeAddAndAccess(){
    IntTree tree;
    assert(tree.getSize() == 0);
    assert(!tree.isKeyExist(1));

    tree.addNode(2, "two");
    tree << std::make_pair(1, std::string("one"))
         << std::make_pair(3, std::string("three"));
    assert(tree.getSize() == 3);
    assert(tree.isKeyExist(1) && tree.isKeyExist(2) && tree.isKeyExist(3));
    assert(tree[1] == "one");

    tree[1] = "first";
    assert(tree[1] == "first");

    const IntTree& constTree = tree;
    assert(constTree[3] == "three");

    // Повтор ключа не меняет коллекцию
    assert(throwsException<std::invalid_argument>([&](){
        tree.addNode(2, "again");
    }));
    assert(tree[2] == "two");
    assert(tree.getSize() == 3);

    assert(throwsException<std::out_of_range>([&](){ tree[10]; }));
    assert(throwsException<std::out_of_range>([&](){ constTree[10]; }));
}

void testTreeOrder(){
    assert(collectKeys(makeIntTree()) == "20 30 40 50 60 65 70 80 ");
    assert(collectKeys(IntTree()).empty());
}

void testTreeRemove(){
    IntTree tree = makeIntTree();
    const bool removedMissing = !tree.remove(100);
    assert(removedMissing);
    assert(tree.getSize() == 8);

    const bool removedLeaf = tree.remove(20);    // лист
    assert(removedLeaf);
    const bool removed60 = tree.remove(60);    // только правый потомок
    assert(removed60);
    const bool removed30 = tree.remove(30);
    // только правый потомок после удаления 20
    assert(removed30);
    const bool removedRoot = tree.remove(50);    // корень с двумя потомками
    assert(removedRoot);
    assert(collectKeys(tree) == "40 65 70 80 ");
    assert(tree.getSize() == 4);
    assert(!tree.isKeyExist(50));

    // Преемник лежит глубже в правом поддереве
    IntTree deep = makeIntTree();
    const bool removedDeep = deep.remove(50);
    assert(removedDeep);
    assert(collectKeys(deep) == "20 30 40 60 65 70 80 ");
    assert(deep[60] == "v60");

    // Преемник - сам правый потомок удаляемого узла
    IntTree small;
    small.addNode(2, "two");
    small.addNode(1, "one");
    small.addNode(3, "three");
    const bool removedSmall = small.remove(2);
    assert(removedSmall);
    assert(collectKeys(small) == "1 3 ");

    // Только левый потомок
    IntTree leftOnly;
    leftOnly.addNode(2, "two");
    leftOnly.addNode(1, "one");
    const bool removedLeft = leftOnly.remove(2);
    assert(removedLeft);
    assert(collectKeys(leftOnly) == "1 ");

    // Удаление всех элементов
    IntTree all = makeIntTree();
    const int keys[] = {65, 50, 80, 20, 70, 30, 40, 60};
    for (int key : keys){
        const bool removed = all.remove(key);
        assert(removed);
    }
    assert(all.getSize() == 0);
    assert(collectKeys(all).empty());
}

void testTreeClear(){
    IntTree tree = makeIntTree();
    tree.clearAll();
    assert(tree.getSize() == 0);
    assert(!tree.isKeyExist(50));
    tree.addNode(1, "one");
    assert(tree.getSize() == 1);
}

void testTreeCopy(){
    IntTree original = makeIntTree();
    IntTree copy(original);
    copy[50] = "changed";
    copy.remove(20);
    assert(original[50] == "v50");
    assert(original.isKeyExist(20));
    assert(copy.getSize() == 7);

    IntTree assigned;
    assigned.addNode(1, "one");
    assigned = original;
    assert(assigned == original);
    assert(!assigned.isKeyExist(1));

    // Самоприсваивание не портит данные
    IntTree& sameTree = assigned;
    assigned = sameTree;
    assert(assigned.getSize() == 8);
    assert(assigned == original);
}

void testTreeCopyFailure(){
    struct Value {
        bool& fail;
        int& live;
        explicit Value(bool& fail, int& live) : fail(fail), live(live){
            ++live;
        }
        Value(const Value& source) : fail(source.fail), live(source.live){
            if (fail) throw std::runtime_error("Copy failed");
            ++live;
        }
        ~Value(){ --live; }
    };

    bool rootFails = false;
    bool childFails = false;
    int live = 0;
    {
        Value root(rootFails, live);
        Value child(childFails, live);
        BinaryTree<int, Value> tree;
        tree.addNode(2, root);
        tree.addNode(1, child);
        childFails = true;
        const bool rejected = throwsException<std::runtime_error>([&](){
            BinaryTree<int, Value> copy(tree);
        });
        assert(rejected && live == 4 && tree.getSize() == 2);
    }
    assert(live == 0);
}

void testTreeEquality(){
    IntTree first = makeIntTree();
    IntTree second = makeIntTree();
    assert(first == second);

    second[65] = "other";
    assert(!(first == second));

    IntTree smaller = makeIntTree();
    smaller.remove(65);
    assert(!(first == smaller));

    IntTree otherKey = makeIntTree();
    otherKey.remove(65);
    otherKey.addNode(66, "v65");
    assert(first == otherKey);
    assert(otherKey == first);

    IntTree duplicates;
    duplicates.addNode(1, "same");
    duplicates.addNode(2, "same");
    IntTree mixed;
    mixed.addNode(3, "same");
    mixed.addNode(4, "different");
    assert(!(duplicates == mixed));
    assert(!(mixed == duplicates));
    const IntTree common = duplicates && mixed;
    assert(common.getSize() == 1);
    assert(common[1] == "same");
}

void testTreeIntersection(){
    IntTree first = makeIntTree();
    IntTree second;
    second.addNode(20, "v20");          // общий
    second.addNode(50, "different");    // ключ общий, значение нет
    second.addNode(66, "v65");          // общий
    second.addNode(99, "v99");          // только во второй

    IntTree common = first && second;
    assert(common.getSize() == 2);
    assert(collectKeys(common) == "20 65 ");

    assert((first && IntTree()).getSize() == 0);
}

void testTreeFiles(){
    const std::string path = "test_tree.txt";
    IntTree tree = makeIntTree();
    tree.saveToFile(path);

    IntTree loaded;
    loaded.addNode(1, "old");
    loaded.loadFromFile(path);
    assert(loaded == tree);
    std::remove(path.c_str());

    IntTree empty;
    empty.saveToFile(path);
    loaded.loadFromFile(path);
    assert(loaded.getSize() == 0);
    std::remove(path.c_str());
}


// Сохранение таблиц и коллекции таблиц

Table makeSampleTable(){
    Table t("Budget for May", 3, 3);
    t.setCell("A1", "2");
    t.setCell("A2", "0.1");
    t.setCell("A3", "text with  spaces");
    t.setFormulaCell("B1", "=sum(A1:A2)");
    t.setFormulaCell("B2", "=sum(A1:A3)");
    t.setFormulaCell("C1", "=sum(C1:C2)");
    return t;
}

void testTableStream(){
    Table table = makeSampleTable();
    std::stringstream stream;
    stream << table;

    Table loaded;
    stream >> loaded;
    assert(stream);
    assert(loaded == table);
    assert(loaded.getName() == "Budget for May");
    assert(getFormula(loaded, "B1").getResult() == 2.1);
    assert(getFormula(loaded, "B2").hasError());
    assert(getFormula(loaded, "C1").getErrorMessage()
           == "Circular reference");

    Table empty("", 1, 1);
    std::stringstream emptyStream;
    emptyStream << empty;
    Table loadedEmpty;
    emptyStream >> loadedEmpty;
    assert(emptyStream);
    assert(loadedEmpty == empty);

    std::stringstream defaultStream;
    defaultStream << Table();
    defaultStream >> loadedEmpty;
    assert(defaultStream && loadedEmpty == Table());
}

void testTableBoundsAndFormulaReload(){
    assert(throwsException<std::length_error>([](){
        Table oversized("oversized", 65536, 65536);
    }));
    assert(throwsException<std::out_of_range>([](){
        CellName::fromString("ZZZZZZZZZZ1");
    }));

    Table source("resize and reload", 3, 2);
    source.setCell("A1", "2");
    source.setFormulaCell("B1", "=sum(A1:A3)");
    source.changeTableSize(2, 2);

    std::stringstream stream;
    stream << source;
    Table loaded;
    stream >> loaded;
    assert(stream && loaded == source);
    assert(getFormula(loaded, "B1").hasError());
    loaded.changeTableSize(3, 2);
    assert(getFormula(loaded, "B1").getResult() == 2);

    Table open("open range", 2, 2);
    open.setCell("A2", "1");
    open.setFormulaCell("B1", "=sum(A2:)");
    open.changeTableSize(3, 2);
    open.setCell("A3", "2");
    assert(getFormula(open, "B1").getResult() == 3);
    std::stringstream roundTrip;
    roundTrip << open;
    roundTrip >> loaded;
    assert(roundTrip && loaded == open);
    assert(getFormula(loaded, "B1").getResult() == 3);

    assert(throwsException<std::invalid_argument>([&](){
        open.setCell("A1", "first\nsecond");
    }));
    assert(throwsException<std::invalid_argument>([](){
        Table table("first\rsecond", 1, 1);
    }));
    assert(throwsException<std::length_error>([&](){
        open.changeTableSize(30000, 30000);
    }));
    assert(throwsException<std::invalid_argument>([](){
        DateTime::fromString("2026-1-2 3:4:5");
    }));

    FormulaCell formula("=sum(A2:A3)", open);
    Cell& base = formula;
    assert(throwsException<std::logic_error>([&](){ base.updateValue("x"); }));
    assert(throwsException<std::logic_error>([&](){ base = Cell("x"); }));
    assert(formula.getResult() == 3);
    FormulaCell assigned;
    assigned = formula;
    assert(assigned.getResult() == 3);

    Cell value("temporary");
    value = Cell("4");
    assert(value.getNumber() == 4);

    Table tiny("tiny", 1, 1);
    assigned.recalculate(tiny);
    assert(assigned.hasError());

    open.setCell("A2", "inf");
    assert(!open.getCellByStrName("A2").isNumber());
    open.setCell("A2", "1e308");
    open.setCell("A3", "1e308");
    assert(getFormula(open, "B1").hasError());
}

void testTableStreamErrors(){
    const std::vector<std::string> incorrectTables = {
        "", "WRONG 1 1 0\nname\n", "TABLE 0 1 0\nname\n",
        "TABLE 0 0 0\nname\n", "TABLE 1 1 -1\nname\n", "TABLE 1 1 1\nname\n",
        "TABLE 1 1 1\nname\nA1 X 5\n", "TABLE 1 1 1\nname\nB9 V 5\n",
        "TABLE 1 1 1\nname\nA1 F =bad\n",
        "TABLE 1 1 1\nname\nA1 V5\n",
        "TABLE 1 2 2\nname\nA1 V 1\na01 V 2\n"
    };
    for (const std::string& text : incorrectTables){
        std::stringstream stream(text);
        Table table("unchanged", 1, 1);
        stream >> table;
        assert(!stream);
        assert(table.getName() == "unchanged");
    }
}

void writeFile(const std::string& path, const std::string& text){
    std::ofstream out(path);
    out << text;
}

void testBookFiles(){
    const std::string path = "test_book.txt";
    BinaryTree<DateTime, Table> book;
    book.addNode(DateTime(2026, 1, 1, 10, 0, 0), makeSampleTable());
    book.addNode(DateTime(2026, 1, 2, 10, 0, 0), Table("second", 1, 1));
    book.saveToFile(path);

    BinaryTree<DateTime, Table> loaded;
    loaded.loadFromFile(path);
    assert(loaded == book);
    assert(loaded.getSize() == 2);
    assert(loaded[DateTime(2026, 1, 1, 10, 0, 0)] == makeSampleTable());
    const DateTime secondKey(2026, 1, 2, 10, 0, 0);
    assert(loaded[secondKey] == Table("second", 1, 1));

    // Ошибка в файле: исключение, коллекция без изменений
    const std::vector<std::string> incorrectFiles = {
        "", "WRONG 1\n", "BINARY_TREE x\n",
        "BINARY_TREE -1\n", "BINARY_TREE 0\nextra\n",
        "BINARY_TREE 1\n2026-01-01 10:00:00\n",
        "BINARY_TREE 1\nnot-a-date here\nTABLE 1 1 0\nn\n",
        "BINARY_TREE 2\n2026-01-01 10:00:00\nTABLE 1 1 0\na\n"
        "2026-01-01 10:00:00\nTABLE 1 1 0\nb\n"
    };
    for (const std::string& text : incorrectFiles){
        writeFile(path, text);
        assert(throwsException<std::exception>([&](){
            loaded.loadFromFile(path);
        }));
        assert(loaded == book);
    }
    std::remove(path.c_str());

    assert(throwsException<std::runtime_error>([&](){
        loaded.loadFromFile("no_such_file.txt");
    }));
    assert(throwsException<std::runtime_error>([&](){
        book.saveToFile("no_such_dir/book.txt");
    }));
}

// Общие таблицы двух коллекций
void testBookIntersection(){
    BinaryTree<DateTime, Table> first;
    BinaryTree<DateTime, Table> second;
    DateTime key(2026, 1, 1, 0, 0, 0);
    DateTime otherKey(2026, 1, 2, 0, 0, 0);
    first.addNode(key, makeSampleTable());
    first.addNode(otherKey, Table("only first", 1, 1));
    second.addNode(otherKey, makeSampleTable());

    BinaryTree<DateTime, Table> common = first && second;
    assert(common.getSize() == 1);
    assert(common[key] == makeSampleTable());
    assert(!common.isKeyExist(otherKey));
    assert(common == second);
    assert(!(first == second));

    // Same save and reload operations as in MainWindow.
    const std::string path = "test_book_intersection.txt";
    common.saveToFile(path);
    BinaryTree<DateTime, Table> loaded;
    loaded.loadFromFile(path);
    std::remove(path.c_str());
    assert(loaded == second);
    assert(loaded[key] == makeSampleTable());
}


// Вспомогательные функции интерфейса

void testDigitsToLetters(){
    assert(digitsToLetters(1) == "A");
    assert(digitsToLetters(26) == "Z");
    assert(digitsToLetters(27) == "AA");
}


// Запускает консоль с заданным вводом и возвращает весь её вывод
std::string runConsoleWithInput(const std::string& inputText) {
    std::istringstream input(inputText);
    std::ostringstream output;

    std::streambuf* oldCin = std::cin.rdbuf(input.rdbuf());
    std::streambuf* oldCout = std::cout.rdbuf(output.rdbuf());
    std::streambuf* oldCerr = std::cerr.rdbuf(output.rdbuf());

    runConsoleInterface();

    std::cin.rdbuf(oldCin);
    std::cout.rdbuf(oldCout);
    std::cerr.rdbuf(oldCerr);
    std::cin.clear();

    return output.str();
}

void testConsoleCommands() {
    std::string out = runConsoleWithInput(
        "2\n2\nT\n"
        "1\nA1\n2\n"
        "1\nA2\nabc\n"
        "2\nB1\n=sum(A1:A1)\n"
        "2\nB2\n=sum(A2:A2)\n"
        "4\nB1\n"
        "4\nB2\n"
        "4\nA1\n"
        "4\nA2\n"
        "5\n3\n3\n"
        "3\n"
        "4\nC3\n"
        "6\n"
        "99\n"
        "12abc\n"
        "0\n");
    assert(out.find("Result: 2") != std::string::npos);
    assert(out.find("Range:   A2:A2") != std::string::npos);
    assert(out.find("Error: Cell A2 is not a number") != std::string::npos);
    assert(out.find("Value: abc") != std::string::npos);
    assert(out.find("#ERR") != std::string::npos);
    assert(out.find("Value: (empty)") != std::string::npos);
    assert(out.find("Memory usage") != std::string::npos);
    assert(out.find("Unknown command") != std::string::npos);
    assert(out.find("Invalid number") != std::string::npos);
}

void testConsoleIncorrectInput() {
    std::string out = runConsoleWithInput(
        "0\n2\nT\n"
        "2\n2\nT\n"
        "1\nZ9\n1\n"
        "2\nA1\n=max(A1:A2)\n"
        "4\n1A\n"
        "5\n0\n0\n"
        "0\n");
    assert(out.find("Negative or zero table size") != std::string::npos);
    assert(out.find("out of range") != std::string::npos);
    assert(out.find("Incorrect formula") != std::string::npos);
    assert(out.find("Invalid cell name") != std::string::npos);
    assert(out.find("Incorrect value of rows") != std::string::npos);
}

void testConsoleCollection() {
    const auto out = runConsoleWithInput(
        "2\n2\nFirst\n"
        "1\nA1\n11\n"
        "8\n2\n2\nSecond\n"
        "1\nA1\n22\n"
        "7\n"
        "9\n9\n"
        "4\nA1\n"
        "9\n1\n"
        "4\nA1\n"
        "10\n2\nn\n"
        "9\n2\n"
        "10\n1\ny\n"
        "4\nA1\n"
        "10\n1\ny\n"
        "3\n7\n9\n10\n"
        "8\n1\n1\nThird\n"
        "4\nA1\n"
        "0\n");

    assert(out.find("1 - First [") != std::string::npos);
    assert(out.find("2 - Second [") != std::string::npos);
    const auto first = out.find("Selected: First");
    const auto second = out.find("Selected: Second");
    assert(first != std::string::npos && second > first
           && second != std::string::npos);
    assert(out.find("Value: 11", first) < second);
    const auto deleted = out.find("Table deleted.", second);
    assert(deleted != std::string::npos);
    assert(out.find("Value: 22", deleted) != std::string::npos);
    assert(out.find("Invalid table number.") != std::string::npos);
    assert(out.find("Select or create a table first.") != std::string::npos);
    assert(out.find("No tables.") != std::string::npos);
    assert(out.find("Value: (empty)") != std::string::npos);

    const auto failedCreate = runConsoleWithInput(
        "1\n1\nFirst\n8\n0\n1\nInvalid\n7\n9\n");
    assert(failedCreate.find("Negative or zero table size")
           != std::string::npos);
    assert(failedCreate.find("1 - First [") != std::string::npos);
    assert(failedCreate.find("2 - Invalid [") == std::string::npos);
}

void testConsoleEndOfInput() {
    // Консоль дошла до меню и завершилась, не зациклившись
    std::string out = runConsoleWithInput("2\n2\nT\n");
    assert(out.find("MENU") != std::string::npos);

    out = runConsoleWithInput("");
    assert(out.find("Error") != std::string::npos);
}


void runTests() {
    testEmpty();
    testText();
    testCopyNumber();
    testSetNumber();
    testOutOfRange();
    testUpdateValue();
    testCellClone();
    testCellTypeDependentMethods();

    testFormulaCellDefault();
    testFormulaCellGetters();
    testFormulaCellRangeVariants();
    testFormulaCellParseErrors();
    testFormulaCellEmptyRange();

    testCellNameFromString();
    testCellNameToString();

    testTableConstructors();
    testTableSetCell();
    testTableOperations();
    testTableFormulaChain();
    testTableCircularReference();
    testTableChangeSize();
    testTableCopy();
    testTablePerformance();
    testCellToRawString();
    testTableEquality();

    testDateTimeConstructors();
    testDateTimeStrings();
    testDateTimeNextSecond();
    testDateTimeCompare();
    testDateTimeStream();

    testTreeAddAndAccess();
    testTreeOrder();
    testTreeRemove();
    testTreeClear();
    testTreeCopy();
    testTreeCopyFailure();
    testTreeEquality();
    testTreeIntersection();
    testTreeFiles();

    testTableStream();
    testTableStreamErrors();
    testTableBoundsAndFormulaReload();
    testBookFiles();
    testBookIntersection();

    testDigitsToLetters();

    testConsoleCommands();
    testConsoleIncorrectInput();
    testConsoleCollection();
    testConsoleEndOfInput();

    std::cout << "All tests passed successfully!\n";
    printMemoryUsage();
}

#endif // RUN_TESTS


int readInt(const std::string& prompt) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) return 0;

        std::istringstream input(line);
        int value;
        if ((input >> value) && (input >> std::ws).eof()) return value;
        // Ввод закончился, возвращаем 0
        std::cerr << "Invalid number. Try again.\n";
    }
}

std::string readLine(const std::string& prompt) {
    std::string value;
    std::cout << prompt;
    std::getline(std::cin, value);
    return value;
}

void printMenu() {
    std::cout << "           MENU\n"
              << "1 - Set value\n"
              << "2 - Set formula\n"
              << "3 - Print table\n"
              << "4 - Print cell\n"
              << "5 - Change table size\n"
              << "6 - Memory usage\n"
              << "7 - List tables\n"
              << "8 - Create table\n"
              << "9 - Select table\n"
              << "10 - Delete table\n"
              << "0 - Exit\n"
              << "> ";
}

void handleSetValue(Table& table) {
    std::string cellId = readLine("Cell (e.g. A1): ");
    std::string value = readLine("Value: ");
    try {
        table.setCell(cellId, value);
        std::cout << "OK.\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
    }
}

void handleSetFormula(Table& table) {
    std::string cellId = readLine("Cell (e.g. A3): ");
    std::string formula = readLine("Formula (e.g. =sum(A1:A2)): ");
    try {
        table.setFormulaCell(cellId, formula);
        std::cout << "OK.\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
    }
}

void handlePrintCell(const Table& table) {
    std::string cellId = readLine("Cell (e.g. A1): ");
    try {
        printCell(table.getCellByStrName(cellId));
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
    }
}

void handleChangeSize(Table& table) {
    int rows = readInt("New rows: ");
    int cols = readInt("New cols: ");
    try {
        table.changeTableSize(rows, cols);
        std::cout << "OK.\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
    }
}

namespace {

using ConsoleTables = BinaryTree<DateTime, Table>;

std::optional<DateTime> createConsoleTable(ConsoleTables& tables) {
    const int rows = readInt("Rows: ");
    const int cols = readInt("Cols: ");
    const std::string name = readLine("Table name: ");
    try {
        const Table table(name, rows, cols);
        DateTime key = DateTime::now();
        while (tables.isKeyExist(key)) {
            key = key.nextSecond();
        }
        tables.addNode(key, table);
        return key;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return std::nullopt;
    }
}

std::vector<DateTime> listConsoleTables(
    const ConsoleTables& tables, const std::optional<DateTime>& selected) {
    std::vector<DateTime> keys;
    if (tables.getSize() == 0) {
        std::cout << "No tables.\n";
        return keys;
    }

    tables.forEach([&](const DateTime& key, const Table& table) {
        keys.push_back(key);
        std::cout << keys.size() << " - " << table.getName()
                  << " [" << key.toString() << ']';
        if (selected && key == *selected) std::cout << " (selected)";
        std::cout << '\n';
    });
    return keys;
}

void chooseConsoleTable(ConsoleTables& tables,
    std::optional<DateTime>& selected, bool remove) {
    const auto keys = listConsoleTables(tables, selected);
    if (keys.empty()) return;

    const int number = readInt("Table number (0 - cancel): ");
    if (number == 0) return;
    if (number < 0 || static_cast<size_t>(number) > keys.size()) {
        std::cerr << "Invalid table number.\n";
        return;
    }

    const DateTime& key = keys[number - 1];
    if (remove) {
        if (readLine("Delete table? (y/N): ") != "y") return;
        tables.remove(key);
        if (selected && key == *selected) selected.reset();
        std::cout << "Table deleted.\n";
    } else {
        selected = key;
        std::cout << "Selected: " << tables[key].getName() << '\n';
    }
}

}  // namespace

void runConsoleInterface() {
    ConsoleTables tables;
    auto selected = createConsoleTable(tables);
    while (!selected && !std::cin.eof()) {
        selected = createConsoleTable(tables);
    }
    if (!selected) return;

    while (true) {
        printMenu();
        const int choice = readInt("");
        Table* table = selected ? &tables[*selected] : nullptr;
        if (!table && choice >= 1 && choice <= 5) {
            std::cerr << "Select or create a table first.\n";
            continue;
        }

        switch (choice) {
            case 1: handleSetValue(*table); break;
            case 2: handleSetFormula(*table); break;
            case 3: drawTable(*table); break;
            case 4: handlePrintCell(*table); break;
            case 5: handleChangeSize(*table); break;
            case 6: printMemoryUsage(); break;
            case 7: listConsoleTables(tables, selected); break;
            case 8:
                if (const auto key = createConsoleTable(tables)) {
                    selected = key;
                    std::cout << "Table created and selected.\n";
                }
                break;
            case 9: chooseConsoleTable(tables, selected, false); break;
            case 10: chooseConsoleTable(tables, selected, true); break;
            case 0: return;
            default: std::cerr << "Unknown command.\n";
        }
    }
}


int main(int argc, char* argv[]) {
#ifdef RUN_TESTS
    runTests();
#else
    if (argc == 2) {
        const std::string mode = argv[1];
        if (mode == "--console") {
            runConsoleInterface();
            return 0;
        }
        if (mode == "--gui") {
            FreeConsole();
            QApplication app(argc, argv);
            MainWindow window;
            window.show();
            return app.exec();
        }
    }
    std::cerr << "Usage: etable.exe --console | --gui\n";
    return argc == 1 ? 0 : 1;
#endif

    return 0;
}
