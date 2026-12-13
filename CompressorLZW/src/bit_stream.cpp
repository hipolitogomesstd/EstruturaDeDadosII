#include "lzw/bit_stream.hpp"

namespace lzw {

namespace {

/// Máscara com os n bits menos significativos iguais a 1 (0 <= n <= 32).
constexpr std::uint64_t lowBits(std::uint8_t n) {
    return (std::uint64_t{1} << n) - 1u;
}

void checkWidth(std::uint8_t bit_width) {
    if (bit_width == 0 || bit_width > 32) {
        throw LzwError("Largura de bits invalida.");
    }
}

}  // namespace

BitWriter::BitWriter(std::ostream& output) : output_(output), byte_buffer_(kIoBufferSize) {}

void BitWriter::writeBits(Code value, std::uint8_t bit_width) {
    checkWidth(bit_width);

    // Sobram no máximo 7 bits da chamada anterior: 7 + 32 cabem com folga em 64 bits.
    bit_buffer_ = (bit_buffer_ << bit_width) | (value & lowBits(bit_width));
    bit_count_ = static_cast<std::uint8_t>(bit_count_ + bit_width);

    while (bit_count_ >= 8) {
        bit_count_ = static_cast<std::uint8_t>(bit_count_ - 8);
        pushByte(static_cast<Byte>((bit_buffer_ >> bit_count_) & 0xFFu));
    }
    bit_buffer_ &= lowBits(bit_count_);
}

void BitWriter::flush() {
    if (bit_count_ > 0) {
        pushByte(static_cast<Byte>((bit_buffer_ << (8 - bit_count_)) & 0xFFu));
        bit_buffer_ = 0;
        bit_count_ = 0;
    }
    flushBytes();
}

void BitWriter::pushByte(Byte byte) {
    byte_buffer_[buffer_pos_++] = byte;
    if (buffer_pos_ == byte_buffer_.size()) {
        flushBytes();
    }
}

void BitWriter::flushBytes() {
    output_.write(reinterpret_cast<const char*>(byte_buffer_.data()),
                  static_cast<std::streamsize>(buffer_pos_));
    if (!output_) {
        throw IoError("Falha ao escrever no arquivo de saida.");
    }
    buffer_pos_ = 0;
}

BitReader::BitReader(std::istream& input) : input_(input), byte_buffer_(kIoBufferSize) {}

std::optional<Code> BitReader::readBits(std::uint8_t bit_width) {
    checkWidth(bit_width);

    while (bit_count_ < bit_width) {
        if (buffer_pos_ == buffer_len_ && !refillBuffer()) {
            return std::nullopt;
        }
        bit_buffer_ = (bit_buffer_ << 8) | byte_buffer_[buffer_pos_++];
        bit_count_ = static_cast<std::uint8_t>(bit_count_ + 8);
    }

    bit_count_ = static_cast<std::uint8_t>(bit_count_ - bit_width);
    const auto code = static_cast<Code>((bit_buffer_ >> bit_count_) & lowBits(bit_width));
    bit_buffer_ &= lowBits(bit_count_);
    return code;
}

bool BitReader::onlyPaddingLeft() {
    // readBits só busca um byte quando precisa dele, então sobram menos de 8 bits aqui.
    return bit_buffer_ == 0 && buffer_pos_ == buffer_len_ && !refillBuffer();
}

bool BitReader::refillBuffer() {
    input_.read(reinterpret_cast<char*>(byte_buffer_.data()),
                static_cast<std::streamsize>(byte_buffer_.size()));
    buffer_pos_ = 0;
    buffer_len_ = static_cast<std::size_t>(input_.gcount());
    return buffer_len_ > 0;
}

}  // namespace lzw
