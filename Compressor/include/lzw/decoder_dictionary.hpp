#ifndef LZW_DECODER_DICTIONARY_HPP
#define LZW_DECODER_DICTIONARY_HPP

#include <cstdint>
#include <vector>

#include "lzw/types.hpp"

namespace lzw {

/**
 * Abstraction for the decompression dictionary (ISP / DIP).
 * Supports O(1) direct-indexed lookup, O(1) first-byte query (for KwKwK),
 * and iterative O(length) byte-sequence reconstruction.
 */
class IDecoderDictionary {
public:
    virtual ~IDecoderDictionary() = default;

    virtual void reset() = 0;
    [[nodiscard]] virtual bool contains(Code code) const noexcept = 0;
    virtual Code insert(Code prefix, Byte suffix) = 0;
    [[nodiscard]] virtual Byte firstByte(Code code) const = 0;
    virtual void decode(Code code, std::vector<Byte>& out_buffer) const = 0;

    [[nodiscard]] virtual Code nextCode() const noexcept = 0;
    [[nodiscard]] virtual Code capacity() const noexcept = 0;
    [[nodiscard]] virtual bool isFull() const noexcept = 0;
};

/**
 * Direct-indexed vector of (prefix, suffix, first_byte, length) nodes.
 * Guarantees O(1) access by code and non-recursive O(length) reconstruction.
 */
class ArrayDecoderDictionary final : public IDecoderDictionary {
public:
    explicit ArrayDecoderDictionary(Code max_entries);

    void reset() override;
    [[nodiscard]] bool contains(Code code) const noexcept override;
    Code insert(Code prefix, Byte suffix) override;
    [[nodiscard]] Byte firstByte(Code code) const override;
    void decode(Code code, std::vector<Byte>& out_buffer) const override;

    [[nodiscard]] Code nextCode() const noexcept override { return next_code_; }
    [[nodiscard]] Code capacity() const noexcept override { return max_entries_; }
    [[nodiscard]] bool isFull() const noexcept override { return next_code_ >= max_entries_; }

private:
    struct Entry {
        Code prefix = kInvalidCode;
        Byte suffix = 0;
        Byte first_byte = 0;
        std::uint32_t length = 0;
    };

    Code max_entries_;
    Code next_code_ = kFirstFreeCode;
    std::vector<Entry> entries_;
};

}  // namespace lzw

#endif  // LZW_DECODER_DICTIONARY_HPP
