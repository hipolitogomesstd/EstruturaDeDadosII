#include "lzw/dictionary_policy.hpp"

namespace lzw {

bool ResetDictionaryPolicy::handleEncoderFull(IEncoderDictionary& dictionary,
                                              IBitWriter& writer,
                                              std::uint8_t& bit_width,
                                              std::uint8_t min_bits,
                                              ITraceObserver& observer) {
    writer.writeBits(kClearCode, bit_width);
    const Code cap = dictionary.capacity();
    dictionary.reset();
    bit_width = min_bits;
    observer.onDictionaryFull(DictionaryFullStrategy::Reset, cap, bit_width);
    return true;
}

void ResetDictionaryPolicy::handleDecoderClearCode(IDecoderDictionary& dictionary,
                                                   std::uint8_t& bit_width,
                                                   std::uint8_t min_bits,
                                                   ITraceObserver& observer) {
    const Code cap = dictionary.capacity();
    dictionary.reset();
    bit_width = min_bits;
    observer.onDictionaryFull(DictionaryFullStrategy::Reset, cap, bit_width);
}

void ResetDictionaryPolicy::notifyDecoderFull(const IDecoderDictionary&,
                                              std::uint8_t,
                                              ITraceObserver&) {
    // Under Reset policy, reset happens explicitly upon receiving CLEAR_CODE.
}

bool FreezeDictionaryPolicy::handleEncoderFull(IEncoderDictionary& dictionary,
                                               IBitWriter&,
                                               std::uint8_t& bit_width,
                                               std::uint8_t,
                                               ITraceObserver& observer) {
    if (!freeze_logged_encoder_) {
        freeze_logged_encoder_ = true;
        observer.onDictionaryFull(DictionaryFullStrategy::Freeze,
                                  dictionary.capacity(),
                                  bit_width);
    }
    return false;
}

void FreezeDictionaryPolicy::handleDecoderClearCode(IDecoderDictionary&,
                                                    std::uint8_t&,
                                                    std::uint8_t,
                                                    ITraceObserver&) {
    throw FormatError("CLEAR_CODE inesperado em arquivo configurado com politica de congelamento.");
}

void FreezeDictionaryPolicy::notifyDecoderFull(const IDecoderDictionary& dictionary,
                                               std::uint8_t bit_width,
                                               ITraceObserver& observer) {
    if (!freeze_logged_decoder_) {
        freeze_logged_decoder_ = true;
        observer.onDictionaryFull(DictionaryFullStrategy::Freeze,
                                  dictionary.capacity(),
                                  bit_width);
    }
}

std::unique_ptr<IDictionaryFullPolicy> createDictionaryFullPolicy(
    DictionaryFullStrategy strategy) {
    switch (strategy) {
        case DictionaryFullStrategy::Reset:
            return std::make_unique<ResetDictionaryPolicy>();
        case DictionaryFullStrategy::Freeze:
            return std::make_unique<FreezeDictionaryPolicy>();
    }
    throw FormatError("Estrategia de dicionario desconhecida.");
}

}  // namespace lzw
