#ifndef TABLE_FORMULA_CELL_H_
#define TABLE_FORMULA_CELL_H_
#include "cell.h"


enum class Operation{
    sumCells,
    multipleCells,
    averageCells
};


class FormulaCell : public Cell{
    public:
        
        FormulaCell();
        FormulaCell(const std::string& formula, 
            CellName start, CellName end, Operation op);
        
        CellName getStartCell() const;
        CellName getEndCell() const;
        const std::string& getFormula() const;
        CellType getType() const override;
        bool isEmpty() const override;
        Operation getOperation() const;
        void setStart(CellName name);
        void setEnd(CellName name);
        void setOperation(Operation op);
        void setResult(double result);
        void setError(const std::string& message);
        void printResult(std::ostream& os) const;

    private:
        std::string formula_;
        Operation operation_;
        // Ячейки начала и конца диапазона
        CellName start_;
        CellName end_; 
        double result_;
        bool has_error_ = false;
        std::string error_message_;
};

#endif  // TABLE_FORMULA_CELL_H_