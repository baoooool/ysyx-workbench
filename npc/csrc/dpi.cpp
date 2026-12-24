#include "dpi.h"
#include <cstdio>

volatile bool g_ebreak_hit = false;
Pmem* pmem_ptr;
minirv_emu* miniemu_ptr;
volatile unsigned long long current_time_64 = 0;

unsigned long long get_time() {
    // 仿真开始时的时间（首次调用时初始化）
    using Clock = std::chrono::steady_clock;
    static const auto start = Clock::now();

    // 当前时间
    const auto now = Clock::now();

    // 返回从首次调用 get_time() 到现在经过的微秒数
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::microseconds>(
            now - start
        ).count();

    return static_cast<unsigned long long>(elapsed);
}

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

    if (raddr == 0x10000004) {  // 读出UART状态
        int uart_status = (rand() & 0x7) == 0 ? 1 : 0;

        miniemu_ptr->uart_status = uart_status;
            
        return uart_status; // 就绪概率为12.5%
    } 
    else if (raddr == 0x20000000 || raddr == 0x20000004) {
        volatile unsigned long long t = current_time_64;
        // if(raddr == 0x20000000){
        //     printf(
        //         "\n[NPC TIMER READ]\n"
        //         "time_low32 = 0x%08X\n",
        //         static_cast<int>(t & 0xffffffff)
        //     );
        // }else{
        //     printf(
        //         "\n[NPC TIMER READ]\n"
        //         "time_upper32 = 0x%08X\n",
        //         static_cast<int>(t >> 32)
        //     );
        // }

        // miniemu_ptr->current_time_low32   = static_cast<int>(t & 0xffffffff);
        // miniemu_ptr->current_time_upper32 = static_cast<int>(t >> 32);
        return (raddr == 0x20000000)
            ? static_cast<int>(t & 0xffffffff)
            : static_cast<int>(t >> 32);
    }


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