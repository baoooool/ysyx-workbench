#include <array>
#include <algorithm>
#include <cstddef>
#include <cstdint>

class sEMU {
public:
    static constexpr std::size_t ROM_SIZE = 256;
    static constexpr std::size_t GPR_SIZE = 4;

    std::array<uint8_t, ROM_SIZE> instruction_rom{};
    std::array<uint8_t, GPR_SIZE> GPR{};

    uint8_t PC = 0;

    std::size_t program_size = 0;

    bool inst_cycle() {

        // Check whether PC points to a loaded instruction.
        if (static_cast<std::size_t>(PC) >= program_size) {
            return false;
        }

        // ---------------------------------------------
        // Instruction fetch
        // ---------------------------------------------

        uint8_t inst = instruction_rom[PC];

        // ---------------------------------------------
        // Instruction decode
        // ---------------------------------------------

        uint8_t opcode = (inst >> 6) & 0x03;

        uint8_t rd_rs0 = (inst >> 4) & 0x03;

        uint8_t rs1 = (inst >> 2) & 0x03;

        uint8_t rs2 = inst & 0x03;

        uint8_t imm = inst & 0x0F;

        // ---------------------------------------------
        // Instruction execute
        // ---------------------------------------------

        switch (opcode) {

            // =========================================
            // 01: LI RD, IMM
            // =========================================

            case 0b01: {
                
                GPR[rd_rs0] = imm;

                PC++;

                break;
            }

            // =========================================
            // 10: ADD RD, RS1, RS2
            // =========================================

            case 0b10: {

                uint8_t add_result =
                    static_cast<uint8_t>(GPR[rs1] + GPR[rs2]);

                if (rd_rs0 != 0) {
                    GPR[rd_rs0] = add_result;
                }

                PC++;

                break;
            }

            // =========================================
            // 11: BNEZ RS0, IMM
            // =========================================

            case 0b11: {

                int8_t offset = (imm & 0x08)
                    ? static_cast<int8_t>(imm) - 16
                    : static_cast<int8_t>(imm);

                if (GPR[rd_rs0] != GPR[0]) {
                    PC = static_cast<uint8_t>(PC + offset);
                }
                else {
                    PC++;
                }

                break;
            }

            // =========================================
            // 00: Illegal instruction
            // =========================================

            case 0b00:
            default: {

                return false;
            }
        }

        return true;
    }

    bool load_instruction(const uint8_t* rom, std::size_t size) {

        if (rom == nullptr || size > ROM_SIZE) {
            return false;
        }

        instruction_rom.fill(0);

        std::copy(
            rom,
            rom + size,
            instruction_rom.begin()
        );

        program_size = size;

        PC = 0;
        GPR.fill(0);

        return true;
    }

    std::array<uint8_t, GPR_SIZE> get_gpr() {
        return GPR;
    }

};