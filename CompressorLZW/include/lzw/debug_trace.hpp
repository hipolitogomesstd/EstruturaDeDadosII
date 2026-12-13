#ifndef LZW_DEBUG_TRACE_HPP
#define LZW_DEBUG_TRACE_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <ostream>
#include <vector>

#include "lzw/types.hpp"

namespace lzw {

/// Entrada aprendida: code = (prefix, suffix).
struct NewEntry {
    Code code;
    Code prefix;
    Byte suffix;
};

/**
 * Imprime o rastro do modo --debug. Fica separado para que o laço do codificador e o do
 * decodificador contenham só o algoritmo.
 */
class DebugTrace {
public:
    explicit DebugTrace(std::ostream& out) : out_(out) {}

    void onCompressStart(std::uint8_t max_bits);
    void onDecompressStart(std::uint8_t max_bits);

    void onEncodeStep(std::size_t step,
                      std::uint8_t bit_width,
                      const std::vector<Byte>& word,
                      Code emitted_code,
                      const std::optional<NewEntry>& new_entry);

    void onDecodeStep(std::size_t step,
                      std::uint8_t bit_width,
                      Code read_code,
                      const std::vector<Byte>& word,
                      const std::optional<NewEntry>& new_entry,
                      const std::vector<Byte>& new_word,
                      bool is_kwkwk);

    void onWidthChange(std::uint8_t new_width);
    void onDictionaryFull(Code entries);
    void onReset(std::uint8_t clear_width);
    void onEof(std::uint8_t bit_width);

private:
    void printNewEntry(const std::optional<NewEntry>& new_entry, const std::vector<Byte>& word);

    std::ostream& out_;
};

}  // namespace lzw

#endif  // LZW_DEBUG_TRACE_HPP
