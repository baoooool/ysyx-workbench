#ifndef MINIRV_PMEM_H
#define MINIRV_PMEM_H

#include <cstdint>
#include <cstddef>
#include <vector>
#include <algorithm>
#include <cstdio>

class Pmem {
public:
    static constexpr std::size_t MEM_SIZE = 1024;

    Pmem() : memory_(MEM_SIZE, 0) {}   // 初始化：分配并清零

    int pmem_read(int raddr) {
        std::size_t addr = static_cast<std::size_t>(raddr) & ~uint32_t(0x3);
        check_range(addr);
        uint32_t data = 0;
        for (std::size_t i = 0; i < 4; ++i) {
            data |= static_cast<uint32_t>(memory_[addr + i]) << (8 * i);
        }
        return static_cast<int>(data);
    }

    void pmem_write(int waddr, int wdata, char wmask) {
        std::size_t addr = static_cast<std::size_t>(waddr) & ~uint32_t(0x3);
        check_range(addr);
        for (std::size_t i = 0; i < 4; ++i) {
            if (wmask & (1 << i)) {
                memory_[addr + i] = static_cast<uint8_t>(wdata >> (8 * i));
            }
        }
    }

    void load_blob(std::size_t addr, const uint8_t* data, std::size_t len) {
        check_range(addr + len);
        std::copy_n(data, len, memory_.begin() + static_cast<long>(addr));
    }

private:
    void check_range(std::size_t addr) {
        if (addr + 4 > MEM_SIZE) {
            printf("PMEM access out of range");
        }
    }

    std::vector<uint8_t> memory_;
};

#endif
