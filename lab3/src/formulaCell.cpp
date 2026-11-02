#include "formulaCell.h"
#include "table.h"
#include "cellName.h"
#include <algorithm>
#include <stdexcept>


namespace{
    double sumCells(const std::vector<double>& usedCells){
        if (usedCells.size() == 0) return 0;
        double res = 0;
        for (size_t i = 0; i < usedCells.size(); i++){
            res += usedCells[i];
        }
        return res;
    }

    double prodCells(const std::vector<double>& usedCells){
        if (usedCells.size() == 0){
            throw std::runtime_error("Empty computation range");
        }
        double res = 1;
        for (size_t i = 0; i < usedCells.size(); ++i){
            res *= usedCells[i];
        }
        return res;
    }

    double avgCells(const std::vector<double>& usedCells){
        if (usedCells.size() == 0){
            throw std::runtime_error("Empty computation range");
        }
        return sumCells(usedCells)/usedCells.size();
    }
}


void FormulaCell::parseFormula(
    const std::string& formula, const Table& table){
    size_t size = formula.size();
    formula_ = formula;
    if (size == 0 || formula.find(' ') != std::string::npos
    || std::count(formula.begin(), formula.end(), '(')!=1 
    || std::count(formula.begin(), formula.end(), ')')!=1 
    || formula.find(")")!=(size-1)
    || std::count(formula.begin(), formula.end(), '=')!=1){
        throw std::invalid_argument("Incorrect formula");
    }

    if ((formula.find("=sum(") == std::string::npos &&
    formula.find("=avg(") == std::string::npos &&
    formula.find("=prod(") == std::string::npos)
    || (formula.find(":") == std::string::npos || 
    formula.find("=") != 0)){
        throw std::invalid_argument("Incorrect formula");
    }

    
    if (formula.find("sum(") != std::string::npos) {
        operation_ = Operation::kSum;
    } else if (formula.find("avg(") != std::string::npos) {
        operation_ = Operation::kAvg;
    } else if (formula.find("prod(") != std::string::npos) {
        operation_ = Operation::kProd;
    }

    
    size_t bracketIndex = formula.find("(");
    size_t colonIndex = formula.find(":");
    if (colonIndex == bracketIndex+1 && colonIndex == size-2){
        start_ = {1, 1};
        end_ = {table.getRows(), table.getCols()};
    
    } else if (colonIndex == size-2){
        start_ = CellName::fromString(
            formula.substr(bracketIndex+1, colonIndex-bracketIndex-1));
        end_ = {table.getRows(), table.getCols()};
    } else if (colonIndex == bracketIndex+1){
        start_ = {1, 1};
        end_ = CellName::fromString(
            formula.substr(colonIndex+1,size-colonIndex-2));
    } else{
        start_ = CellName::fromString(
            formula.substr(bracketIndex+1, colonIndex-bracketIndex-1));
        end_ = CellName::fromString(
            formula.substr(colonIndex+1,size-colonIndex-2));
    }

    if (start_.row > table.getRows() || start_.column > table.getCols() ||
            end_.row > table.getRows() || end_.column > table.getCols()){
        throw std::invalid_argument(
            "Start or end cell of calculation range is out of the table");
    }
    if (start_.row > end_.row || start_.column > end_.column){
        throw std::invalid_argument(
            "Start cell of the range must not"
            " be below or to the right of the end cell");
    }
}


// Конструкторы
FormulaCell::FormulaCell() : 
    operation_(), start_(), end_(), errorMessage_("Empty formula") {}

FormulaCell::FormulaCell(const std::string& formula, const Table& table){
    parseFormula(formula, table);
    recalculate(table);
}

FormulaCell::FormulaCell(const FormulaCell& other) = default;

// Геттеры
CellName FormulaCell::getStartCell() const {
    return start_;
}

CellName FormulaCell::getEndCell() const {
    return end_;
}

const std::string& FormulaCell::getFormula() const {
    return formula_;
}

CellType FormulaCell::getType() const {
    return CellType::kFormula;
}

double FormulaCell::getResult() const {
    if (!errorMessage_.empty()){
        throw std::runtime_error(errorMessage_);
    }
    return getNumber();
}

bool FormulaCell::isEmpty() const {
    return hasError() || Cell::isEmpty();
}

Operation FormulaCell::getOperation() const {
    return operation_;
}

bool FormulaCell::hasError() const {
    return !errorMessage_.empty();
}

const std::string& FormulaCell::getErrorMessage() const {
    return errorMessage_;
}

void FormulaCell::recalculate(const Table& table){
    errorMessage_ = "";
    try{
        setNumber(applyOperation(table));
    } catch (const std::exception& error){
        setError(error.what());
    }
}

void FormulaCell::setError(const std::string& message){
    errorMessage_ = message;
    clearValue();
}

double FormulaCell::applyOperation(const Table& table) const {
    std::vector<double> usedCells;
    for (int col = start_.column; col <= end_.column; col++){
        for (int row = start_.row; row <= end_.row; row++){
            const Cell& cell = table.getCellByCellName({row, col});
            if (cell.getType() == CellType::kFormula){
                const auto& fCell = static_cast<const FormulaCell&>(cell);
                if (fCell.hasError()){
                    throw std::runtime_error(
            "Cell " + CellName{row, col}.toString() + " contains an error");
                }
            }
            if (cell.isNumber()){
                usedCells.push_back(cell.getNumber());
            } else if(!cell.isEmpty()){
                throw std::runtime_error(
                    "Cell " + CellName{row, col}.toString() +
                    " is not a number");
            }
        }
    }
    switch (operation_){
        case Operation::kSum:
            return sumCells(usedCells);
        case Operation::kProd:
            return prodCells(usedCells);
        default:
            return avgCells(usedCells);
    }
}

std::unique_ptr<Cell> FormulaCell::clone() const {
    return std::make_unique<FormulaCell>(*this);
}
