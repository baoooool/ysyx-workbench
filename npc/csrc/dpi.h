
#ifndef MINIRV_DPI_H
#define MINIRV_DPI_H

#include "Vtop__Dpi.h"
#include "pmem.h"

extern volatile bool g_ebreak_hit; 
extern Pmem* pmem_ptr;

// 实现 Verilog 中声明的 dpi_add
void ebreak();

int pmem_read(int raddr);

void pmem_write(int waddr, int wdata, char wmask);

#endif