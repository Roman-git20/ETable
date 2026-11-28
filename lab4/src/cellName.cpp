#include "cellName.h"
#include <cctype>
#include <limits>
#include <stdexcept>


namespace {

const int kAlphabetSize = 26;

bool isLatinLetter(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

}  // namespace

CellName CellName::fromString(const std::string& name){
    size_t i = 0;
    int col = 0;
    while (i < name.size() && isLatinLetter(name[i])){
        const int digit = std::toupper(name[i]) - 'A' + 1;
        if (col > (std::numeric_limits<int>::max() - digit) / kAlphabetSize){
            throw std::out_of_range("Cell column is out of range");
        }
        col = col * kAlphabetSize + digit;
        ++i;
    }
    if (i == 0 || i == name.size()
        || !std::isdigit(static_cast<unsigned char>(name[i]))){
        throw std::invalid_argument("Invalid cell name: " + name);
    }

    std::string rowPart = name.substr(i);
    size_t pos = 0;
    int row = std::stoi(rowPart, &pos);
    if (pos != rowPart.size() || row < 1){
        throw std::invalid_argument("Invalid cell name: " + name);
    }
    return {row, col};
}

std::string CellName::toString() const {
    if (row < 1 || column < 1) {
        throw std::invalid_argument("Invalid cell address");
    }
    std::string letters;
    int n = column;
    while (n > 0){
        --n;
        letters.insert(letters.begin(),
                       static_cast<char>('A' + n % kAlphabetSize));
        n /= kAlphabetSize;
    }
    return letters + std::to_string(row);
}