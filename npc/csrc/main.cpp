
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <array>
#include <fstream>
#include <sstream>

#include "minirv_emu.h"
#include "program_loader.h"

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

    // ===== 加载程序到 sEMU =====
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

    printf("Loaded %zu bytes into sEMU.memory, "
        "verify OK. MEM_SIZE=%zu\n",
        loaded, minirv_emu::MEM_SIZE);

    int step = 0;
    try {
        while (step < 100) {

            bool emu_alive = miniemu.inst_cycle();
            if (!emu_alive) {
                printf("\nsEMU stopped at step %d (PC=%u).\n", step, miniemu.PC);
                break;
            }
            if (miniemu.ebreak_flag) {
                printf("\nsEMU e_break at step %d (PC=%u).\n", step, miniemu.PC);
                break;
            }

            // 提取当前 CPU 状态
            GprSnapshot semu_gpr = extract_gpr(miniemu);
            uint32_t semu_pc = miniemu.PC;

            // 显示当前状态
            print_state("SEMU", semu_pc, semu_gpr);

            step++;
        }
    }
    catch (const std::exception& e) {

        fprintf(stderr, "\n[EXCEPTION]\n");
        fprintf(stderr, "%s\n", e.what());

        exit_code = 1;
    }
    

    return 0;
}


