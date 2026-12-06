// ============================================================
// main.cpp  —  Co-simulation Testbench (DUT vs sEMU)
// 程序文件: resource/program.hex  (与 Verilog $readmemh 同一文件)
// ============================================================
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <array>
#include <fstream>
#include <sstream>

#include "Vtop.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
#include "sEMU.h"                     // 注意大小写与实际文件名一致

// ------------------------------------------------------------
// Testbench
// ------------------------------------------------------------
class Testbench {
public:
    Vtop* dut;
    VerilatedVcdC* trace;
    vluint64_t sim_time = 0;
    int max_step = 50;               // 128 字节程序 + 余量

    Testbench() {
        Verilated::traceEverOn(true);
        dut = new Vtop;
        trace = new VerilatedVcdC;
        dut->trace(trace, 99);
        trace->open("top.vcd");
        dut->clk = 0;
        dut->rst_n = 0;
        dut->eval();
    }

    ~Testbench() {
        trace->close();
        dut->final();
        delete trace;
        delete dut;
    }

    void single_cycle() {
        dut->clk = 0; dut->eval();
        trace->dump(sim_time++);
        dut->clk = 1; dut->eval();
        trace->dump(sim_time++);
    }

    void reset(int cycles = 5) {
        dut->rst_n = 0;
        for (int i = 0; i < cycles; ++i) single_cycle();
        dut->rst_n = 1;
        dut->eval();
        trace->dump(sim_time++);
    }
};

// ------------------------------------------------------------
// 解析 hex 文件（兼容 $readmemh）
//  - 一行可含多个字节，空白分隔   ← 你的文件是单行 128 字节
//  - 支持 // 注释、@ADDR 地址指令
// ------------------------------------------------------------
static bool load_hex_file(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream fin(path);
    if (!fin.is_open()) {
        printf("ERROR: cannot open '%s' (检查运行目录!)\n", path.c_str());
        return false;
    }

    out.clear();
    std::string line;
    int lineno = 0;

    while (std::getline(fin, line)) {
        lineno++;

        // 去掉 // 注释
        size_t c = line.find("//");
        if (c != std::string::npos) line = line.substr(0, c);

        std::istringstream iss(line);
        std::string tok;
        // 关键：读完整行内所有 token，不止第一个
        while (iss >> tok) {
            if (tok[0] == '@') {                       // @ADDR
                unsigned long addr = 0;
                try { addr = std::stoul(tok.substr(1), nullptr, 16); }
                catch (...) {
                    printf("ERROR: line %d bad address '%s'\n", lineno, tok.c_str());
                    return false;
                }
                if (addr > out.size()) out.resize(addr, 0x00);
                continue;
            }
            unsigned long val = 0;
            try { val = std::stoul(tok, nullptr, 16); }
            catch (...) {
                printf("ERROR: line %d bad token '%s'\n", lineno, tok.c_str());
                return false;
            }
            if (val > 0xFF) {
                printf("ERROR: line %d token '%s' > 1 byte\n", lineno, tok.c_str());
                return false;
            }
            if (out.size() >= sEMU::ROM_SIZE) {
                printf("ERROR: program %zu bytes > ROM_SIZE=%zu\n",
                       out.size() + 1, sEMU::ROM_SIZE);
                return false;
            }
            out.push_back((uint8_t)val);
        }
    }
    return !out.empty();
}

// ------------------------------------------------------------
// 直接写入 sEMU 的 public rom（绕过 load_instruction）
// 返回实际加载的字节数
// ------------------------------------------------------------
static std::size_t fill_semu_rom(sEMU& semu, const std::vector<uint8_t>& prog) {
    // 先整体清零（保证与 $readmemh 未覆盖区域行为一致）
    for (std::size_t i = 0; i < sEMU::ROM_SIZE; ++i)
        semu.instruction_rom[i] = 0x00;

    // 写入程序
    std::size_t n = prog.size();
    if (n > sEMU::ROM_SIZE) n = sEMU::ROM_SIZE;
    for (std::size_t i = 0; i < n; ++i)
        semu.instruction_rom[i] = prog[i];

    semu.program_size = n;            // ← 若你的成员名不同请改这里

    // 逐字节回读校验
    for (std::size_t i = 0; i < n; ++i) {
        if (semu.instruction_rom[i] != prog[i]) {
            printf("VERIFY FAIL @ [%zu]: file=%02x instruction_rom=%02x\n",
                   i, prog[i], semu.instruction_rom[i]);
            return 0;
        }
    }
    return n;
}

