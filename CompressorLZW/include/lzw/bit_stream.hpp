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

inline constexpr std::size_t kIoBufferSize = 65536;

/**
 * Escreve códigos de largura variável, do bit mais significativo para o menos
 * significativo (MSB-first). flush() deve ser chamado ao final.
 */
class BitWriter {
public:
    explicit BitWriter(std::ostream& output);

    void writeBits(Code value, std::uint8_t bit_width);

    /// Completa o último byte com zeros e descarrega o buffer.
    void flush();

private:
    void pushByte(Byte byte);
    void flushBytes();

    std::ostream& output_;
    std::vector<Byte> byte_buffer_;
    std::size_t buffer_pos_ = 0;
    std::uint64_t bit_buffer_ = 0;  // bits ainda não escritos, alinhados à direita
    std::uint8_t bit_count_ = 0;    // quantidade de bits válidos em bit_buffer_
};

/**
 * Lê códigos de largura variável na mesma ordem em que BitWriter os escreve.
 */
class BitReader {
public:
    explicit BitReader(std::istream& input);

    /// Devolve std::nullopt se a entrada acabar antes de completar o código.
    [[nodiscard]] std::optional<Code> readBits(std::uint8_t bit_width);

    /// Verdadeiro se só restam os zeros de preenchimento do último byte.
    [[nodiscard]] bool onlyPaddingLeft();

private:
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
