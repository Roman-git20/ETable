#include "tableIO.h"
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>


std::ostream& operator<<(std::ostream& out, const DateTime& dateTime){
    return out << dateTime.toString();
}

// Дата и время разделены пробелом, поэтому читаются два слова
std::istream& operator>>(std::istream& in, DateTime& dateTime){
    std::string date, time;
    if (in >> date >> time){
        try {
            dateTime = DateTime::fromString(date + " " + time);
        } catch (const std::exception&){
            in.setstate(std::ios::failbit);
        }
    }
    return in;
}


namespace{

// Сохраняются формулы и непустые ячейки
bool isFilled(const Cell& cell){
    return cell.getType() == CellType::kFormula || !cell.isEmpty();
}

}  // namespace

// Формат таблицы:
// TABLE <строки> <столбцы> <число заполненных ячеек>
// <имя таблицы>
// <адрес> <V - значение | F - формула> <исходный текст>
std::ostream& operator<<(std::ostream& out, const Table& table){
    int filledCount = 0;
    for (int row = 1; row <= table.getRows(); ++row){
        for (int col = 1; col <= table.getCols(); ++col){
            if (isFilled(table.getCellByCellName({row, col}))){
                ++filledCount;
            }
        }
    }

    out << "TABLE " << table.getRows() << ' ' << table.getCols() << ' '
        << filledCount << '\n' << table.getName() << '\n';
    for (int row = 1; row <= table.getRows(); ++row){
        for (int col = 1; col <= table.getCols(); ++col){
            const Cell& cell = table.getCellByCellName({row, col});
            if (!isFilled(cell)){
                continue;
            }
            bool isFormula = cell.getType() == CellType::kFormula;
            out << CellName{row, col}.toString() << ' '
                << (isFormula ? 'F' : 'V') << ' '
                << cell.toRawString() << '\n';
        }
    }
    return out;
}

std::istream& operator>>(std::istream& in, Table& table){
    std::string line, header, name;
    if (!std::getline(in >> std::ws, line)){
        return in;
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    std::istringstream fields(line);
    int rows = 0, cols = 0, filledCount = 0;
    if (!(fields >> header >> rows >> cols >> filledCount)
        || !(fields >> std::ws).eof() || header != "TABLE"
        || filledCount < 0 || rows < 0 || cols < 0
        || ((rows == 0) != (cols == 0))
        || static_cast<long long>(filledCount)
            > static_cast<long long>(rows) * cols
        || !std::getline(in, name)){
        in.setstate(std::ios::failbit);
        return in;
    }
    if (!name.empty() && name.back() == '\r') name.pop_back();

    try {
        if (rows == 0){
            if (!name.empty()){
                in.setstate(std::ios::failbit);
                return in;
            }
            table = Table();
            return in;
        }
        Table loaded(name, rows, cols);
        std::set<std::string> addresses;
        for (int i = 0; i < filledCount; ++i){
            if (!std::getline(in, line)){
                return in;
            }
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const size_t separator = line.find(' ');
            if (separator == std::string::npos
                || line.size() < separator + 3 || line[separator + 2] != ' '){
                in.setstate(std::ios::failbit);
                return in;
            }
            const auto cell = CellName::fromString(line.substr(0, separator));
            const std::string address = cell.toString();
            if (!loaded.isValid(cell) || !addresses.insert(address).second){
                in.setstate(std::ios::failbit);
                return in;
            }
            const char type = line[separator + 1];
            const std::string raw = line.substr(separator + 3);
            auto& slot = loaded.cells_[loaded.getIndexByName(cell)];
            if (type == 'F'){
                slot = std::make_unique<FormulaCell>(raw, loaded, true);
            } else if (type == 'V'){
                slot = std::make_unique<Cell>(raw);
            } else{
                in.setstate(std::ios::failbit);
                return in;
            }
        }
        loaded.recalculateAll();
        table = std::move(loaded);
    } catch (const std::exception&){
        in.setstate(std::ios::failbit);
    }
    return in;
}
