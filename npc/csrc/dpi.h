
#ifndef MINIRV_DPI_H
#define MINIRV_DPI_H

#include "Vtop__Dpi.h"

volatile bool g_ebreak_hit = false; 

// 实现 Verilog 中声明的 dpi_add
void ebreak()
{
    g_ebreak_hit = true;
    return;
}

#endif