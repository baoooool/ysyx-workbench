#include "dpi.h"
#include <cstdio>

volatile bool g_ebreak_hit = false;
Pmem* pmem_ptr;


// 实现 Verilog 中声明的 dpi_add
void ebreak()
{
    g_ebreak_hit = true;
    return;
}

int pmem_read(int raddr) {
    // std::fprintf(stderr,
    //     "\n[DPI READ] pmem_ptr=%p, raddr=0x%08x\n",
    //     static_cast<void*>(pmem_ptr),
    //     static_cast<std::uint32_t>(raddr));

    if (pmem_ptr == nullptr) {
        std::fprintf(stderr, "\n[DPI ERROR] pmem_ptr is NULL\n");
        std::abort();
    }

    return pmem_ptr->pmem_read(raddr);
}

void pmem_write(int waddr, int wdata, char wmask) {
    // 总是往地址为`waddr & ~0x3u`的4字节按写掩码`wmask`写入`wdata`
    // `wmask`中每比特表示`wdata`中1个字节的掩码,
    // 如`wmask = 0x3`代表只写入最低2个字节, 内存中的其它字节保持不变
    if(pmem_ptr == NULL){return;}
    if (waddr == 0x10000000) {  // 写入UART
        fputc(wdata & 0xff, stderr);   // 在stdio.h中定义
        return;
    }
    pmem_ptr->pmem_write(waddr, wdata, wmask);
    return;
}