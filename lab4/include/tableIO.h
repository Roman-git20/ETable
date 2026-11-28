#ifndef TABLE_TABLE_IO_H_
#define TABLE_TABLE_IO_H_

#include "dateTime.h"
#include "table.h"
#include <istream>
#include <ostream>


// Запись и чтение для сохранения коллекции в файл.
// При ошибке чтения у потока выставляется failbit.
std::ostream& operator<<(std::ostream& out, const DateTime& dateTime);
std::istream& operator>>(std::istream& in, DateTime& dateTime);

std::ostream& operator<<(std::ostream& out, const Table& table);
std::istream& operator>>(std::istream& in, Table& table);

#endif  // TABLE_TABLE_IO_H_
