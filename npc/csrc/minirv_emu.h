
#ifndef MINIRV_EMU_H
#define MINIRV_EMU_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

class minirv_emu {
public:
    static constexpr std::size_t MEM_SIZE = 128 * 1024 * 1024;
    static constexpr std::size_t GPR_SIZE = 32;
    static constexpr std::size_t MEM_OFFSET = 0x80000000;

    std::vector<std::uint8_t> memory;
    std::array<std::uint32_t, GPR_SIZE> GPR{};

    int uart_status = 1;
    int current_time_low32 = 0;
    int current_time_upper32 = 0;

    std::uint32_t PC = MEM_OFFSET;
    std::uint32_t ebreak_flag = 0;

    // 已加载的程序字节数
    std::size_t program_size = 0;

    minirv_emu()
        : memory(MEM_SIZE, 0)
    {
    }

    // 计算有效地址，并检查本次访问的内存范围
    std::uint32_t address_check_and_get(
        const char* tag,
        std::uint32_t rs1,
        std::uint32_t offset,
        std::size_t access_size
    ) const {
        // RV32 地址计算，按 32 位无符号数进行运算
        std::uint32_t address = rs1 + offset;

        address = address - MEM_OFFSET;

        std::size_t addr = static_cast<std::size_t>(address);

        if (access_size == 0 ||
            addr > memory.size() ||
            access_size > memory.size() - addr) {

            std::printf(
                "%s: memory access out of range, address = 0x%08x\n",
                tag,
                static_cast<unsigned int>(address)
            );

            throw std::out_of_range(
                "minirv_emu: memory access out of range"
            );
        }

        return address;
    }

