#ifndef LZW_ENCODER_DICTIONARY_HPP
#define LZW_ENCODER_DICTIONARY_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "lzw/types.hpp"

namespace lzw {

/**
 * Dicionário do codificador: tabela hash com encadeamento implícito (endereçamento
 * aberto) e sondagem linear.
 *
 * - Chave: (código do prefixo << 8) | byte sufixo. O prefixo tem até 16 bits e o sufixo
 *   tem 8, então pares diferentes sempre geram chaves diferentes.
 * - Tamanho: 2 * max_entries posições (potência de 2), o que limita o fator de carga
 *   a 0,5 e garante que sempre exista posição vazia para encerrar a sondagem.
 * - As raízes (0..255) não ocupam posição: o código de um byte é o próprio byte.
 */
class HashEncoderDictionary {
public:
    explicit HashEncoderDictionary(Code max_entries);

    void reset();
    [[nodiscard]] std::optional<Code> find(Code prefix, Byte suffix) const;

    /// Insere um par que ainda não está na tabela e devolve o código atribuído.
    Code insert(Code prefix, Byte suffix);

    [[nodiscard]] Code nextCode() const noexcept { return next_code_; }
    [[nodiscard]] bool isFull() const noexcept { return next_code_ >= max_entries_; }

private:
    // A posição só está ocupada se generation for igual a generation_ da tabela.
    struct Slot {
        std::uint32_t key = 0;
        Code code = 0;
        std::uint32_t generation = 0;
    };

    /// Posição da chave, se ela existir, ou a primeira posição vazia da sondagem.
    [[nodiscard]] std::size_t probe(std::uint32_t key) const noexcept;

    [[nodiscard]] static std::uint32_t packKey(Code prefix, Byte suffix) noexcept {
        return (prefix << 8u) | suffix;
    }

    // Método da multiplicação com c = 2654435761 / 2^32 (aprox. 0,618). Os bits altos do
    // produto são os mais bem espalhados; o XOR os traz para a parte baixa, que é o índice.
    [[nodiscard]] std::size_t hashKey(std::uint32_t key) const noexcept {
        std::uint32_t h = key * 2654435761u;
        h ^= h >> 16u;
        return h & mask_;
    }

    Code max_entries_;
    Code next_code_ = kFirstFreeCode;
    std::vector<Slot> table_;
    std::uint32_t mask_;
    std::uint32_t generation_ = 1;
};

}  // namespace lzw

#endif  // LZW_ENCODER_DICTIONARY_HPP
