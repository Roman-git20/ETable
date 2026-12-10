#ifndef TABLE_CELL_NAME_H_
#define TABLE_CELL_NAME_H_
#include <string>


struct CellName{
    int row;
    int column;

    static CellName fromString(const std::string& name);
    std::string toString() const;
};

#endif // TABLE_CELL_NAME_H_