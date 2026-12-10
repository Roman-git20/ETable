#include "table.h"
#include <string>
#include <stdexcept>
#include <vector>
#include <tuple>


namespace {

size_t checkedCellCount(int rows, int cols, const char* sizeError){
    if (rows <= 0 || cols <= 0){
        throw std::invalid_argument(sizeError);
    }
    constexpr int kMaxCells = 1000000;
    if (rows > kMaxCells / cols){
        throw std::length_error("Table dimensions are too large");
    }
    return static_cast<size_t>(rows) * cols;
}

}  // namespace


// Конструкторы
Table::Table() = default;

Table::Table(const std::string& name, int rows, int cols){
    const size_t count = checkedCellCount(
        rows, cols, "Negative or zero table size");
    if (name.find_first_of("\r\n") != std::string::npos){
        throw std::invalid_argument("Table name must fit on one line");
    }
    tableName_ = name;
    rows_ = rows;
    cols_ = cols;
    cells_.resize(count);

    for (auto& cell : cells_){
        cell = std::make_unique<Cell>();
    }
}

Table::Table(const Table& other){
    tableName_ = other.tableName_;
    rows_ = other.rows_;
    cols_ = other.cols_;
    cells_.reserve(other.cells_.size());

    for (size_t i = 0; i < other.cells_.size(); ++i){
        cells_.push_back(other.cells_[i]->clone());
    }
}


bool Table::isValid(CellName name) const {
    return name.row > 0 && name.row <= rows_
    && name.column > 0 && name.column <= cols_;
}


const Cell& Table::getCellByCellName(CellName name) const {
    if (!isValid(name)){
        throw std::out_of_range("Cell index out of range");
    }

    const std::unique_ptr<Cell>& ptr = cells_[getIndexByName(name)];
    return *ptr;
}

const Cell& Table::getCellByStrName(const std::string& name) const {
    CellName cName = CellName::fromString(name);
    return getCellByCellName(cName);
}


// Геттеры
int Table::getRows() const {
    return rows_;
}

int Table::getCols() const {
    return cols_;
}

const std::string& Table::getName() const {
    return tableName_;
}

size_t Table::getIndexByName(CellName name) const {
    return static_cast<size_t>(name.row - 1) * cols_ + (name.column - 1);
}


// Сеттеры
void Table::placeCell(CellName cName, std::unique_ptr<Cell> cell) {
    if (!isValid(cName)) {
        throw std::out_of_range("Table::placeCell: index out of range");
    }
    cells_[getIndexByName(cName)] = std::move(cell);
    recalculateAll();
}

void Table::setCell(const std::string& name, const std::string& value){
    CellName cName = CellName::fromString(name);
    placeCell(cName, std::make_unique<Cell>(value));
}

void Table::setFormulaCell(const std::string& name,
                const std::string& formula) {
    CellName cName = CellName::fromString(name);
    placeCell(cName, std::make_unique<FormulaCell>(formula, *this));
}

void Table::changeTableSize(int newRows, int newCols){
    const size_t count = checkedCellCount(newRows, newCols,
        "Incorrect value of rows and cols. They must be positive.");
    std::vector<std::unique_ptr<Cell>> newCells(count);
    for (size_t i = 0; i < count; ++i){
        if (i / newCols >= static_cast<size_t>(rows_)
            || i % newCols >= static_cast<size_t>(cols_)){
            newCells[i] = std::make_unique<Cell>();
        }
    }
    for (int row = 1; row <= rows_ && row <= newRows; ++row){
        for (int col = 1; col <= cols_ && col <= newCols; ++col){
            const size_t index = static_cast<size_t>(row - 1) * newCols
                                 + (col - 1);
            newCells[index] = std::move(cells_[getIndexByName({row, col})]);
        }
    }
    cells_ = std::move(newCells);
    rows_ = newRows;
    cols_ = newCols;
    recalculateAll();
}


void Table::recalculateAll(){
    std::vector<EvalState> states(cells_.size(), EvalState::kNotVisited);
    for (size_t i = 0; i < cells_.size(); ++i){
        evaluate(i, states);
    }
}

bool Table::evaluate(size_t index, std::vector<EvalState>& states){
    if (cells_[index]->getType() != CellType::kFormula
        || states[index] == EvalState::kDone) return true;
    if (states[index] == EvalState::kInProgress) return false;
    states[index] = EvalState::kInProgress;
    auto& fCell = static_cast<FormulaCell&>(*cells_[index]);

    bool status = true;
    CellName start = fCell.getStartCell();
    fCell.updateRangeEnd(*this);
    CellName end = fCell.getEndCell();
    if (!isValid(start) || !isValid(end)){
        fCell.setError("Calculation range is out of the table");
        states[index] = EvalState::kDone;
        return true;
    }
    for (int row = start.row; row <= end.row; ++row){
        for (int col = start.column; col <= end.column; ++col){
            if (isValid({row, col})){
                status = evaluate(getIndexByName({row, col}), states)
                 && status;
            }
        }
    }
    if (status){
        fCell.recalculate(*this);
    } else{
        fCell.setError("Circular reference");
    }
    states[index] = EvalState::kDone;
    return status;
}

Table& Table::operator=(const Table& other){
    Table copy(other);
    swap(copy);
    return *this;
}

Table::Table(Table&& other) noexcept {
    swap(other);
}

Table& Table::operator=(Table&& other) noexcept {
    if (this != &other){
        Table moved(std::move(other));
        swap(moved);
    }
    return *this;
}

void Table::swap(Table& other) noexcept {
    tableName_.swap(other.tableName_);
    std::swap(rows_, other.rows_);
    std::swap(cols_, other.cols_);
    cells_.swap(other.cells_);
}

bool Table::operator==(const Table& other) const {
    if (std::tie(tableName_, rows_, cols_)
    != std::tie(other.tableName_, other.rows_, other.cols_)){
        return false;
    }
    for (size_t i = 0; i < cells_.size(); ++i){
        if (!(cells_[i]->getType() == other.cells_[i]->getType()
        && cells_[i]->toRawString() == other.cells_[i]->toRawString())){
            return false;
        }
    }
    return true;
}

bool Table::operator!=(const Table& other) const {
    return !(*this == other);
}