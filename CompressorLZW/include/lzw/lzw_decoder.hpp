#ifndef LZW_DECODER_HPP
#define LZW_DECODER_HPP

#include <istream>
#include <ostream>

#include "lzw/debug_trace.hpp"

namespace lzw {

/**
 * Valida o cabeçalho de input e descomprime os dados em output.
 * Lança FormatError se o arquivo for malformado. trace pode ser nulo.
 */
void decompress(std::istream& input, std::ostream& output, DebugTrace* trace = nullptr);

}  // namespace lzw

#endif  // LZW_DECODER_HPP
