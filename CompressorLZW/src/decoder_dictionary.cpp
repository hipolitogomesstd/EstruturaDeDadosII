#include "lzw/decoder_dictionary.hpp"

#include <cstddef>

namespace lzw {

ArrayDecoderDictionary::ArrayDecoderDictionary(Code max_entries)
    : max_entries_(max_entries), entries_(max_entries) {
    if (max_entries_ <= kFirstFreeCode) {
        throw LzwError("Capacidade do dicionario de descompressao invalida.");
    }
    for (Code i = 0; i < kAlphabetSize; ++i) {
        const auto byte = static_cast<Byte>(i);
        entries_[i] = {0, byte, byte, 1};
    }
}

bool ArrayDecoderDictionary::contains(Code code) const noexcept {
    return code < kAlphabetSize || (code >= kFirstFreeCode && code < next_code_);
}

void ArrayDecoderDictionary::requireCode(Code code) const {
    if (!contains(code)) {
        throw FormatError("Arquivo comprimido malformado (codigo inexistente no dicionario).");
    }
}

Code ArrayDecoderDictionary::insert(Code prefix, Byte suffix) {
    if (isFull()) {
        throw LzwError("Tentativa de insercao em dicionario de descompressao cheio.");
    }
    requireCode(prefix);
    entries_[next_code_] = {
        prefix, suffix, entries_[prefix].first_byte, entries_[prefix].length + 1u};
    return next_code_++;
}

Byte ArrayDecoderDictionary::firstByte(Code code) const {
    requireCode(code);
    return entries_[code].first_byte;
}

void ArrayDecoderDictionary::decode(Code code, std::vector<Byte>& word) const {
    requireCode(code);

    // Seguir os prefixos dá a palavra de trás para frente; como o tamanho é conhecido,
    // cada byte já vai para a posição final, sem recursão nem inversão.
    word.resize(entries_[code].length);
    for (std::size_t pos = word.size(); pos > 0; --pos) {
        word[pos - 1] = entries_[code].suffix;
        code = entries_[code].prefix;
    }
}

}  // namespace lzw
