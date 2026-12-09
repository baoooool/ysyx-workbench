#ifndef PROGRAM_LOADER_H
#define PROGRAM_LOADER_H

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "minirv_emu.h"


// Program HEX loader for minirv_emu.
// Format: one 8-bit byte per token, sequential addresses, little-endian
// byte order for 32-bit instructions. Supports // comments.
// Does not support @ADDR, 0x-prefixes, or 32-bit instruction words.
namespace program_loader {

namespace detail {

inline bool parse_hex_byte(const std::string& token,
                           std::uint8_t& value,
                           const std::string& path,
                           std::size_t line_number) {
    if (token.size() != 2) {
        std::cerr << "ERROR: " << path << ':' << line_number
                  << ": each token must contain exactly 2 hex digits; got '"
                  << token << "'\n";
        return false;
    }

    unsigned int parsed = 0;
    for (unsigned char ch : token) {
        if (!std::isxdigit(ch)) {
            std::cerr << "ERROR: " << path << ':' << line_number
                      << ": invalid hex byte token '" << token << "'\n";
            return false;
        }

        parsed <<= 4;
        if (ch >= '0' && ch <= '9') {
            parsed |= static_cast<unsigned int>(ch - '0');
        } else if (ch >= 'a' && ch <= 'f') {
            parsed |= static_cast<unsigned int>(ch - 'a' + 10);
        } else {
            parsed |= static_cast<unsigned int>(ch - 'A' + 10);
        }
    }

    value = static_cast<std::uint8_t>(parsed);
    return true;
}

} // namespace detail

// Parse the HEX file into bytes without modifying the EMU.
// One token = one byte; token order = increasing ROM byte address.
inline bool read_hex_file(const std::string& path,
                          std::vector<std::uint8_t>& bytes) {
    std::ifstream fin(path);
    if (!fin.is_open()) {
        std::cerr << "ERROR: cannot open HEX file '" << path
                  << "' (check the working directory)\n";
        return false;
    }

    bytes.clear();
    std::string line;
    std::size_t line_number = 0;

    while (std::getline(fin, line)) {
        ++line_number;

        // Remove // comments. The remaining tokens are whitespace-separated.
        const std::size_t comment_pos = line.find("//");
        if (comment_pos != std::string::npos) {
            line.erase(comment_pos);
        }

        std::istringstream line_stream(line);
        std::string token;
        while (line_stream >> token) {
            if (bytes.size() >= minirv_emu::MEM_SIZE) {
                std::cerr << "ERROR: program exceeds MEM_SIZE = "
                          << minirv_emu::MEM_SIZE << " bytes\n";
                return false;
            }

            std::uint8_t byte_value = 0;
            if (!detail::parse_hex_byte(token, byte_value, path, line_number)) {
                return false;
            }
            bytes.push_back(byte_value);
        }
    }

    if (fin.bad()) {
        std::cerr << "ERROR: I/O error while reading HEX file '" << path << "'\n";
        return false;
    }

    if (bytes.empty()) {
        std::cerr << "ERROR: HEX file is empty: '" << path << "'\n";
        return false;
    }

    // The current EMU only supports 32-bit instructions (no RVC yet).
    if ((bytes.size() % 4u) != 0u) {
        std::cerr << "ERROR: program contains " << bytes.size()
                  << " bytes; size must be a multiple of 4 for this RV32 EMU\n";
        return false;
    }

    return true;
}

// Read the file and load it into emu.memory.
// On success, 'program' receives the parsed bytes and emu.program_size is set.
// As in the original fill_semu_rom(), ROM is cleared first, but PC and GPR
// are deliberately left unchanged.
inline bool load_program(minirv_emu& emu,
                         const std::string& path,
                         std::vector<std::uint8_t>& program) {
    std::vector<std::uint8_t> parsed_program;
    if (!read_hex_file(path, parsed_program)) {
        return false;
    }

    // read_hex_file() already checks this; keep the guard at the copy boundary.
    if (parsed_program.size() > minirv_emu::MEM_SIZE) {
        std::cerr << "ERROR: program exceeds sEMU ROM capacity\n";
        return false;
    }

    // Keep the behavior of the original fill_semu_rom(): clear all ROM bytes,
    // copy the program, then record its exact byte length.
    emu.memory.fill(0x00);
    std::copy(parsed_program.begin(),
              parsed_program.end(),
              emu.memory.begin());
    emu.program_size = parsed_program.size();

    // Verify the copy before reporting success.
    for (std::size_t i = 0; i < parsed_program.size(); ++i) {
        if (emu.memory[i] != parsed_program[i]) {
            std::cerr << "ERROR: ROM verify failed at byte address " << i
                      << ": file=0x" << std::hex
                      << static_cast<unsigned int>(parsed_program[i])
                      << ", ROM=0x"
                      << static_cast<unsigned int>(emu.memory[i])
                      << std::dec << '\n';
            return false;
        }
    }

    program = parsed_program;
    return true;
}

} // namespace program_loader

#endif // MINIRV_PROGRAM_LOADER_H
