#include "table.h"
#include <string>
#include <stdexcept>
#include <vector>


// Конструкторы
Table::Table() = default;

Table::Table(const std::string& name, int rows, int cols){
    if (rows <= 0 || cols <= 0){
        throw std::invalid_argument("Negative or zero table size");
    }
    tableName_ = name;
    rows_ = rows;
    cols_ = cols;
    cells_.resize(rows*cols);

    for (int i = 0; i < rows*cols; ++i){
        cells_[i] = std::make_unique<Cell>();
    }
}

Table::Table(const Table& other){
    tableName_ = other.tableName_;
    rows_ = other.rows_;
    cols_ = other.cols_;
    cells_.reserve(rows_*cols_);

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
        throw std::out_of_range("Table::setCell: index out of range");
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

int Table::getIndexByName(CellName name) const {
    return (name.row-1) * cols_ + (name.column-1);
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
    if (!(newRows > 0 && newCols > 0)){
        throw std::invalid_argument(
            "Incorrect value of rows and cols. They must be positive.");
    }
    std::vector<std::unique_ptr<Cell>> newCells;
    newCells.resize(newRows*newCols);
    for (int i = 0; i < newRows*newCols; ++i){
        if (i/newCols < rows_ && i%newCols < cols_){
            newCells[i] = std::move(
                cells_[getIndexByName({i/newCols+1, i%newCols+1})]);
        } else{
            newCells[i] = std::make_unique<Cell>();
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
    CellName end = fCell.getEndCell();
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
    std::swap(tableName_, copy.tableName_);
    std::swap(rows_, copy.rows_);
    std::swap(cols_, copy.cols_);
    std::swap(cells_, copy.cells_);
    return *this;
}