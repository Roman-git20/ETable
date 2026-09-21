/**
 * @file cell.cpp
 * @brief Библиотека методов для класса ячейки
 * @author Kapustin Roman (rosekapustin@edu.hse.ru)
 * @date 2026-09-19
 */

#include "cell.h"
#include <string>
#include <variant>
#include <stdexcept>


// Вспомогательные функции
int countEndingSpaces(const std::string& str){
    size_t i = str.length()-1, spaceCnt = 0;

    while (str.find(" ", i) == i){
        spaceCnt++;
        i--;
    }
    return spaceCnt;
}


// Конструкторы
Cell::Cell() : value_() {}

Cell::Cell(const std::string& val){
    setFromString(val);
}

Cell::Cell(const Cell& cell){
    value_ = cell.value_;
}

// Основные методы
// Следующие два метода полностью безопасны и не могут дать ошибку, на выходе только true/false => можно использовать в любом месте
bool Cell::isEmpty() const {
    return std::holds_alternative<std::monostate>(value_);
}

bool Cell::isNumber() const {
    return std::holds_alternative<double>(value_);
}

// Геттеры
double Cell::getNumber() const {
    return std::get<double>(value_);
}

const std::string& Cell::getText() const {
    return std::get<std::string>(value_);
}

void Cell::updateValue(const std::string& newVal){
    setFromString(newVal);
}


// Сеттеры
void Cell::setFromString(const std::string& str){
    if (str == ""){
        value_ = std::monostate{};
        return;
    }
    
    try {
        size_t cntValid;
        double num = std::stod(str, &cntValid);

        if (cntValid == str.length() - countEndingSpaces(str)) { 
            value_ = num;
            return;
        }
    } catch (const std::invalid_argument&) {
        // Ошибка std::stod - не смогла прочесть число, значит определили строку
    } catch (const std::out_of_range&){
        // Число превышает предельную границу значения.
    }
    value_ = str;
}
