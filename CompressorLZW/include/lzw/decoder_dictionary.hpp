#ifndef LZW_DECODER_DICTIONARY_HPP
#define LZW_DECODER_DICTIONARY_HPP

#include <cstdint>
#include <vector>

#include "lzw/types.hpp"

namespace lzw {

/**
 * Dicionário do decodificador: vetor indexado diretamente pelo código.
 * O acesso a uma entrada é O(1); reconstruir uma palavra é O(tamanho da palavra).
 */
class ArrayDecoderDictionary {
public:
    explicit ArrayDecoderDictionary(Code max_entries);

    void reset() noexcept { next_code_ = kFirstFreeCode; }
    [[nodiscard]] bool contains(Code code) const noexcept;
    Code insert(Code prefix, Byte suffix);
    [[nodiscard]] Byte firstByte(Code code) const;

    /// Reconstrói em word a palavra associada ao código.
    void decode(Code code, std::vector<Byte>& word) const;

    [[nodiscard]] Code nextCode() const noexcept { return next_code_; }
    [[nodiscard]] bool isFull() const noexcept { return next_code_ >= max_entries_; }

private:
    struct Entry {
        Code prefix = 0;  // sem uso nas raízes
        Byte suffix = 0;
        Byte first_byte = 0;
        std::uint32_t length = 0;
    };

    void requireCode(Code code) const;

    Code max_entries_;
    Code next_code_ = kFirstFreeCode;
    std::vector<Entry> entries_;
};

}  // namespace lzw

#endif  // LZW_DECODER_DICTIONARY_HPP
