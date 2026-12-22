
#ifndef MINIRV_PMEM_H
#define MINIRV_PMEM_H

#include <cstdint>
#include <cstddef>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstdlib>

class Pmem {
public:
    static constexpr std::size_t MEM_SIZE = 128 * 1024 * 1024;
    static constexpr std::size_t MEM_OFFSET = 0x80000000;

    Pmem() : memory_(MEM_SIZE, 0) {}

    // 将物理地址转换成 PMEM 内部偏移
    static std::size_t addr_to_offset(
        std::uint64_t paddr,
        std::size_t len
    ) {
        const std::uint64_t base = MEM_OFFSET;

        if (paddr < base) {
            std::fprintf(stderr,
                "[PMEM ERROR] address below PMEM: 0x%08llx\n",
                static_cast<unsigned long long>(paddr));
            std::abort();
        }

        const std::uint64_t offset = paddr - base;

        if (offset > MEM_SIZE || len > MEM_SIZE - offset) {
            std::fprintf(stderr,
                "[PMEM ERROR] access out of range: "
                "paddr=0x%08llx, len=%zu\n",
                static_cast<unsigned long long>(paddr), len);
            std::abort();
        }

        return static_cast<std::size_t>(offset);
    }

    int pmem_read(int raddr) {
        std::uint32_t a =
            static_cast<std::uint32_t>(raddr) & ~std::uint32_t(0x3);

        std::size_t addr = addr_to_offset(a, 4);

        std::uint32_t data = 0;

        for (std::size_t i = 0; i < 4; ++i) {
            data |= static_cast<std::uint32_t>(memory_[addr + i])
                    << (8 * i);
        }

        return static_cast<int>(data);
    }

    void pmem_write(int waddr, int wdata, char wmask) {
        std::uint32_t a =
            static_cast<std::uint32_t>(waddr) & ~std::uint32_t(0x3);

        std::size_t addr = addr_to_offset(a, 4);

        for (std::size_t i = 0; i < 4; ++i) {
            if (wmask & (1 << i)) {
                memory_[addr + i] =
                    static_cast<std::uint8_t>(wdata >> (8 * i));
            }
        }
    }

    void load_blob(
        std::size_t addr,
        const std::uint8_t* data,
        std::size_t len
    ) {
        std::size_t offset = addr_to_offset(addr, len);

        if (len != 0 && data == nullptr) {
            std::fprintf(stderr, "[PMEM ERROR] null source buffer\n");
            std::abort();
        }

        std::copy_n(data, len, memory_.begin() + offset);
    }

private:
    std::vector<std::uint8_t> memory_;
};

#endif
