
#ifndef MINIRV_DPI_H
#define MINIRV_DPI_H

#include "Vtop__Dpi.h"
#include "pmem.h"
#include "minirv_emu.h"
#include <chrono>

extern volatile bool g_ebreak_hit; 
extern Pmem* pmem_ptr;
extern minirv_emu* miniemu_ptr;
extern volatile unsigned long long current_time_64;

// 实现 Verilog 中声明的 dpi_add
unsigned long long get_time();

void ebreak();

int pmem_read(int raddr);

void pmem_write(int waddr, int wdata, char wmask);

#endif