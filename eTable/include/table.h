#ifndef TABLE_TABLE_H_
#define TABLE_TABLE_H_

#include "cell.h"
#include "formulaCell.h"
#include "cellName.h"
#include <string>
#include <vector>
#include <memory>
#include <iosfwd>


class Table{
    public:  
        Table();
        Table(const std::string& name, int rows, int cols);
        Table(const Table& other);
        Table(Table&& other) noexcept;
        
        int getRows() const;
        int getCols() const;
        const Cell& getCellByCellName(CellName name) const;
        const Cell& getCellByStrName(const std::string& name) const;
        void setCell(const std::string& name, const std::string& value);
        void setFormulaCell(const std::string& name,
            const std::string& formula);
        const std::string& getName() const;
        void changeTableSize(int newRows, int newCols);
        Table& operator=(Table&& other) noexcept;
        Table& operator=(const Table& other);
        bool operator==(const Table& other) const;
        bool operator!=(const Table& other) const;
    
    private:
        std::string tableName_;
        int rows_ = 0;
        int cols_ = 0;
        std::vector<std::unique_ptr<Cell>> cells_;
        
        friend std::istream& operator>>(std::istream& in, Table& table);
        void swap(Table& other) noexcept;
        size_t getIndexByName(CellName name) const;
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