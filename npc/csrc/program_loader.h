#ifndef MINIRV_PROGRAM_LOADER_H
#define MINIRV_PROGRAM_LOADER_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "minirv_emu.h"

// 从原始 .bin 文件加载程序。
// .bin 是连续的原始字节，不是 HEX 文本；读取时不做文本解析，也不改变字节顺序。
namespace program_loader {

// 只读取文件，不修改 EMU。
inline bool read_binary_file(const std::string& path,
                             std::vector<std::uint8_t>& bytes) {
    std::ifstream fin(path, std::ios::binary | std::ios::ate);
    if (!fin.is_open()) {
        std::cerr << "ERROR: cannot open binary file '" << path
                  << "' (check the working directory)\n";
        return false;
    }

    const std::streampos end_pos = fin.tellg();
    if (end_pos == std::streampos(-1)) {
        std::cerr << "ERROR: cannot determine the size of binary file '"
                  << path << "'\n";
        return false;
    }

    const std::streamoff file_size = static_cast<std::streamoff>(end_pos);
    if (file_size <= 0) {
        std::cerr << "ERROR: binary file is empty: '" << path << "'\n";
        return false;
    }

    if (static_cast<std::uintmax_t>(file_size) > minirv_emu::MEM_SIZE) {
        std::cerr << "ERROR: program size " << file_size
                  << " bytes exceeds sEMU MEM_SIZE = "
                  << minirv_emu::MEM_SIZE << " bytes\n";
        return false;
    }

    bytes.resize(static_cast<std::size_t>(file_size));
    fin.seekg(0, std::ios::beg);
    if (!fin) {
        std::cerr << "ERROR: failed to seek to the beginning of binary file '"
                  << path << "'\n";
        bytes.clear();
        return false;
    }

    fin.read(reinterpret_cast<char*>(bytes.data()),
             static_cast<std::streamsize>(bytes.size()));
    if (fin.gcount() != static_cast<std::streamsize>(bytes.size())) {
        std::cerr << "ERROR: incomplete read while loading binary file '"
                  << path << "'\n";
        bytes.clear();
        return false;
    }

    return true;
}

// 读取 .bin，并装入 emu.memory 的起始位置。
// 成功时 program 保存文件的原始字节，emu.program_size 保存实际文件大小。
// 与原来的 HEX loader 一样，这里清空整个 EMU 内存，但不修改 PC 和 GPR。
inline bool load_program(minirv_emu& emu,
                         const std::string& path,
                         std::vector<std::uint8_t>& program) {
    std::vector<std::uint8_t> binary;
    if (!read_binary_file(path, binary)) {
        return false;
    }

    // 在拷贝边界再检查一次，避免未来调整 read_binary_file() 时越界。
    if (binary.size() > minirv_emu::MEM_SIZE) {
        std::cerr << "ERROR: program exceeds sEMU memory capacity\n";
        return false;
    }

    std::fill(emu.memory.begin(), emu.memory.end(), 0x00);
    std::copy(binary.begin(), binary.end(), emu.memory.begin());
    emu.program_size = binary.size();
    program = std::move(binary);

    return true;
}

} // namespace program_loader

#endif // MINIRV_PROGRAM_LOADER_H
