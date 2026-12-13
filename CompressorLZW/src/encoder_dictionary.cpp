#include "lzw/encoder_dictionary.hpp"

namespace lzw {

HashEncoderDictionary::HashEncoderDictionary(Code max_entries)
    : max_entries_(max_entries),
      table_(std::size_t{max_entries} * 2u),
      mask_(max_entries * 2u - 1u) {
    // A máscara só equivale a "mod m" se o tamanho da tabela for potência de 2.
    if (max_entries <= kFirstFreeCode || (max_entries & (max_entries - 1u)) != 0) {
        throw LzwError("Capacidade do dicionario de compressao invalida.");
    }
}

void HashEncoderDictionary::reset() {
    next_code_ = kFirstFreeCode;
    // Mudar de geração esvazia a tabela sem percorrê-la. Só quando o contador de 32 bits
    // dá a volta é preciso limpar as posições de fato.
    if (++generation_ == 0) {
        for (Slot& slot : table_) {
            slot.generation = 0;
        }
        generation_ = 1;
    }
}

std::size_t HashEncoderDictionary::probe(std::uint32_t key) const noexcept {
    std::size_t index = hashKey(key);
    while (table_[index].generation == generation_ && table_[index].key != key) {
        index = (index + 1u) & mask_;
    }
    return index;
}

std::optional<Code> HashEncoderDictionary::find(Code prefix, Byte suffix) const {
    const Slot& slot = table_[probe(packKey(prefix, suffix))];
    if (slot.generation != generation_) {
        return std::nullopt;
    }
    return slot.code;
}

Code HashEncoderDictionary::insert(Code prefix, Byte suffix) {
    if (isFull()) {
        throw LzwError("Tentativa de insercao em dicionario de compressao cheio.");
    }
    const std::uint32_t key = packKey(prefix, suffix);
    table_[probe(key)] = {key, next_code_, generation_};
    return next_code_++;
}

}  // namespace lzw
