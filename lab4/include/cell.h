/**
 * @file cell.h
 * @brief Заголовочный файл с классом ячейки
 * @author Kapustin Roman (rosekapustin@edu.hse.ru)
 * @date 2026-09-19
 */

#ifndef TABLE_CELL_H_
#define TABLE_CELL_H_

#include <string>
#include <variant>
#include <memory>


enum class CellType {
    kValue,
    kFormula
};

/**
 * @brief Ячейка электронной таблицы: хранит число, текст либо пуста
 */
class Cell{
    public:
        /// Конструктор инициализации пустой ячейки
        Cell();

        /**
         * @brief Конструктор инициализации ячейки с помощью входной строки
         * @param val Строка для извлечения текста или числа
         */
        Cell(const std::string& val);

        /**
         * @brief Конструктор копирования ячейки
         * @param cell Ячейка-родитель
         */
        Cell(const Cell& cell);
        Cell& operator=(const Cell& other);

        /**
         * @brief Метод проверки значения ячейки на пустоту
         * @return true, если ячейка пуста, иначе false
         */
        virtual bool isEmpty() const;

        /**
         * @brief Метод получения типа для идентификации ячейки
         * @return CellType 
         */
        virtual CellType getType() const;

        /**
         * @brief Метод проверки значения ячейки на число
         * @return true, если ячейка хранит число, иначе false
         */
        bool isNumber() const;

        /**
         * @brief Геттер получения числа из ячейки
         * @pre isNumber() == true
         * @return Числовое значение, хранящееся в ячейке
         * @throws std::bad_variant_access если ячейка не хранит число
         */
        double getNumber() const;

        /**
         * @brief Геттер получения текста из ячейки
         * @pre isNumber() == false и isEmpty() == false
         * @return Текстовое значение, хранящееся в ячейке
         * @throws std::bad_variant_access если ячейка не хранит текст
         */
        const std::string& getText() const;

        /**
         * @brief Метод обновления значения ячейки (перезапись)
         * @param newVal Новое значение для записи
         */
        void updateValue(const std::string& newVal);

        virtual std::unique_ptr<Cell> clone() const;

        virtual ~Cell() = default;
        virtual std::string toRawString() const;

    protected:
        void setNumber(double newVal);
        void clearValue();

    private:
        friend class FormulaCell;
        /// Хранимое значение ячейки: пусто, число либо текст
        std::variant<std::monostate, double, std::string> value_;
        
        void setFromString(const std::string& val);
};

#endif  // TABLE_CELL_H_