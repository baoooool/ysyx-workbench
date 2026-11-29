
#include <iostream>
#include <iomanip>
#include <vector>
#include <cstdint>

#include "Vps2_receiver.h"
#include "verilated.h"
#include "verilated_vcd_c.h"

// ============================================================
// Simulation configuration
// ============================================================

// FPGA system clock: 50 MHz
// System clock period: 20 ns
//
// PS/2 clock frequency: approximately 16.7 kHz
// PS/2 clock period: approximately 60 us
//
// Half period = 30 us = 1500 system clock cycles
constexpr int PS2_HALF_PERIOD_CYCLES = 1500;

// ============================================================
// Testbench
// ============================================================

class Testbench {
public:

    Vps2_receiver dut;
    VerilatedVcdC trace;

    vluint64_t sim_time = 0;

    bool prev_valid = false;

    std::vector<uint8_t> received_data;

    // --------------------------------------------------------
    // Constructor
    // --------------------------------------------------------

    Testbench() {

        Verilated::traceEverOn(true);

        // Initial signal values
        dut.clk      = 0;
        dut.rst_n    = 0;
        dut.ps2_clk  = 1;
        dut.ps2_data = 1;

        // Enable waveform tracing
        dut.trace(&trace, 99);
        trace.open("ps2_receiver.vcd");

        eval();
    }

    // --------------------------------------------------------
    // Destructor
    // --------------------------------------------------------

    ~Testbench() {

        trace.close();

        dut.final();
    }

    // --------------------------------------------------------
    // Evaluate DUT and monitor outputs
    // --------------------------------------------------------

    void eval() {

        dut.eval();

        trace.dump(sim_time);
        sim_time += 10;  // 10 ns per simulation half-step

        // Monitor data_valid rising edge
        bool valid = (dut.data_valid != 0);

        if (valid && !prev_valid) {

            uint8_t value = static_cast<uint8_t>(dut.data);

            received_data.push_back(value);

            std::cout
                << "[RX] data_valid = 1, data = 0x"
                << std::hex
                << std::uppercase
                << std::setw(2)
                << std::setfill('0')
                << static_cast<int>(value)
                << std::dec
                << std::endl;
        }

        prev_valid = valid;
    }

    // --------------------------------------------------------
    // One FPGA system clock cycle
    // --------------------------------------------------------

    void tick() {

        dut.clk = 0;
        eval();

        dut.clk = 1;
        eval();
    }

    // --------------------------------------------------------
    // Run N system clock cycles
    // --------------------------------------------------------

    void run_cycles(int cycles) {

        for (int i = 0; i < cycles; i++) {
            tick();
        }
    }

    // --------------------------------------------------------
    // Reset
    // --------------------------------------------------------

    void reset() {

        std::cout << "\n========== RESET ==========\n";

        dut.clk      = 0;
        dut.rst_n    = 0;
        dut.ps2_clk  = 1;
        dut.ps2_data = 1;

        run_cycles(10);

        dut.rst_n = 1;

        run_cycles(10);

        std::cout << "[RESET] Done\n";
    }

    // --------------------------------------------------------
    // Calculate PS/2 odd parity bit
    // --------------------------------------------------------

    uint8_t odd_parity(uint8_t data) {

        int ones = 0;

        for (int i = 0; i < 8; i++) {
            ones += (data >> i) & 0x01;
        }

        // Total number of 1s including parity must be odd
        return (ones % 2 == 0) ? 1 : 0;
    }

    // --------------------------------------------------------
    // Send one PS/2 bit
    //
    // Data is prepared while CLK is high.
    // Receiver samples DATA at CLK falling edge.
    // --------------------------------------------------------

    void send_bit(uint8_t bit) {

        // Prepare data
        dut.ps2_data = bit;

        // Data setup time
        run_cycles(PS2_HALF_PERIOD_CYCLES);

        // Falling edge: receiver samples data
        dut.ps2_clk = 0;

        run_cycles(PS2_HALF_PERIOD_CYCLES);

        // Rising edge
        dut.ps2_clk = 1;
    }

    // --------------------------------------------------------
    // Send one complete PS/2 frame
    //
    // Frame:
    // START + 8 DATA + PARITY + STOP
    //
    // Data transmission order: LSB first
    //
    // corrupt_parity:
    //     1 = deliberately send wrong parity
    //
    // bad_stop:
    //     1 = deliberately send STOP = 0
    // --------------------------------------------------------

