#ifndef LZW_FILE_HEADER_HPP
#define LZW_FILE_HEADER_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <ostream>

#include "lzw/types.hpp"

namespace lzw {

/**
 * Cabeçalho do arquivo comprimido (8 bytes):
 *   [0..3] identificador "LZW1"
 *   [4]    versão do formato (1)
 *   [5]    largura inicial dos códigos (9)
 *   [6]    largura máxima dos códigos (12 a 16)
 *   [7]    estratégia de dicionário cheio (0 = reset, a única suportada)
 */
class FileHeader {
public:
    static constexpr std::array<Byte, 4> kMagic = {'L', 'Z', 'W', '1'};
    static constexpr Byte kFormatVersion = 1;
    static constexpr Byte kResetStrategy = 0;
    static constexpr std::size_t kHeaderSize = 8;

    static void write(std::ostream& output, std::uint8_t max_bits);

    /// Valida o cabeçalho e devolve a largura máxima dos códigos.
    [[nodiscard]] static std::uint8_t read(std::istream& input);
};

}  // namespace lzw

#endif  // LZW_FILE_HEADER_HPP