// ------------------------------------------------------------
// GPR 打包 / 提取
// 约定: R0=gpr[7:0], R1=gpr[15:8], R2=gpr[23:16], R3=gpr[31:24]
// ------------------------------------------------------------
static uint32_t pack_gpr(const std::array<uint8_t, 4>& g) {
    return  (uint32_t)g[0]
          | ((uint32_t)g[1] << 8)
          | ((uint32_t)g[2] << 16)
          | ((uint32_t)g[3] << 24);
}
static inline uint8_t extract_gpr(uint32_t p, int i) {
    return (uint8_t)((p >> (i * 8)) & 0xFF);
}
static void print_state(const char* tag, uint8_t pc, uint32_t g) {
    printf("[%s] PC=%3u | R0=%3u R1=%3u R2=%3u R3=%3u\n",
           tag, pc,
           extract_gpr(g, 0), extract_gpr(g, 1),
           extract_gpr(g, 2), extract_gpr(g, 3));
}

// ------------------------------------------------------------
// main
// ------------------------------------------------------------
int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    Testbench tb;
    sEMU semu;

    // ===== 1. 解析 hex 并直接灌入 semu.instruction_rom =====
    std::vector<uint8_t> program;
    if (!load_hex_file("resource/program.hex", program)) return 1;

    printf("Parsed %zu bytes from file. First 16:", program.size());
    for (size_t i = 0; i < 16 && i < program.size(); ++i)
        printf(" %02x", program[i]);
    printf("\n");

    std::size_t loaded = fill_semu_rom(semu, program);
    if (loaded == 0) {
        printf("ERROR: sEMU instruction_rom verify failed\n");
        return 1;
    }
    printf("Loaded %zu bytes into sEMU.instruction_rom, verify OK. ROM_SIZE=%zu\n",
           loaded, sEMU::ROM_SIZE);

    // 真实程序长度（去掉末尾 0x00 填充）
    std::size_t real_size = program.size();
    while (real_size > 0 && program[real_size - 1] == 0x00) real_size--;
    printf("Real program length: %zu bytes\n", real_size);

    // ===== 2. 复位 DUT =====
    tb.reset();
    printf("Reset done, start co-simulation...\n\n");

    // ===== 3. 逐周期比对 =====
    int step = 0;
    bool has_error = false;

    while (step < tb.max_step) {
        tb.single_cycle();

        bool emu_alive = semu.inst_cycle();
        if (!emu_alive) {
            printf("\nsEMU stopped at step %d (PC=%u).\n", step, semu.PC);
            break;
        }

        uint32_t dut_gpr  = tb.dut->gpr;
        uint32_t semu_gpr = pack_gpr(semu.GPR);
        uint8_t  dut_pc   = tb.dut->pc;
        uint8_t  semu_pc  = semu.PC;

        print_state("DUT ", dut_pc,  dut_gpr);
        print_state("SEMU", semu_pc, semu_gpr);

        if (dut_pc != semu_pc) {
            printf(" !! MISMATCH: PC dut=%u emu=%u\n", dut_pc, semu_pc);
            has_error = true;
        }
        if (dut_gpr != semu_gpr) {
            has_error = true;
            printf(" !! GPR MISMATCH: dut=0x%08X emu=0x%08X\n",
                   dut_gpr, semu_gpr);
            for (int i = 0; i < 4; ++i) {
                uint8_t d = extract_gpr(dut_gpr, i);
                uint8_t r = extract_gpr(semu_gpr, i);
                if (d != r) printf(" -> R%d: dut=%u emu=%u\n", i, d, r);
            }
        }
        step++;
    }

    // ===== 4. 结果 =====
    if (has_error) { printf("\n*** TEST FAILED ***\n"); return 1; }
    printf("\n*** TEST PASSED (%d steps) ***\n", step);
    return 0;
}
