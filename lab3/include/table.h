#ifndef TABLE_TABLE_H_
#define TABLE_TABLE_H_

#include "cell.h"
#include "formulaCell.h"
#include "cellName.h"
#include <string>
#include <vector>
#include <memory>


class Table{
    public:  
        Table();
        Table(const std::string& name, int rows, int cols);
        Table(const Table& other);
        Table(Table&& other) = default;
        
        int getRows() const;
        int getCols() const;
        const Cell& getCellByCellName(CellName name) const;
        const Cell& getCellByStrName(const std::string& name) const;
        void setCell(const std::string& name, const std::string& value);
        void setFormulaCell(const std::string& name,
            const std::string& formula);
        const std::string& getName() const;
        void changeTableSize(int newRows, int newCols);
        Table& operator=(Table&& other) = default;
        Table& operator=(const Table& other);
    
    private:
        std::string tableName_;
        int rows_ = 0;
        int cols_ = 0;
        std::vector<std::unique_ptr<Cell>> cells_;
        
        int getIndexByName(CellName name) const;
        bool isValid(CellName name) const;
        void placeCell(CellName cName, std::unique_ptr<Cell> cell);
        enum class EvalState {
            kNotVisited,
            kInProgress,
            kDone
        };
        void recalculateAll();
        bool evaluate(size_t index, std::vector<EvalState>& states);
};

#endif  // TABLE_TABLE_H_