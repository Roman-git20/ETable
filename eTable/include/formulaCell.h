#ifndef TABLE_FORMULA_CELL_H_
#define TABLE_FORMULA_CELL_H_
#include "cell.h"
#include "cellName.h"
#include <vector>


class Table;

enum class Operation{
    kSum,
    kProd,
    kAvg
};

class FormulaCell : public Cell{
    public:
        
        FormulaCell();
        FormulaCell(const std::string& formula, const Table& table,
                    bool restoring = false);
        FormulaCell(const FormulaCell& other);
        FormulaCell& operator=(const FormulaCell& other);
        CellName getStartCell() const;
        CellName getEndCell() const;
        const std::string& getFormula() const;
        bool hasError() const;
        const std::string& getErrorMessage() const;
        CellType getType() const override;
        double getResult() const;
        bool isEmpty() const override;
        Operation getOperation() const;
        void recalculate(const Table& table);
        std::unique_ptr<Cell> clone() const override;
        void setError(const std::string& message);
        std::string toRawString() const override;

    private:
        friend class Table;
        void updateRangeEnd(const Table& table);

        bool openEnd_ = false;
        std::string formula_;
        Operation operation_;
        // Ячейки начала и конца диапазона
        CellName start_;
        CellName end_;
        std::string errorMessage_;

        void parseFormula(const std::string& formula, const Table& table,
                          bool restoring);
        double applyOperation(const Table& table) const;
        
};

#endif  // TABLE_FORMULA_CELL_H_