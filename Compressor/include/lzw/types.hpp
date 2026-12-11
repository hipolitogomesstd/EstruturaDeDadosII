#ifndef LZW_TYPES_HPP
#define LZW_TYPES_HPP

#include <cstdint>
#include <stdexcept>
#include <string>

namespace lzw {

using Code = std::uint32_t;
using Byte = std::uint8_t;

inline constexpr Code kAlphabetSize = 256;
inline constexpr Code kClearCode = 256;
inline constexpr Code kEofCode = 257;
inline constexpr Code kFirstFreeCode = 258;
inline constexpr Code kInvalidCode = 0xFFFFFFFFu;

inline constexpr std::uint8_t kMinBitWidth = 9;
inline constexpr std::uint8_t kMinAllowedMaxBitWidth = 12;
inline constexpr std::uint8_t kDefaultMaxBitWidth = 16;
inline constexpr std::uint8_t kMaxAllowedMaxBitWidth = 16;

enum class DictionaryFullStrategy : std::uint8_t {
    Reset = 0,
    Freeze = 1,
};

struct CodecConfig {
    std::uint8_t min_bits = kMinBitWidth;
    std::uint8_t max_bits = kDefaultMaxBitWidth;
    DictionaryFullStrategy strategy = DictionaryFullStrategy::Reset;

    [[nodiscard]] Code maxEntries() const noexcept {
        return static_cast<Code>(1u) << max_bits;
    }
};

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
