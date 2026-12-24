
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <array>
#include <fstream>
#include <sstream>

#include "testbench.h"
#include "program_loader.h"
#include "Vtop.h"
#include "dpi.h"


// ------------------------------------------------------------
// GPR 提取
// ------------------------------------------------------------

using GprSnapshot = std::array<uint32_t, minirv_emu::GPR_SIZE>;

static GprSnapshot extract_gpr(const minirv_emu& emu) {
    return emu.get_gpr();
}

// ------------------------------------------------------------
// CPU 状态显示
// ------------------------------------------------------------

static void print_state(
    const char* tag,
    uint32_t pc,
    const GprSnapshot& gpr
) {
    printf("\n========== [%s] ==========\n", tag);

    // 显示 PC
    printf("PC = 0x%08X\n", static_cast<unsigned>(pc));

    // 每行显示 4 个通用寄存器
    for (std::size_t i = 0; i < gpr.size(); ++i) {

        printf(
            "x%-2zu = 0x%08X",
            i,
            static_cast<unsigned>(gpr[i])
        );

        if ((i + 1) % 4 == 0 || i + 1 == gpr.size()) {
            printf("\n");
        } else {
            printf("    ");
        }
    }

    printf("==========================\n");
}



// ------------------------------------------------------------
// main
// ------------------------------------------------------------
int main(int argc, char** argv) {
    Pmem pmem;
    pmem_ptr = &pmem;
    minirv_emu miniemu;
    miniemu_ptr = &miniemu;
    Testbench tb;
    std::vector<uint8_t> program;

    //加载到emu
    // 获取程序文件路径
    const std::string program_path =
        (argc > 1) ? argv[1] : "resource/program.bin";

    printf("\n[MAIN] program path: %s\n", program_path.c_str());

    // 加载到 emu
    if (!program_loader::load_program(
            miniemu,
            program_path,
            program
        )) {
        return 1;
    }
    
    printf("\n[EMU] emu program loaded.\n");

    // 加载到 vtop 的 PMEM
    pmem.load_blob(
        Pmem::MEM_OFFSET,
        program.data(),
        program.size()
    );
    printf("\n[PMEM] pmem program loaded.\n");

    // 初始化vtop // 
    tb.reset();
    //此时clk = 1
    //printf("\n [VTOP] vtop reset, loop begin");

    int step = 0;
    try {
        while (1) {

            miniemu_ptr->current_time_low32   = static_cast<int>(current_time_64 & 0xffffffff);
            miniemu_ptr->current_time_upper32 = static_cast<int>(current_time_64 >> 32);
            current_time_64 = get_time();

            //printf("\n========== BEFORE NPC ==========\n");
            tb.single_cycle();
            //printf("\n========== AFTER NPC ==========\n");
            bool emu_alive = miniemu.inst_cycle();
            //printf("\n========== AFTER EMU ==========\n");

            if (!emu_alive) {
                printf("\nsEMU stopped at step %d (PC=%u).\n", step, miniemu.PC);
                break;
            }
            if (miniemu.ebreak_flag) {
                printf("\nsEMU e_break at step %d (PC=%u).\n", step, miniemu.PC);
                break;
            }
            if (g_ebreak_hit) {
                //printf("\nVtop e_break at step %d (PC=%u).\n", step, tb.dut->pc);
                GprSnapshot vtop_gpr = tb.get_gpr();
                if(!vtop_gpr[10]){
                    printf("\nHIT GOOD TRAP.\n");
                }else{
                    printf("\nHIT BAD TRAP.\n");
                    return 1;
                }
                break;
            }

            // 提取当前 CPU 状态
            GprSnapshot semu_gpr = extract_gpr(miniemu);

            uint32_t semu_pc = miniemu.PC;

            GprSnapshot vtop_gpr = tb.get_gpr();

            // 显示当前状态
            //printf("\nstep:%d\n",step);
            //print_state("SEMU", semu_pc, semu_gpr);
            //print_state("vtop",tb.dut->pc,vtop_gpr);

            if(semu_pc != tb.dut->pc){
                printf("\nVtop and emu pc differs!!.\n");
                return 1;
            }

            for(int i = 0; i < minirv_emu:: GPR_SIZE; i++){
                if(semu_gpr[i]!=vtop_gpr[i]){
                    printf("\nVtop and emu gpr[%d] differs!!.\n",i);
                    printf("\nstep:%d\n",step);
                    print_state("SEMU", semu_pc, semu_gpr);
                    print_state("vtop",tb.dut->pc,vtop_gpr);
                    return 1;
                }
            }

            step++;
        }
    }
    catch (const std::exception& e) {
        fprintf(stderr, "\n[EXCEPTION]\n");
        fprintf(stderr, "%s\n", e.what());
    }
    
    return 0;
}


