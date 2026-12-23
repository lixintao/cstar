// cs_errors.h -- The compile error messages (MSG) and the error routines (errors.cpp).
//
// Created by Dan Evans on 1/11/24.
#ifndef CSTAR_CS_ERRORS_H
#define CSTAR_CS_ERRORS_H
#include<bitset>
namespace Cstar
{
    void ERROR(int);
    void ERROREXIT();
    void ERRORMSG();
    void FATAL(int);
    inline std::bitset<ERMAX> ERRS;
    inline bool FATALERROR;
}
#endif //CSTAR_CS_ERRORS_H
