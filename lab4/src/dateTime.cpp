#include "dateTime.h"
#include <cstdio>
#include <ctime>
#include <stdexcept>
#include <tuple>

// Конструкторы
DateTime::DateTime() = default;

DateTime::DateTime(int year, int month, int day, int hour,
     int minute, int second){
    if (year < 1000 || year > 9999 || month < 1 || month > 12
        || day < 1 || day > daysInMonth(year, month)
        || hour < 0 || hour > 23 || minute < 0 || minute > 59
        || second < 0 || second > 59){
        throw std::invalid_argument("Incorrect date or time");
    }
    year_ = year;
    month_ = month;
    day_ = day;
    hour_ = hour;
    minute_ = minute;
    second_ = second;
}

// Методы обработки
DateTime DateTime::now(){
    std::time_t current = std::time(nullptr);
    const std::tm* time = std::localtime(&current);
    if (!time) throw std::runtime_error("Cannot get local time");
    const std::tm local = *time;
    return DateTime(local.tm_year + 1900, local.tm_mon + 1,
         local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec);
}

DateTime DateTime::fromString(const std::string& text){
    if (text.size() != 19){
        throw std::invalid_argument("Incorrect date format: " + text);
    }
    for (size_t i = 0; i < text.size(); ++i){
        const char expected = i == 4 || i == 7 ? '-'
            : i == 10 ? ' ' : i == 13 || i == 16 ? ':' : '\0';
        const char c = text[i];
        if (expected ? c != expected : c < '0' || c > '9'){
            throw std::invalid_argument("Incorrect date format: " + text);
        }
    }
    int year, month, day, hour, minute, second;
    char extra;
    if (std::sscanf(text.c_str(), "%4d-%2d-%2d %2d:%2d:%2d%c",
        &year, &month, &day, &hour, &minute, &second, &extra) != 6){
        throw std::invalid_argument("Incorrect date format: " + text);
    }
    return DateTime(year, month, day, hour, minute, second);
}

// Формат "YYYY-MM-DD HH:MM:SS": %02d дополняет число нулём до двух цифр
std::string DateTime::toString() const {
    char buffer[20];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
                  year_, month_, day_, hour_, minute_, second_);
    return buffer;
}

int DateTime::daysInMonth(int year, int month){
    static const int kDays[] = {31, 28, 31, 30, 31,
         30, 31, 31, 30, 31, 30, 31};
    bool isLeap = (year % 4 == 0 && year % 100 != 0)
    || year % 400 == 0;
    if (month == 2 && isLeap){
        return 29;
    }
    return kDays[month - 1];
}

DateTime DateTime::nextSecond() const {
    DateTime res(*this);
    if (++res.second_ < 60) return res;
    res.second_ = 0;
    if (++res.minute_ < 60) return res;
    res.minute_ = 0;
    if (++res.hour_ < 24) return res;
    res.hour_ = 0;
    if (++res.day_ <= daysInMonth(res.year_, res.month_)) return res;
    res.day_ = 1;
    if (++res.month_ <= 12) return res;
    res.month_ = 1;
    if (++res.year_ > 9999){
        throw std::out_of_range("Date is out of range");
    }
    return res;
}


// Геттеры
int DateTime::getYear() const {
    return year_;
}

int DateTime::getMonth() const {
    return month_;
}

int DateTime::getDay() const {
    return day_;
}

int DateTime::getHour() const {
    return hour_;
}

int DateTime::getMinute() const {
    return minute_;
}

int DateTime::getSecond() const {
    return second_;
}


// Сравнение
bool DateTime::operator==(const DateTime& other) const {
    return !(*this < other) && !(other < *this);
}

bool DateTime::operator!=(const DateTime& other) const {
    return !(*this == other);
}

// Лексикографическое сравнение
bool DateTime::operator<(const DateTime& other) const {
    return std::tie(year_, month_, day_, hour_, minute_, second_)
         < std::tie(other.year_, other.month_, other.day_,
        other.hour_, other.minute_, other.second_);
}
