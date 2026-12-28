/*
 * filename: calculator.x
 * function: Define constants, non-standard data types and the calling process in remote calls
 */

const ADD = 0;
const SUB = 1;
const MUL = 2;
const DIV = 3;
const PROC_COUNT = 8;

struct CALCULATOR
{
    int op;        /* Операция: ADD, SUB, MUL, DIV */
    double arg1;    /* Первый аргумент */
    double arg2;    /* Второй аргумент */
};

program CALCULATOR_PROG {
    version CALCULATOR_VER {
        double CALCULATOR_PROC(struct CALCULATOR) = 1;
    } = 1;
} = 0x20000001;
