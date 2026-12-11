#ifndef LZW_ENCODER_DICTIONARY_HPP
#define LZW_ENCODER_DICTIONARY_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "lzw/types.hpp"

namespace lzw {

/**
 * Abstraction for the compression dictionary (ISP / DIP).
 * Every learned entry is strictly indexed by the pair (prefix_code, suffix_byte)
 * to guarantee O(1) expected lookup independent of string length.
 */
class IEncoderDictionary {
public:
    virtual ~IEncoderDictionary() = default;

    virtual void reset() = 0;
    [[nodiscard]] virtual std::optional<Code> find(Code prefix, Byte suffix) const = 0;
    virtual Code insert(Code prefix, Byte suffix) = 0;

    [[nodiscard]] virtual Code nextCode() const noexcept = 0;
    [[nodiscard]] virtual Code capacity() const noexcept = 0;
    [[nodiscard]] virtual bool isFull() const noexcept = 0;
};

/**
 * Custom open-addressing hash table with linear probing and O(1) generation-based reset.
 *
 * - Key packing: uint32_t key = (prefix << 8) | suffix (unique for max_bits <= 16).
 * - Capacity: 2 * max_entries (power of two), guaranteeing load factor <= 0.5.
 * - Hash function: Knuth multiplicative hash with bit-mixing finalizer.
 * - Collision handling: Linear probing over a contiguous slot array.
 */
class HashEncoderDictionary final : public IEncoderDictionary {
public:
    explicit HashEncoderDictionary(Code max_entries);

    void reset() override;
    [[nodiscard]] std::optional<Code> find(Code prefix, Byte suffix) const override;
    Code insert(Code prefix, Byte suffix) override;

    [[nodiscard]] Code nextCode() const noexcept override { return next_code_; }
    [[nodiscard]] Code capacity() const noexcept override { return max_entries_; }
    [[nodiscard]] bool isFull() const noexcept override { return next_code_ >= max_entries_; }

private:
    struct Slot {
        std::uint32_t key = 0;
        Code code = 0;
        std::uint32_t generation = 0;
    };

    [[nodiscard]] static std::uint32_t packKey(Code prefix, Byte suffix) noexcept {
        return (prefix << 8u) | static_cast<std::uint32_t>(suffix);
    }

    [[nodiscard]] std::size_t hashKey(std::uint32_t key) const noexcept {
        std::uint32_t h = key * 2654435761u;
        h ^= (h >> 16u);
        return static_cast<std::size_t>(h & mask_);
    }

    Code max_entries_;
    Code next_code_ = kFirstFreeCode;
    std::vector<Slot> table_;
    std::uint32_t mask_ = 0;
    std::uint32_t generation_ = 1;
};

}  // namespace lzw

#endif  // LZW_ENCODER_DICTIONARY_HPP
