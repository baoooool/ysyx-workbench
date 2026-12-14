
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <array>
#include <fstream>
#include <sstream>

#include "minirv_emu.h"
#include "program_loader.h"
#include "Vtop.h"
#include "dpi.h"

// ------------------------------------------------------------
// Testbench
// ------------------------------------------------------------
class Testbench {
public:
    Vtop* dut;
    static constexpr std::size_t GPR_SIZE = 32;

    Testbench() {
        dut = new Vtop;
        dut->clk = 0;
        dut->rst_n = 0;
        dut->eval();
    }

    ~Testbench() {
        dut->final();
        delete dut;
    }

    void single_cycle() {
        dut->clk = 0; dut->eval();

        dut->clk = 1; dut->eval();

    }

    void reset(int cycles = 5) {
        dut->rst_n = 0;
        for (int i = 0; i < cycles; ++i) single_cycle();
        dut->rst_n = 1;
        dut->eval();
    }

    void get_instruction(const std::vector<uint8_t>& program) {   // 顺便改成 const 引用
        uint32_t pc = (uint32_t)dut->pc;
        if (pc + 3 >= program.size()) { 
            std::printf("vtop:PC exceeds loaded program\n");
        }
        uint32_t inst = (uint32_t)program[pc]
                    | ((uint32_t)program[pc + 1] << 8)
                    | ((uint32_t)program[pc + 2] << 16)
                    | ((uint32_t)program[pc + 3] << 24);
        dut->inst = inst;
        dut->eval();           
    }


    std::array<uint32_t, GPR_SIZE> get_gpr() {
        dut->eval();              // 保险起见，先刷新组合逻辑
        std::array<uint32_t, GPR_SIZE> out{};
        for (std::size_t i = 0; i < GPR_SIZE; ++i)
            out[i] = (uint32_t)dut->gpr_out[i] & 0xFFFFFFFFu;  // 顺带防位宽残留
        return out;
    }

};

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
    minirv_emu miniemu;
    Testbench tb;

    // ===== 加载程序到 minirv_emu ===== //
    std::vector<uint8_t> program;

    if (!program_loader::load_program(
            miniemu,
            "resource/program.hex",
            program
        )) {
        return 1;
    }

    std::size_t loaded = program.size();

    printf("Parsed %zu bytes from file. First 16:", loaded);

    for (size_t i = 0; i < 16 && i < program.size(); ++i) {
        printf(" %02x", program[i]);
    }
    printf("\n");

    printf("Loaded %zu bytes into minirv_emu.memory, "
        "verify OK. MEM_SIZE=%zu\n",
        loaded, minirv_emu::MEM_SIZE);

    // 初始化vtop // 
    tb.reset();
    tb.get_instruction(program);

    int step = 0;
    try {
        while (step < 6) {

            bool emu_alive = miniemu.inst_cycle();
            tb.single_cycle();
            tb.get_instruction(program);

            if (!emu_alive) {
                printf("\nsEMU stopped at step %d (PC=%u).\n", step, miniemu.PC);
                break;
            }
            if (miniemu.ebreak_flag) {
                printf("\nsEMU e_break at step %d (PC=%u).\n", step, miniemu.PC);
            }
            if (g_ebreak_hit) {
                printf("\nVtop e_break at step %d (PC=%u).\n", step, tb.dut->pc);
            }
            if (g_ebreak_hit&&miniemu.ebreak_flag) {
                printf("\nVtop e_break and emu both stop.\n");
                break;
            }

            // 提取当前 CPU 状态
            GprSnapshot semu_gpr = extract_gpr(miniemu);
            uint32_t semu_pc = miniemu.PC;

            GprSnapshot vtop_gpr = tb.get_gpr();

            // 显示当前状态
            print_state("SEMU", semu_pc, semu_gpr);
            print_state("vtop",tb.dut->pc,vtop_gpr);

            if(semu_pc != tb.dut->pc){
                printf("\nVtop and emu pc differs!!.\n");
            }

            for(int i = 0; i < minirv_emu:: GPR_SIZE; i++){
                if(semu_gpr[i]!=vtop_gpr[i]){
                    printf("\nVtop and emu gpr[%d] differs!!.\n",i);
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


