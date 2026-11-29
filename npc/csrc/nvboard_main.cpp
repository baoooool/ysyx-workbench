#include <nvboard.h>
#include <Vvga_ctrl.h>

#include <chrono>
#include <thread>

static TOP_NAME dut;

void nvboard_bind_all_pins(TOP_NAME* top);

// DUT 有 clk 时，选择这个版本
template <typename T>
static auto single_cycle_impl(T& d, int)
    -> decltype((void)(d.clk = 0), (void)d.eval(), void()) {

    d.clk = 0;
    d.eval();

    d.clk = 1;
    d.eval();
}

// DUT 没有 clk 时，选择这个版本
template <typename T>
static void single_cycle_impl(T& d, ...) {
    d.eval();
}

// 统一调用接口
static void single_cycle() {
    single_cycle_impl(dut, 0);
}


int main() {


    // 自动绑定引脚
    nvboard_bind_all_pins(&dut);

    // 初始化虚拟开发板
    nvboard_init();

    using namespace std::chrono;

    auto next_tick = steady_clock::now();

    while (true) {



        // 控制时钟速度：每1ns产生一个周期
        auto now = steady_clock::now();

        if (now >= next_tick) {
            // 读取虚拟开发板上的开关状态
            nvboard_update();
            single_cycle();

            next_tick = now + nanoseconds(1);
        }

        std::this_thread::sleep_for(nanoseconds(1));
    }

    return 0;
}
