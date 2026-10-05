/**
 * @file main.cpp
 * @brief Точка входа: тесты или консольный интерфейс
 * @author Kapustin Roman (rosekapustin@edu.hse.ru)
 * @date 2026-09-19
 */

#include "cell.h"
#include "formulaCell.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#ifdef CONSOLE_MODE
void runConsoleInterface();
#endif

bool isLatinLetter(const char& c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

CellName translateCellName(const std::string& name) {
    int i = 0;
    int col = 0;
    while (i < static_cast<int>(name.size()) && isLatinLetter(name[i])) {
        col = col * 26 + (std::toupper(name[i]) - 'A' + 1);
        ++i;
    }
    if (i == 0) {
        throw std::invalid_argument("Invalid cell name: " + name);
    }
    std::string name2 = name.substr(i);
    int row = std::stoi(name2);
    if (row < 1) {
        throw std::invalid_argument("Row must be >= 1");
    }
    return {row, col};
}

void parseFormula(const std::string& formula,
                  Operation& op, CellName& from, CellName& to) {
    std::size_t size = formula.size();
    if (size == 0 || formula.find(' ') != std::string::npos ||
        std::count(formula.begin(), formula.end(), '(') != 1 ||
        std::count(formula.begin(), formula.end(), ')') != 1 ||
        formula.find(")") != size - 1) {
        throw std::invalid_argument("Incorrect formula");
    }

    if (formula.find("sum(") == std::string::npos &&
        formula.find("avg(") == std::string::npos &&
        formula.find("multi(") == std::string::npos) {
        throw std::invalid_argument("Incorrect formula");
    }

    if (formula.find("sum(") != std::string::npos) {
        op = Operation::sumCells;
    } else if (formula.find("avg(") != std::string::npos) {
        op = Operation::averageCells;
    } else {
        op = Operation::multipleCells;
    }

    int bracket_index = formula.find("(");
    int colon_index = formula.find(":");
    if (colon_index == bracket_index + 1) {
        from = {1, 1};
        to = translateCellName(
            formula.substr(colon_index + 1, size - colon_index - 1));
    } else if (colon_index == size - 2) {
        from = translateCellName(
            formula.substr(bracket_index + 1,
                           colon_index - bracket_index - 1));
        to = {1, 1};
    } else {
        from = translateCellName(
            formula.substr(bracket_index + 1,
                           colon_index - bracket_index - 1));
        to = translateCellName(
            formula.substr(colon_index + 1, size - colon_index - 1));
    }
}

void printCell(const Cell& cell) {
    if (cell.getType() == CellType::kFormula) {
        const auto& fc = static_cast<const FormulaCell&>(cell);
        std::cout << "Formula: " << fc.getFormula() << '\n';
        std::cout << "Range:   " << fc.getStartCell().row << ","
                  << fc.getStartCell().column << " - "
                  << fc.getEndCell().row << ","
                  << fc.getEndCell().column << '\n';
        fc.printResult(std::cout);
    } else if (cell.isEmpty()) {
        std::cout << "Value: (empty)\n";
    } else if (cell.isNumber()) {
        std::cout << "Value: " << cell.getNumber() << '\n';
    } else {
        std::cout << "Value: " << cell.getText() << '\n';
    }
}

#ifdef RUN_TESTS

#include <cassert>

void testEmpty() {
    Cell cell;
    assert(cell.isEmpty());
    assert(!cell.isNumber());
}

void testEmptyString() {
    Cell cell("");
    assert(cell.isEmpty());
}

void testText() {
    Cell cell("This is text.");
    Cell cellTextLikeNum("123 4");
    assert(!cell.isEmpty());
    assert(!cell.isNumber());
    assert(cell.getText() == "This is text.");
    assert(cellTextLikeNum.getText() == "123 4");
}

void testCopyText() {
    Cell cell0("Parent");
    Cell cell1(cell0);
    assert(!cell1.isEmpty());
    assert(!cell1.isNumber());
    assert(cell1.getText() == "Parent");
    assert(cell0.getText() == "Parent");
}

void testCopyNumber() {
    Cell cell0(" 123 ");
    Cell cell1(cell0);
    assert(!cell1.isEmpty());
    assert(cell1.isNumber());
    assert(!cell0.isEmpty());
    assert(cell0.isNumber());
    assert(cell0.getNumber() == 123);
    assert(cell1.getNumber() == 123);
}

void testSetNumber() {
    Cell cellNum("12345");
    assert(cellNum.isNumber());
    assert(cellNum.getNumber() == 12345.0);

    Cell cellNegative("-12");
    assert(cellNegative.isNumber());
    assert(cellNegative.getNumber() == -12.0);

    Cell cellWithE("-1.5E+2");
    assert(cellWithE.isNumber());
    assert(cellWithE.getNumber() == -150.0);

    Cell cellWithNegDegreeE("1.5e-3");
    assert(cellWithNegDegreeE.isNumber());
    assert(cellWithNegDegreeE.getNumber() == 0.0015);

    Cell cellNumWithSpaces("  123   ");
    assert(cellNumWithSpaces.isNumber());
    assert(cellNumWithSpaces.getNumber() == 123.0);

    Cell cellBigNumber("1e100");
    assert(cellBigNumber.isNumber());
    assert(cellBigNumber.getNumber() == 1e100);
}

void testOutOfRange() {
    Cell cellUnvailableNum("1e400");
    assert(!cellUnvailableNum.isNumber() && !cellUnvailableNum.isEmpty());
    assert(cellUnvailableNum.getText() == "1e400");
}

void testGetNumber() {
    Cell c1("5");
    assert(c1.getNumber() == 5.0);

    Cell c2("-12");
    assert(c2.getNumber() == -12.0);

    Cell c3("3.14");
    assert(c3.getNumber() == 3.14);

    Cell c4("1.5e3");
    assert(c4.getNumber() == 1500.0);
}

void testGetText() {
    Cell cellText("123_2");
    assert(cellText.getText() == "123_2");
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

void testFormulaCellType() {
    FormulaCell fc;
    assert(fc.getType() == CellType::kFormula);
    assert(!fc.isEmpty());
}

void testFormulaCellGetters() {
    FormulaCell fc("sum(A1:A3)", {1, 1}, {3, 1}, Operation::sumCells);
    assert(fc.getStartCell().row == 1);
    assert(fc.getEndCell().row == 3);
    assert(fc.getFormula() == "sum(A1:A3)");
    assert(fc.getOperation() == Operation::sumCells);
}

void testFormulaCellSetters() {
    FormulaCell fc;
    fc.setStart({2, 2});
    fc.setEnd({5, 5});
    fc.setOperation(Operation::multipleCells);
    assert(fc.getStartCell().row == 2);
    assert(fc.getEndCell().column == 5);
}

void testFormulaCellResult() {
    FormulaCell fc;
    fc.setResult(60.0);
    std::ostringstream out;
    fc.printResult(out);
    assert(out.str() == "Result: 60\n");
}

void testFormulaCellError() {
    FormulaCell fc;
    fc.setError("Cell is not a number");
    std::ostringstream out;
    fc.printResult(out);
    assert(out.str() == "Error: Cell is not a number\n");
}

void testTranslateCellName() {
    assert(translateCellName("A1").row == 1);
    assert(translateCellName("A1").column == 1);
    assert(translateCellName("B3").column == 2);
    assert(translateCellName("AA1").column == 27);
}

void testParseFormula() {
    Operation op;
    CellName from, to;
    parseFormula("sum(A1:A3)", op, from, to);
    assert(op == Operation::sumCells);
    assert(from.row == 1 && to.row == 3);

    parseFormula("multi(B1:B5)", op, from, to);
    assert(op == Operation::multipleCells);
    assert(from.column == 2 && to.row == 5);

    parseFormula("avg(A1:C3)", op, from, to);
    assert(op == Operation::averageCells);
    assert(to.column == 3);
}

#if defined(CONSOLE_MODE)

void testConsoleSetValue() {
    std::istringstream input("1\n42\n3\n0\n");
    std::ostringstream output;

    std::streambuf* old_cin = std::cin.rdbuf(input.rdbuf());
    std::streambuf* old_cout = std::cout.rdbuf(output.rdbuf());

    runConsoleInterface();

    std::cin.rdbuf(old_cin);
    std::cout.rdbuf(old_cout);

    std::string out = output.str();
    assert(out.find("Value: 42") != std::string::npos);
    assert(out.find("Bye!") != std::string::npos);
}

void testConsoleFormulaResult() {
    std::istringstream input("2\nsum(A1:A3)\nr\n60\n3\n0\n");
    std::ostringstream output;

    std::streambuf* old_cin = std::cin.rdbuf(input.rdbuf());
    std::streambuf* old_cout = std::cout.rdbuf(output.rdbuf());

    runConsoleInterface();

    std::cin.rdbuf(old_cin);
    std::cout.rdbuf(old_cout);

    std::string out = output.str();
    assert(out.find("Formula: sum(A1:A3)") != std::string::npos);
    assert(out.find("Result: 60") != std::string::npos);
}

void testConsoleFormulaError() {
    std::istringstream input("2\nsum(A1:A3)\ne\nCell is not a number\n3\n0\n");
    std::ostringstream output;

    std::streambuf* old_cin = std::cin.rdbuf(input.rdbuf());
    std::streambuf* old_cout = std::cout.rdbuf(output.rdbuf());

    runConsoleInterface();

    std::cin.rdbuf(old_cin);
    std::cout.rdbuf(old_cout);

    std::string out = output.str();
    assert(out.find("Error: Cell is not a number") != std::string::npos);
}

void testConsoleUnknownCommand() {
    std::istringstream input("99\n0\n");
    std::ostringstream output;

    std::streambuf* old_cin = std::cin.rdbuf(input.rdbuf());
    std::streambuf* old_cout = std::cout.rdbuf(output.rdbuf());

    runConsoleInterface();

    std::cin.rdbuf(old_cin);
    std::cout.rdbuf(old_cout);

    std::string out = output.str();
    assert(out.find("Unknown command") != std::string::npos);
}

#endif

void runTests() {
    testEmpty();
    testEmptyString();
    testText();
    testCopyText();
    testCopyNumber();
    testSetNumber();
    testOutOfRange();
    testGetNumber();
    testGetText();
    testUpdateValue();

    testFormulaCellType();
    testFormulaCellGetters();
    testFormulaCellSetters();
    testFormulaCellResult();
    testFormulaCellError();

    testTranslateCellName();
    testParseFormula();

#if defined(CONSOLE_MODE)
    testConsoleSetValue();
    testConsoleFormulaResult();
    testConsoleFormulaError();
    testConsoleUnknownCommand();
#endif

    std::cout << "All tests passed successfully!\n";
}

#endif

#ifdef CONSOLE_MODE

std::string readLine(const std::string& prompt) {
    std::string value;
    std::cout << prompt;
    std::getline(std::cin, value);
    return value;
}

void printMenu() {
    std::cout << "\n=== MENU ===\n"
              << "1 - Set value\n"
              << "2 - Set formula\n"
              << "3 - Print cell\n"
              << "0 - Exit\n"
              << "> ";
}

std::unique_ptr<Cell> readValueCell() {
    std::string value = readLine("Value (number/text/empty): ");
    return std::make_unique<Cell>(value);
}

std::unique_ptr<Cell> readFormulaCell() {
    std::string formula = readLine("Formula (e.g. sum(A1:A3)): ");

    Operation op;
    CellName from, to;
    parseFormula(formula, op, from, to);

    FormulaCell fc(formula, from, to, op);

    std::string status = readLine(
        "Result or error? (r = result / e = error): ");
    if (status == "r" || status == "R") {
        std::string value = readLine("Result value: ");
        std::size_t pos = 0;
        double num = std::stod(value, &pos);
        if (pos != value.size()) {
            throw std::invalid_argument("Not a number: " + value);
        }
        fc.setResult(num);
    } else if (status == "e" || status == "E") {
        std::string msg = readLine("Error message: ");
        if (msg.empty()) msg = "Unknown error";
        fc.setError(msg);
    } else {
        throw std::invalid_argument("Expected 'r' or 'e'");
    }

    return std::make_unique<FormulaCell>(fc);
}

void runConsoleInterface() {
    std::cout << "=== Spreadsheet: single cell ===\n";
    std::unique_ptr<Cell> cell = std::make_unique<Cell>();

    while (true) {
        printMenu();
        int choice;
        std::cin >> choice;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        try {
            switch (choice) {
                case 1:
                    cell = readValueCell();
                    std::cout << "OK.\n";
                    break;
                case 2:
                    cell = readFormulaCell();
                    std::cout << "OK.\n";
                    break;
                case 3:
                    printCell(*cell);
                    break;
                case 0:
                    std::cout << "Bye!\n";
                    return;
                default:
                    std::cout << "Unknown command.\n";
            }
        } catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << '\n';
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