    void send_frame(
        uint8_t data,
        bool corrupt_parity = false,
        bool bad_stop = false
    ) {

        std::cout
            << "\n[TX] Send data = 0x"
            << std::hex
            << std::uppercase
            << std::setw(2)
            << std::setfill('0')
            << static_cast<int>(data)
            << std::dec
            << std::endl;

        // 1. START bit = 0
        send_bit(0);

        // 2. Eight data bits, LSB first
        for (int i = 0; i < 8; i++) {

            uint8_t bit = (data >> i) & 0x01;

            send_bit(bit);
        }

        // 3. Odd parity bit
        uint8_t parity = odd_parity(data);

        if (corrupt_parity) {
            parity ^= 1;
            std::cout << "[TX] Inject parity error\n";
        }

        send_bit(parity);

        // 4. STOP bit
        uint8_t stop_bit = bad_stop ? 0 : 1;

        if (bad_stop) {
            std::cout << "[TX] Inject stop-bit error\n";
        }

        send_bit(stop_bit);

        // Return DATA to idle level
        dut.ps2_data = 1;

        // Leave sufficient idle time between frames
        run_cycles(PS2_HALF_PERIOD_CYCLES * 2);
    }

    // --------------------------------------------------------
    // Print received data
    // --------------------------------------------------------

    void print_received() {

        std::cout << "\n========== RECEIVED DATA ==========\n";

        for (size_t i = 0; i < received_data.size(); i++) {

            std::cout
                << "Frame "
                << i
                << " : 0x"
                << std::hex
                << std::uppercase
                << std::setw(2)
                << std::setfill('0')
                << static_cast<int>(received_data[i])
                << std::dec
                << std::endl;
        }
    }

    // --------------------------------------------------------
    // Compare received data with expected data
    // --------------------------------------------------------

    bool check_result(const std::vector<uint8_t>& expected) {

        print_received();

        std::cout << "\n========== TEST RESULT ==========\n";

        if (received_data.size() != expected.size()) {

            std::cout
                << "[FAIL] Expected "
                << expected.size()
                << " frames, received "
                << received_data.size()
                << " frames.\n";

            return false;
        }

        for (size_t i = 0; i < expected.size(); i++) {

            if (received_data[i] != expected[i]) {

                std::cout
                    << "[FAIL] Frame "
                    << i
                    << " mismatch: expected 0x"
                    << std::hex
                    << static_cast<int>(expected[i])
                    << ", got 0x"
                    << static_cast<int>(received_data[i])
                    << std::dec
                    << "\n";

                return false;
            }
        }

        std::cout << "[PASS] All received data are correct!\n";

        return true;
    }
};

// ============================================================
// Main
// ============================================================

int main(int argc, char** argv) {

    Verilated::commandArgs(argc, argv);

    Testbench tb;

    // --------------------------------------------------------
    // 1. Reset DUT
    // --------------------------------------------------------

    tb.reset();

    // --------------------------------------------------------
    // 2. Normal frames
    // --------------------------------------------------------

    tb.send_frame(0x15);  // Q make code (Set 2)
    tb.send_frame(0x1D);  // W make code (Set 2)
    tb.send_frame(0x96);  // Bit-order test

    // --------------------------------------------------------
    // 3. Invalid parity frame
    // --------------------------------------------------------

    tb.send_frame(0x55, true, false);

    // --------------------------------------------------------
    // 4. Invalid stop-bit frame
    // --------------------------------------------------------

    tb.send_frame(0xAA, false, true);

    // --------------------------------------------------------
    // 5. Test recovery after errors
    // --------------------------------------------------------

    tb.send_frame(0xF0);  // Break code prefix
    tb.send_frame(0x15);  // Q break code

    // --------------------------------------------------------
    // 6. Check results
    // --------------------------------------------------------

    const std::vector<uint8_t> expected = {
        0x15,
        0x1D,
        0x96,
        0xF0,
        0x15
    };

    bool pass = tb.check_result(expected);

    // --------------------------------------------------------
    // 7. Finish
    // --------------------------------------------------------

    std::cout << "\nWaveform: ps2_receiver.vcd\n";

    return pass ? 0 : 1;
}
