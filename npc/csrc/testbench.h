#ifndef TESTBENCH_H
#define TESTBENCH_H

#include <cstdint>
#include <cstddef>
#include <array>
#include <memory>

#include "Vtop.h"

// ------------------------------------------------------------
// Testbench
// ------------------------------------------------------------
class Testbench {
public:
    static constexpr std::size_t GPR_SIZE = 32;

    // Verilator DUT
    std::unique_ptr<Vtop> dut;

    // 构造函数
    Testbench()
        : dut(std::make_unique<Vtop>())
    {
        dut->clk = 0;
        dut->rst_n = 0;
        dut->eval();
    }

    // 析构函数
    ~Testbench() {
        if (dut) {
            dut->final();
        }
    }

    // 执行一个时钟周期
    void single_cycle() {
        dut->clk = 1;
        dut->eval();

        dut->clk = 0;
        dut->eval();

        dut->clk = 1;
        dut->eval();
    }

    // 复位
    void reset(int cycles = 5) {
        dut->rst_n = 0;

        for (int i = 0; i < cycles; ++i) {
            single_cycle();
        }

        dut->rst_n = 1;
        dut->eval();
    }

    // 提取 GPR
    std::array<uint32_t, GPR_SIZE> get_gpr() {
        dut->eval();

        std::array<uint32_t, GPR_SIZE> out{};

        for (std::size_t i = 0; i < GPR_SIZE; ++i) {
            out[i] = static_cast<uint32_t>(dut->gpr_out[i])
                     & 0xFFFFFFFFu;
        }

        return out;
    }
};

#endif // TESTBENCH_H