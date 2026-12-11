#ifndef LZW_FILE_HEADER_HPP
#define LZW_FILE_HEADER_HPP

#include <array>
#include <cstdint>
#include <istream>
#include <ostream>

#include "lzw/types.hpp"

namespace lzw {

/**
 * Binary header for compressed LZW files (8 bytes):
 *   [0..3] Magic bytes: "LZW1"
 *   [4]    Format version: 1
 *   [5]    Minimum bit width (9)
 *   [6]    Maximum bit width (12..16)
 *   [7]    Dictionary-full strategy (0 = Reset, 1 = Freeze)
 */
class FileHeader {
public:
    static constexpr std::array<Byte, 4> kMagic = {'L', 'Z', 'W', '1'};
    static constexpr std::uint8_t kFormatVersion = 1;
    static constexpr std::size_t kHeaderSize = 8;

    static void write(std::ostream& output, const CodecConfig& config);
    [[nodiscard]] static CodecConfig read(std::istream& input);
};

}  // namespace lzw

#endif  // LZW_FILE_HEADER_HPP
