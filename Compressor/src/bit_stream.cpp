#include "lzw/bit_stream.hpp"

#include <algorithm>

namespace lzw {

BufferedBitWriter::BufferedBitWriter(std::ostream& output, std::size_t buffer_size)
    : output_(output), byte_buffer_(std::max<std::size_t>(buffer_size, 1)) {}

BufferedBitWriter::~BufferedBitWriter() {
    if (!flushed_) {
        try {
            flush();
        } catch (...) {
            // Avoid throwing from destructor during stack unwinding.
        }
    }
}

void BufferedBitWriter::writeBits(Code value, std::uint8_t bit_width) {
    if (bit_width == 0 || bit_width > 32) {
        throw LzwError("Largura de bits invalida na escrita.");
    }

    flushed_ = false;
    const std::uint64_t mask = (std::uint64_t{1} << bit_width) - 1u;
    bit_buffer_ = (bit_buffer_ << bit_width) | (static_cast<std::uint64_t>(value) & mask);
    bit_count_ = static_cast<std::uint8_t>(bit_count_ + bit_width);

    while (bit_count_ >= 8) {
        bit_count_ = static_cast<std::uint8_t>(bit_count_ - 8);
        const auto byte = static_cast<Byte>((bit_buffer_ >> bit_count_) & 0xFFu);
        pushByte(byte);
    }

    if (bit_count_ == 0) {
        bit_buffer_ = 0;
    } else {
        bit_buffer_ &= (std::uint64_t{1} << bit_count_) - 1u;
    }
}

void BufferedBitWriter::flush() {
    if (flushed_) {
        return;
    }

    if (bit_count_ > 0) {
        const auto padded_byte =
            static_cast<Byte>((bit_buffer_ << (8 - bit_count_)) & 0xFFu);
        pushByte(padded_byte);
        bit_buffer_ = 0;
        bit_count_ = 0;
    }

    flushBytes();
    output_.flush();
    if (!output_) {
        throw IoError("Falha ao gravar dados no arquivo de saida.");
    }
    flushed_ = true;
}

void BufferedBitWriter::pushByte(Byte byte) {
    byte_buffer_[buffer_pos_++] = byte;
    if (buffer_pos_ == byte_buffer_.size()) {
        flushBytes();
    }
}

void BufferedBitWriter::flushBytes() {
    if (buffer_pos_ == 0) {
        return;
    }
    output_.write(reinterpret_cast<const char*>(byte_buffer_.data()),
                  static_cast<std::streamsize>(buffer_pos_));
    if (!output_) {
        throw IoError("Falha ao escrever no arquivo de saida.");
    }
    buffer_pos_ = 0;
}

BufferedBitReader::BufferedBitReader(std::istream& input, std::size_t buffer_size)
    : input_(input), byte_buffer_(std::max<std::size_t>(buffer_size, 1)) {}

std::optional<Code> BufferedBitReader::readBits(std::uint8_t bit_width) {
    if (bit_width == 0 || bit_width > 32) {
        throw LzwError("Largura de bits invalida na leitura.");
    }

    while (bit_count_ < bit_width) {
        Byte next_byte = 0;
        if (!readNextByte(next_byte)) {
            return std::nullopt;
        }
        bit_buffer_ = (bit_buffer_ << 8) | static_cast<std::uint64_t>(next_byte);
        bit_count_ = static_cast<std::uint8_t>(bit_count_ + 8);
    }

    bit_count_ = static_cast<std::uint8_t>(bit_count_ - bit_width);
    const std::uint64_t mask = (std::uint64_t{1} << bit_width) - 1u;
    const auto code = static_cast<Code>((bit_buffer_ >> bit_count_) & mask);

    if (bit_count_ == 0) {
        bit_buffer_ = 0;
    } else {
        bit_buffer_ &= (std::uint64_t{1} << bit_count_) - 1u;
    }

    return code;
}

bool BufferedBitReader::hasRemainingFullBytes() {
    if (buffer_pos_ < buffer_len_) {
        return true;
    }
    return refillBuffer();
}

bool BufferedBitReader::hasNonZeroPaddingBits() const noexcept {
    if (bit_count_ == 0) {
        return false;
    }
    const std::uint64_t mask = (std::uint64_t{1} << bit_count_) - 1u;
    return (bit_buffer_ & mask) != 0;
}

bool BufferedBitReader::readNextByte(Byte& out_byte) {
    if (buffer_pos_ >= buffer_len_) {
        if (!refillBuffer()) {
            return false;
        }
    }
    out_byte = byte_buffer_[buffer_pos_++];
    return true;
}

bool BufferedBitReader::refillBuffer() {
    input_.read(reinterpret_cast<char*>(byte_buffer_.data()),
                static_cast<std::streamsize>(byte_buffer_.size()));
    const std::streamsize bytes_read = input_.gcount();
    if (bytes_read <= 0) {
        buffer_pos_ = 0;
        buffer_len_ = 0;
        return false;
    }
    buffer_pos_ = 0;
    buffer_len_ = static_cast<std::size_t>(bytes_read);
    return true;
}

}  // namespace lzw
