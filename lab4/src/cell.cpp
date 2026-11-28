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
#include <charconv>
#include <cmath>


// Вспомогательные функции
namespace{
    int countEndingSpaces(const std::string& str){
        size_t i = str.size()-1, spaceCnt = 0;

        while (i > 0 && str[i] == ' '){
            ++spaceCnt;
            --i;
        }
        return spaceCnt;
    }
}

// Конструкторы
Cell::Cell() : value_() {}

Cell::Cell(const std::string& val){
    setFromString(val);
}

Cell::Cell(const Cell& cell){
    value_ = cell.value_;
}


Cell& Cell::operator=(const Cell& other){
    if (this != &other){
        if (getType() == CellType::kFormula){
            throw std::logic_error("Cannot assign a value to a formula");
        }
        value_ = other.value_;
    }
    return *this;
}

// Методы
bool Cell::isEmpty() const {
    return std::holds_alternative<std::monostate>(value_);
}

bool Cell::isNumber() const {
    return std::holds_alternative<double>(value_);
}

CellType Cell::getType() const {
    return CellType::kValue;
}

std::string Cell::toRawString() const {
    if (this->isEmpty()) return "";
    if (this->isNumber()){
        char buffer[32];
        auto result = std::to_chars(
            buffer, buffer + sizeof(buffer), getNumber());
        if (result.ec != std::errc{}){
            throw std::runtime_error("Cannot serialize cell number");
        }
        return std::string(buffer, result.ptr);
    }
    return this->getText();
}

// Геттеры
double Cell::getNumber() const {
    return std::get<double>(value_);
}

const std::string& Cell::getText() const {
    return std::get<std::string>(value_);
}


// Сеттеры
void Cell::setFromString(const std::string& str){
    if (str.find_first_of("\r\n") != std::string::npos){
        throw std::invalid_argument("Cell text must fit on one line");
    }
    if (str.empty()){
        value_ = std::monostate{};
        return;
    }
    
    try {
        size_t cntValid;
        double num = std::stod(str, &cntValid);

        if (std::isfinite(num)
            && cntValid == str.length() - countEndingSpaces(str)){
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

void Cell::updateValue(const std::string& newVal){
    if (getType() == CellType::kFormula){
        throw std::logic_error("Cannot update a formula as a value");
    }
    setFromString(newVal);
}

void Cell::setNumber(double newVal){
    if (!std::isfinite(newVal)){
        throw std::overflow_error("Numeric result is out of range");
    }
    value_ = newVal;
}


void Cell::clearValue(){
    value_ = std::monostate{};
}

std::unique_ptr<Cell> Cell::clone() const {
    return std::make_unique<Cell>(*this);
}

