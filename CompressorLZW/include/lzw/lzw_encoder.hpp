#ifndef LZW_ENCODER_HPP
#define LZW_ENCODER_HPP

#include <cstdint>
#include <istream>
#include <ostream>

#include "lzw/debug_trace.hpp"
#include "lzw/types.hpp"

namespace lzw {

/**
 * Comprime input em output, incluindo o cabeçalho.
 * trace pode ser nulo: nesse caso nada é impresso.
 */
void compress(std::istream& input,
              std::ostream& output,
              DebugTrace* trace = nullptr,
              std::uint8_t max_bits = kMaxBitWidth);

}  // namespace lzw

#endif  // LZW_ENCODER_HPP
