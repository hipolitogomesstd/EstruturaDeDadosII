#ifndef LZW_BIT_STREAM_HPP
#define LZW_BIT_STREAM_HPP

#include <cstddef>
#include <cstdint>
#include <istream>
#include <optional>
#include <ostream>
#include <vector>

#include "lzw/types.hpp"

namespace lzw {

/**
 * Abstraction for MSB-first bit-level writing (DIP / ISP).
 */
class IBitWriter {
public:
    virtual ~IBitWriter() = default;
    virtual void writeBits(Code value, std::uint8_t bit_width) = 0;
    virtual void flush() = 0;
};

/**
 * Abstraction for MSB-first bit-level reading (DIP / ISP).
 */
class IBitReader {
public:
    virtual ~IBitReader() = default;
    [[nodiscard]] virtual std::optional<Code> readBits(std::uint8_t bit_width) = 0;
    [[nodiscard]] virtual bool hasRemainingFullBytes() = 0;
    [[nodiscard]] virtual bool hasNonZeroPaddingBits() const noexcept = 0;
};

/**
 * Buffered MSB-first bit writer that packs variable-width codes into bytes
 * using explicit bitwise shifts and masks.
 */
class BufferedBitWriter final : public IBitWriter {
public:
    static constexpr std::size_t kDefaultBufferSize = 65536;

    explicit BufferedBitWriter(std::ostream& output,
                               std::size_t buffer_size = kDefaultBufferSize);
    ~BufferedBitWriter() override;

    BufferedBitWriter(const BufferedBitWriter&) = delete;
    BufferedBitWriter& operator=(const BufferedBitWriter&) = delete;

    void writeBits(Code value, std::uint8_t bit_width) override;
    void flush() override;

private:
    void pushByte(Byte byte);
    void flushBytes();

    std::ostream& output_;
    std::vector<Byte> byte_buffer_;
    std::size_t buffer_pos_ = 0;
    std::uint64_t bit_buffer_ = 0;
    std::uint8_t bit_count_ = 0;
    bool flushed_ = false;
};

/**
 * Buffered MSB-first bit reader that unpacks variable-width codes from bytes
 * using explicit bitwise shifts and masks.
 */
class BufferedBitReader final : public IBitReader {
public:
    static constexpr std::size_t kDefaultBufferSize = 65536;

    explicit BufferedBitReader(std::istream& input,
                               std::size_t buffer_size = kDefaultBufferSize);

    BufferedBitReader(const BufferedBitReader&) = delete;
    BufferedBitReader& operator=(const BufferedBitReader&) = delete;

    [[nodiscard]] std::optional<Code> readBits(std::uint8_t bit_width) override;
    [[nodiscard]] bool hasRemainingFullBytes() override;
    [[nodiscard]] bool hasNonZeroPaddingBits() const noexcept override;

private:
    [[nodiscard]] bool readNextByte(Byte& out_byte);
    [[nodiscard]] bool refillBuffer();

    std::istream& input_;
    std::vector<Byte> byte_buffer_;
    std::size_t buffer_pos_ = 0;
    std::size_t buffer_len_ = 0;
    std::uint64_t bit_buffer_ = 0;
    std::uint8_t bit_count_ = 0;
};

}  // namespace lzw

#endif  // LZW_BIT_STREAM_HPP
