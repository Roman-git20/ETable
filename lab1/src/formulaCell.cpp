#include "formulaCell.h"
#include <iostream>


// Конструкторы
FormulaCell::FormulaCell() : operation_() {}

FormulaCell::FormulaCell(const std::string& formula, 
            CellName start, CellName end, Operation op){
    start_ = start;
    end_ = end;
    operation_ = op;
    formula_ = formula;
}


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

bool FormulaCell::isEmpty() const {
    return false;
}

Operation FormulaCell::getOperation() const {
    return operation_;
}


void FormulaCell::setStart(CellName name){
    start_ = name;
}

void FormulaCell::setEnd(CellName name){
    end_ = name;
}

void FormulaCell::setOperation(Operation op){
    operation_ = op;
}

void FormulaCell::setResult(double result) {
    has_error_ = false;
    result_ = result;
}

void FormulaCell::setError(const std::string& message) {
    has_error_ = true;
    error_message_ = message;
}

void FormulaCell::printResult(std::ostream& os) const {
    if (has_error_){
        os << "Error: " << error_message_ << '\n';
    } else{
        os << "Result: " << result_ << '\n';
    }
}
