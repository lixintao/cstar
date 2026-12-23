// cs_exec.h -- ExLocal: the registers of the instruction interpreter EXECUTE.
//
// Created by Dan Evans on 4/5/24.
#ifndef CSTAR_CS_EXEC_H
#define CSTAR_CS_EXEC_H
#include <cmath>
struct ExLocal {
    Cstar::ORDER IR = {0, 0, 0};    // the current instruction
    // scratch values of the instruction that is executed
    int I = 0, J = 0, K = 0, H1 = 0, H2 = 0, H3 = 0, H4 = 0, TGAP = 0;
    double RH1 = 0.0;
    bool B1 = false;
    char buf[24] = {0};
    const double log10 = std::log(10.0);  // for counting digits
};
#endif //CSTAR_CS_EXEC_H
