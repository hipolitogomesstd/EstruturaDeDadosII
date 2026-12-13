#ifndef LZW_TYPES_HPP
#define LZW_TYPES_HPP

#include <cstdint>
#include <stdexcept>

namespace lzw {

using Code = std::uint32_t;
using Byte = std::uint8_t;

// 0..255 são as raízes; 256 e 257 são reservados; as palavras aprendidas começam em 258.
inline constexpr Code kAlphabetSize = 256;
inline constexpr Code kClearCode = 256;
inline constexpr Code kEofCode = 257;
inline constexpr Code kFirstFreeCode = 258;

inline constexpr std::uint8_t kMinBitWidth = 9;
inline constexpr std::uint8_t kMinAllowedMaxBitWidth = 12;
inline constexpr std::uint8_t kMaxBitWidth = 16;

/// Quantidade de códigos (M no pseudocódigo) para uma largura máxima.
inline constexpr Code maxEntries(std::uint8_t max_bits) noexcept {
    return Code{1} << max_bits;
}

/**
 * Regra de troca de largura, usada igualmente pelo codificador e pelo decodificador.
 * Deve ser consultada logo depois de cada código c. next_code é o próximo índice livre
 * do decodificador após processar c, que é o do codificador antes de inserir a entrada
 * gerada em c. Se ele vale 2^bit_width, o código seguinte pode não caber na largura atual.
 */
inline constexpr bool needsWiderCode(Code next_code,
                                     std::uint8_t bit_width,
                                     std::uint8_t max_bits) noexcept {
    return bit_width < max_bits && next_code == (Code{1} << bit_width);
}

class LzwError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class CliError : public LzwError {
public:
    using LzwError::LzwError;
};

class IoError : public LzwError {
public:
    using LzwError::LzwError;
};

class FormatError : public LzwError {
public:
    using LzwError::LzwError;
};

}  // namespace lzw

#endif  // LZW_TYPES_HPP
