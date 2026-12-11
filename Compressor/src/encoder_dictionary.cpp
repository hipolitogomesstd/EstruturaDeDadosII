#include "lzw/encoder_dictionary.hpp"

#include <limits>

namespace lzw {

namespace {

std::size_t nextPowerOfTwo(std::size_t value) {
    std::size_t power = 1;
    while (power < value) {
        power <<= 1u;
    }
    return power;
}

}  // namespace

HashEncoderDictionary::HashEncoderDictionary(Code max_entries)
    : max_entries_(max_entries) {
    if (max_entries_ <= kFirstFreeCode) {
        throw LzwError("Capacidade maxima do dicionario insuficiente.");
    }

    const std::size_t table_size =
        nextPowerOfTwo(static_cast<std::size_t>(max_entries_) * 2u);
    table_.resize(table_size);
    mask_ = static_cast<std::uint32_t>(table_size - 1u);
}

void HashEncoderDictionary::reset() {
    next_code_ = kFirstFreeCode;
    if (generation_ == std::numeric_limits<std::uint32_t>::max()) {
        for (auto& slot : table_) {
            slot.generation = 0;
        }
        generation_ = 1;
    } else {
        ++generation_;
    }
}

std::optional<Code> HashEncoderDictionary::find(Code prefix, Byte suffix) const {
    const std::uint32_t key = packKey(prefix, suffix);
    std::size_t index = hashKey(key);

    while (table_[index].generation == generation_) {
        if (table_[index].key == key) {
            return table_[index].code;
        }
        index = (index + 1u) & mask_;
    }

    return std::nullopt;
}

Code HashEncoderDictionary::insert(Code prefix, Byte suffix) {
    if (isFull()) {
        throw LzwError("Tentativa de insercao em dicionario de compressao cheio.");
    }

    const std::uint32_t key = packKey(prefix, suffix);
    std::size_t index = hashKey(key);

    while (table_[index].generation == generation_) {
        if (table_[index].key == key) {
            return table_[index].code;
        }
        index = (index + 1u) & mask_;
    }

    const Code assigned_code = next_code_++;
    table_[index].key = key;
    table_[index].code = assigned_code;
    table_[index].generation = generation_;
    return assigned_code;
}

}  // namespace lzw
