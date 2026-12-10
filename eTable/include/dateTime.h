#ifndef TABLE_DATE_TIME_H_
#define TABLE_DATE_TIME_H_
#include <string>

class DateTime {
    public:
        DateTime();
        DateTime(int year, int month, int day,
            int hour, int minute, int second);
        DateTime(const DateTime& other) = default;
        DateTime& operator=(const DateTime& other) = default;

        static DateTime now();
        static DateTime fromString(const std::string& text);
        std::string toString() const;
        DateTime nextSecond() const;
        int getYear() const;
        int getMonth() const;
        int getDay() const;
        int getHour() const;
        int getMinute() const;
        int getSecond() const;
        bool operator==(const DateTime& other) const;
        bool operator!=(const DateTime& other) const;
        bool operator<(const DateTime& other) const;

    private:
        int year_ = 1970;
        int month_ = 1;
        int day_ = 1;
        int hour_ = 0;
        int minute_ = 0;
        int second_ = 0;

        static int daysInMonth(int year, int month);
};

#endif  // TABLE_DATE_TIME_H_