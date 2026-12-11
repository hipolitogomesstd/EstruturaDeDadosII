#include "lzw/decoder_dictionary.hpp"

namespace lzw {

ArrayDecoderDictionary::ArrayDecoderDictionary(Code max_entries)
    : max_entries_(max_entries), entries_(max_entries) {
    if (max_entries_ <= kFirstFreeCode) {
        throw LzwError("Capacidade maxima do dicionario de descompressao insuficiente.");
    }

    for (Code i = 0; i < kAlphabetSize; ++i) {
        entries_[i].prefix = kInvalidCode;
        entries_[i].suffix = static_cast<Byte>(i);
        entries_[i].first_byte = static_cast<Byte>(i);
        entries_[i].length = 1;
    }
}

void ArrayDecoderDictionary::reset() {
    next_code_ = kFirstFreeCode;
}

bool ArrayDecoderDictionary::contains(Code code) const noexcept {
    if (code < kAlphabetSize) {
        return true;
    }
    return code >= kFirstFreeCode && code < next_code_;
}

Code ArrayDecoderDictionary::insert(Code prefix, Byte suffix) {
    if (isFull()) {
        throw LzwError("Tentativa de insercao em dicionario de descompressao cheio.");
    }
    if (!contains(prefix)) {
        throw FormatError("Prefixo invalido ao inserir no dicionario de descompressao.");
    }

    const Code assigned_code = next_code_++;
    Entry& entry = entries_[assigned_code];
    entry.prefix = prefix;
    entry.suffix = suffix;
    entry.first_byte = entries_[prefix].first_byte;
    entry.length = entries_[prefix].length + 1u;
    return assigned_code;
}

Byte ArrayDecoderDictionary::firstByte(Code code) const {
    if (!contains(code)) {
        throw FormatError("Codigo fora do dicionario ao consultar primeiro byte.");
    }
    return entries_[code].first_byte;
}

void ArrayDecoderDictionary::decode(Code code, std::vector<Byte>& out_buffer) const {
    if (!contains(code)) {
        throw FormatError("Codigo invalido durante decodificacao.");
    }

    const std::uint32_t length = entries_[code].length;
    out_buffer.resize(length);

    Code current = code;
    std::uint32_t pos = length;
    while (pos > 0) {
        --pos;
        out_buffer[pos] = entries_[current].suffix;
        current = entries_[current].prefix;
    }
}

}  // namespace lzw
