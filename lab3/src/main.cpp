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

#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <chrono>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>

#ifdef CONSOLE_MODE
void runConsoleInterface();
#endif

#if defined(RUN_TESTS) || defined(CONSOLE_MODE)
namespace{
    std::string digitsToLetters(int col){
        std::string name = CellName{1, col}.toString();
        return name.substr(0, name.size() - 1);
    }

#ifdef CONSOLE_MODE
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
#endif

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
#endif


#ifdef RUN_TESTS
#include <cassert>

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


// Вспомогательные функции интерфейса

void testDigitsToLetters(){
    assert(digitsToLetters(1) == "A");
    assert(digitsToLetters(26) == "Z");
    assert(digitsToLetters(27) == "AA");
}

#if defined(CONSOLE_MODE)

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
        "abc\n"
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

void testConsoleEndOfInput() {
    // Консоль дошла до меню и завершилась, не зациклившись
    std::string out = runConsoleWithInput("2\n2\nT\n");
    assert(out.find("MENU") != std::string::npos);

    out = runConsoleWithInput("");
    assert(out.find("Error") != std::string::npos);
}

#endif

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

    testDigitsToLetters();

#if defined(CONSOLE_MODE)
    testConsoleCommands();
    testConsoleIncorrectInput();
    testConsoleEndOfInput();
#endif

    std::cout << "All tests passed successfully!\n";
    printMemoryUsage();
}

#endif // RUN_TESTS

#ifdef CONSOLE_MODE

int readInt(const std::string& prompt) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        // Ввод закончился, возвращаем 0
        if (std::cin.eof()) return 0;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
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

void runConsoleInterface() {
    Table table;
    while (true) {
        int rows = readInt("Rows: ");
        int cols = readInt("Cols: ");
        std::string name = readLine("Table name: ");
        try {
            table = Table(name, rows, cols);
            break;
        } catch (const std::invalid_argument& e) {
            std::cerr << "Error: " << e.what() << '\n';
            if (std::cin.eof()) return;
        }
    }

    while (true) {
        printMenu();
        int choice = readInt("");

        switch (choice) {
            case 1: handleSetValue(table); break;
            case 2: handleSetFormula(table); break;
            case 3: drawTable(table); break;
            case 4: handlePrintCell(table); break;
            case 5: handleChangeSize(table); break;
            case 6: printMemoryUsage(); break;
            case 0: return;
            default: std::cerr << "Unknown command.\n";
        }
    }
}

#endif

int main() {
#ifdef RUN_TESTS
    runTests();
#elif defined(CONSOLE_MODE)
    runConsoleInterface();
#else
    std::cout << "Define RUN_TESTS or CONSOLE_MODE.\n";
#endif

    return 0;
}
