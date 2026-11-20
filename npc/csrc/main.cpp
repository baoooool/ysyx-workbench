
#include <iostream>
#include <cstdlib>
#include <cstdint>

#include "Vtop.h"
#include "verilated.h"
#include "verilated_vcd_c.h"

int main(int argc, char** argv) {

    // =====================================================
    // 1. 创建 Verilator 仿真上下文
    // =====================================================

    VerilatedContext context;

    context.commandArgs(argc, argv);

    // 开启波形追踪
    context.traceEverOn(true);

    // 创建 Verilog 顶层模块
    Vtop top{&context};


    // =====================================================
    // 2. 创建 VCD 波形记录器
    // =====================================================

    VerilatedVcdC tfp;

    top.trace(&tfp, 99);

    tfp.open("wave.vcd");


    // =====================================================
    // 3. 设置仿真时钟
    // =====================================================

    // timescale 1ns/1ps
    // 5000 个时间精度单位 = 5000ps = 5ns
    constexpr uint64_t HALF_PERIOD = 5000;

    // 记录测试失败次数
    int failed = 0;


    // =====================================================
    // 4. 初始化输入信号
    // =====================================================

    top.clk = 0;
    top.rst_n = 0;
    top.en = 0;

    top.eval();

    // 记录初始状态
    tfp.dump(context.time());


    // =====================================================
    // 5. 定义时钟边沿函数
    // =====================================================

    // 上升沿
    auto rising_edge = [&]() {

        context.timeInc(HALF_PERIOD);

        top.clk = 1;

        top.eval();

        tfp.dump(context.time());
    };


    // 下降沿，同时更新控制信号
    auto falling_edge = [&](int rst_n, int en) {

        context.timeInc(HALF_PERIOD);

        top.clk = 0;

        top.rst_n = rst_n;
        top.en = en;

        top.eval();

        tfp.dump(context.time());
    };


    // =====================================================
    // 6. 定义测试结果检查函数
    // =====================================================

    auto check = [&](const char* name, int expected) {

        int actual = top.count;

        std::cout
            << "[t=" << context.time() / 1000.0 << " ns] "
            << name
            << " | count=" << actual
            << " expected=" << expected;

        if (actual == expected) {
            std::cout << " PASS" << std::endl;
        } else {
            std::cout << " FAIL" << std::endl;
            failed++;
        }
    };


    // =====================================================
    // 7. 定义完整测试周期
    // =====================================================

    auto run_cycle = [&](const char* name,
                         int rst_n,
                         int en,
                         int expected) {

        // 下降沿：更新控制信号
        falling_edge(rst_n, en);

        // 上升沿：触发硬件逻辑
        rising_edge();

        // 检查计数器输出
        check(name, expected);
    };


    // =====================================================
    // 8. 开始测试
    // =====================================================

    std::cout << "\n========== Counter Simulation ==========\n";

    // 测试 1：初始同步复位
    rising_edge();
    check("Initial reset", 0);


    // 测试 2：正常计数
    run_cycle("Increment 1", 1, 1, 1);
    run_cycle("Increment 2", 1, 1, 2);


    // 测试 3：使能控制
    run_cycle("Disable counter", 1, 0, 2);
    run_cycle("Enable counter", 1, 1, 3);


    // 测试 4：连续计数
    int expected = 3;

    for (int i = 0; i < 12; i++) {

        expected = (expected + 1) & 0x0F;

        run_cycle("Counting", 1, 1, expected);
    }


    // 测试 5：溢出测试
    expected = (expected + 1) & 0x0F;

    run_cycle("Overflow 15 -> 0", 1, 1, expected);


    // 测试 6：复位优先级
    run_cycle("Reset priority", 0, 1, 0);


    // 测试 7：复位后重新计数
    run_cycle("Count after reset", 1, 1, 1);


    // =====================================================
    // 9. 结束仿真
    // =====================================================

    // 最后再产生一个下降沿，完整显示最后一个高电平区间
    falling_edge(1, 1);

    // 结束 Verilog 模型
    top.final();

    // 关闭 VCD 文件
    tfp.close();


    // =====================================================
    // 10. 输出测试总结
    // =====================================================

    std::cout << "\n========== Simulation Summary ==========\n";

    if (failed == 0) {

        std::cout << "All tests passed!" << std::endl;

    } else {

        std::cout << failed << " test(s) failed!" << std::endl;

    }

    std::cout << "Waveform saved to wave.vcd" << std::endl;

    return (failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