    bool inst_cycle() {

        // 保证 x0 恒为 0
        GPR[0] = 0;

        // 检查程序大小是否合法
        if (program_size > memory.size()) {
            std::printf("program size exceeds memory size\n");
            return false;
        }

        // RV32I 基本指令按 4 字节对齐
        if ((PC & 0x3u) != 0) {
            std::printf("PC is not aligned to 4 bytes\n");
            return false;
        }

        // 检查是否还有完整的 4 字节指令可以读取
        std::size_t pc = static_cast<std::size_t>(PC);

        pc = pc - MEM_OFFSET;
        
        if (pc > program_size ||
            program_size - pc < 4) {
            std::printf("PC exceeds loaded program\n");
            return false;
        }

        // 小端序读取 32 bit 指令
        std::uint32_t inst =
            static_cast<std::uint32_t>(memory[pc]) |
            (static_cast<std::uint32_t>(memory[pc + 1]) << 8) |
            (static_cast<std::uint32_t>(memory[pc + 2]) << 16) |
            (static_cast<std::uint32_t>(memory[pc + 3]) << 24);

        // =====================================================
        // Instruction decode
        // =====================================================

        const std::uint32_t opcode = inst & 0x7F;

        const std::uint32_t rd = (inst >> 7) & 0x1F;

        const std::uint32_t func3 = (inst >> 12) & 0x07;
        const std::uint32_t func7 = (inst >> 25) & 0x7F;
        const std::uint32_t func12 = (inst >> 20) & 0xFFF;

        const std::uint32_t rs1 = (inst >> 15) & 0x1F;
        const std::uint32_t old_gpr_rs1 = GPR[rs1];

        const std::uint32_t rs2 = (inst >> 20) & 0x1F;
        const std::uint32_t old_gpr_rs2 = GPR[rs2];

        // I-type immediate
        const std::uint32_t imm_11_0 = (inst >> 20) & 0xFFF;

        const std::uint32_t signed_imm_11_0 =
            (imm_11_0 & 0x800u)
                ? (imm_11_0 | 0xFFFFF000u)
                : imm_11_0;

        // U-type immediate
        const std::uint32_t imm_31_12 = inst & 0xFFFFF000u;

        // S-type immediate
        const std::uint32_t imm_s =
            (((inst >> 25) & 0x7F) << 5) |
            ((inst >> 7) & 0x1F);

        const std::uint32_t imm_s_signed =
            (imm_s & 0x800u)
                ? (imm_s | 0xFFFFF000u)
                : imm_s;

        // =====================================================
        // Instruction execute
        // =====================================================

        // ADDI
        if ((opcode == 0x13) && (func3 == 0x0)) {

            GPR[rd] = old_gpr_rs1 + signed_imm_11_0;
            PC += 4;
        }

        // JALR
        else if ((opcode == 0x67) && (func3 == 0x0)) {

            GPR[rd] = PC + 4;
            PC = (old_gpr_rs1 + signed_imm_11_0) & ~1u;
        }

        // ADD
        else if ((opcode == 0x33) &&
                 (func3 == 0x00) &&
                 (func7 == 0x00)) {

            GPR[rd] = old_gpr_rs1 + old_gpr_rs2;
            PC += 4;
        }

        // LUI
        else if (opcode == 0x37) {

            GPR[rd] = imm_31_12;
            PC += 4;
        }

        // LW
        else if ((opcode == 0x03) && (func3 == 0x02)) {
            if(old_gpr_rs1+signed_imm_11_0 == 0x20000000) {  // 检查时间
                // printf(
                //     "\n[EMU TIMER READ]\n"
                //     "PC       = 0x%08X\n"
                //     "rd       = x%u\n"
                //     "low32    = 0x%08X\n",
                //     PC,
                //     rd,
                //     current_time_low32
                // );
                GPR[rd] = current_time_low32;
            }
            else if(old_gpr_rs1+signed_imm_11_0 == 0x20000004){
                // printf(
                //     "\n[EMU TIMER READ]\n"
                //     "PC       = 0x%08X\n"
                //     "rd       = x%u\n"
                //     "upper32    = 0x%08X\n",
                //     PC,
                //     rd,
                //     current_time_upper32
                // );
                GPR[rd] = current_time_upper32;
            }
            else{
                std::uint32_t address =
                    address_check_and_get(
                        "LW",
                        old_gpr_rs1,
                        signed_imm_11_0,
                        4
                    );

                GPR[rd] =
                    static_cast<std::uint32_t>(memory[address]) |
                    (static_cast<std::uint32_t>(memory[address + 1]) << 8) |
                    (static_cast<std::uint32_t>(memory[address + 2]) << 16) |
                    (static_cast<std::uint32_t>(memory[address + 3]) << 24);
            }
            PC += 4;
        }

        // LBU
        else if ((opcode == 0x03) && (func3 == 0x04)) {
            if(old_gpr_rs1+signed_imm_11_0 == 0x10000004) {  // 检查UART状态位
                GPR[rd] = uart_status;
            }
            else{

                std::uint32_t address =
                    address_check_and_get(
                        "LBU",
                        old_gpr_rs1,
                        signed_imm_11_0,
                        1
                    );

                GPR[rd] = static_cast<std::uint32_t>(memory[address]);
            }
                PC += 4;
                    
        }

        // SW
        else if ((opcode == 0x23) && (func3 == 0x02)) {


            std::uint32_t address =
                address_check_and_get(
                    "SW",
                    old_gpr_rs1,
                    imm_s_signed,
                    4
                );

            memory[address] =
                static_cast<std::uint8_t>(old_gpr_rs2);

            memory[address + 1] =
                static_cast<std::uint8_t>(old_gpr_rs2 >> 8);

            memory[address + 2] =
                static_cast<std::uint8_t>(old_gpr_rs2 >> 16);

            memory[address + 3] =
                static_cast<std::uint8_t>(old_gpr_rs2 >> 24);

            PC += 4;
        }

        // SB
        else if ((opcode == 0x23) && (func3 == 0x00)) {

            if (old_gpr_rs1+imm_s_signed == 0x10000000) {  // 写入UART
                //printf("\n[EMU] UART USED\n"); // 在stdio.h中定义
            }
            else{

            std::uint32_t address =
                address_check_and_get(
                    "SB",
                    old_gpr_rs1,
                    imm_s_signed,
                    1
                );

            memory[address] =
                static_cast<std::uint8_t>(old_gpr_rs2);
            }

            PC += 4;
        }
        //EBREAK
        else if((opcode == 0x73 && func3 == 0x00 && func12 == 0x01)) {
            std::printf(
                "EBREAK: 0x%08x, PC = 0x%08x\n",
                static_cast<unsigned int>(inst),
                static_cast<unsigned int>(PC)
            );
            ebreak_flag = 1;
        }

        // Unsupported instruction
        else {
            std::printf(
                "Unsupported instruction: 0x%08x, PC = 0x%08x\n",
                static_cast<unsigned int>(inst),
                static_cast<unsigned int>(PC)
            );

            return false;
        }

        // 再次保证 x0 恒为 0
        GPR[0] = 0;

        return true;
    }

    std::array<std::uint32_t, GPR_SIZE> get_gpr() const {
        return GPR;
    }
};

#endif
