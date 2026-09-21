/**
 * @file main.cpp
 * @brief Точка входа, тестирование
 * @author Kapustin Roman (rosekapustin@edu.hse.ru)
 * @date 2026-09-19
 */

#include "cell.h"
#include <iostream>
#include <string>


#ifdef RUN_TESTS
#include <assert.h>
void testEmpty(){
    Cell cell;
    assert(cell.isEmpty());
    assert(!cell.isNumber());
}

void testEmptyString(){
    Cell cell("");
    assert(cell.isEmpty());
}

void testText(){
    Cell cell("This is text.");
    Cell cellTextLikeNum("123 4");
    assert(!cell.isEmpty());
    assert(!cell.isNumber());
    assert(cell.getText() == "This is text.");
    assert(cellTextLikeNum.getText() == "123 4");
}

void testCopyText(){
    Cell cell0("Parent");
    Cell cell1(cell0);
    assert(!cell1.isEmpty());
    assert(!cell1.isNumber());
    assert(cell1.getText() == "Parent");
    assert(cell0.getText() == "Parent");
}

void testCopyNumber(){
    Cell cell0(" 123 ");
    Cell cell1(cell0);
    assert(!cell1.isEmpty());
    assert(cell1.isNumber());
    assert(!cell0.isEmpty());
    assert(cell0.isNumber());
    assert(cell0.getNumber() == 123);
    assert(cell1.getNumber() == 123);
}

void testSetNumber(){
    Cell cellNum("12345");
    assert(cellNum.isNumber());
    assert(cellNum.getNumber() == 12345.0);

    Cell cellNegative("-12");
    assert(cellNegative.isNumber());
    assert(cellNegative.getNumber() == -12.0);

    Cell cellWithE("-1.5E+2");
    assert(cellWithE.isNumber());
    assert(cellWithE.getNumber() == -150.0);

    Cell cellWithNegDegreeE("1.5e-3");
    assert(cellWithNegDegreeE.isNumber());
    assert(cellWithNegDegreeE.getNumber() == 0.0015);

    Cell cellNumWithSpaces("  123   ");
    assert(cellNumWithSpaces.isNumber());
    assert(cellNumWithSpaces.getNumber() == 123.0);

    Cell cellBigNumber("1e100");
    assert(cellBigNumber.isNumber());
    assert(cellBigNumber.getNumber() == 1e100);
}

void testOutOfRange(){
    Cell cellUnvailableNum("1e400");
    assert(!cellUnvailableNum.isNumber() && !cellUnvailableNum.isEmpty());
    assert(cellUnvailableNum.getText() == "1e400");
}

void testGetNumber(){
    Cell c1("5");
    assert(c1.getNumber() == 5.0);

    Cell c2("-12");
    assert(c2.getNumber() == -12.0);

    Cell c3("3.14");
    assert(c3.getNumber() == 3.14);

    Cell c4("1.5e3");
    assert(c4.getNumber() == 1500.0);
}

void testGetText(){
    Cell cellText("123_2");
    assert(cellText.getText() == "123_2");
}

void testUpdateValue(){
    Cell cell("abcd 123");
    cell.updateValue("abcd123");
    assert(cell.getText() == "abcd123");

    cell.updateValue("123");
    assert(cell.getNumber() == 123);

    cell.updateValue("");
    assert(cell.isEmpty());
}

#endif

int main(){
    #ifdef RUN_TESTS
    testEmpty();
    testEmptyString();
    testText();
    testCopyText();
    testCopyNumber();
    testSetNumber();
    testOutOfRange();
    testGetNumber();
    testGetText();
    testUpdateValue();
    std::cout << "All tests passed successfully!\n";
    #endif
    return 0;
}
