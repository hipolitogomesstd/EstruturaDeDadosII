#ifndef LZW_DICTIONARY_POLICY_HPP
#define LZW_DICTIONARY_POLICY_HPP

#include <cstdint>
#include <memory>

#include "lzw/bit_stream.hpp"
#include "lzw/decoder_dictionary.hpp"
#include "lzw/encoder_dictionary.hpp"
#include "lzw/trace_observer.hpp"
#include "lzw/types.hpp"

namespace lzw {

/**
 * Strategy interface for dictionary-full handling (OCP / DIP).
 */
class IDictionaryFullPolicy {
public:
    virtual ~IDictionaryFullPolicy() = default;

    [[nodiscard]] virtual DictionaryFullStrategy strategy() const noexcept = 0;

    /**
     * Invoked by the encoder when the dictionary has reached capacity and a new
     * phrase would otherwise be inserted.
     *
     * Returns true if the dictionary was reset (and CLEAR_CODE emitted),
     * or false if the dictionary remains frozen.
     */
    virtual bool handleEncoderFull(IEncoderDictionary& dictionary,
                                   IBitWriter& writer,
                                   std::uint8_t& bit_width,
                                   std::uint8_t min_bits,
                                   ITraceObserver& observer) = 0;

    /**
     * Invoked by the decoder when CLEAR_CODE is encountered in the bitstream.
     */
    virtual void handleDecoderClearCode(IDecoderDictionary& dictionary,
                                        std::uint8_t& bit_width,
                                        std::uint8_t min_bits,
                                        ITraceObserver& observer) = 0;

    /**
     * Invoked by the decoder when its dictionary becomes full under a freeze policy
     * (used purely to record the debug event once).
     */
    virtual void notifyDecoderFull(const IDecoderDictionary& dictionary,
                                   std::uint8_t bit_width,
                                   ITraceObserver& observer) = 0;
};

/**
 * Reset strategy: emits CLEAR_CODE (256), resets dictionary to roots 0..255,
 * and restores bit width to min_bits.
 */
class ResetDictionaryPolicy final : public IDictionaryFullPolicy {
public:
    [[nodiscard]] DictionaryFullStrategy strategy() const noexcept override {
        return DictionaryFullStrategy::Reset;
    }

    bool handleEncoderFull(IEncoderDictionary& dictionary,
                           IBitWriter& writer,
                           std::uint8_t& bit_width,
                           std::uint8_t min_bits,
                           ITraceObserver& observer) override;

    void handleDecoderClearCode(IDecoderDictionary& dictionary,
                                std::uint8_t& bit_width,
                                std::uint8_t min_bits,
                                ITraceObserver& observer) override;

    void notifyDecoderFull(const IDecoderDictionary& dictionary,
                           std::uint8_t bit_width,
                           ITraceObserver& observer) override;
};

/**
 * Freeze strategy: stops adding new entries once capacity is reached and continues
 * encoding/decoding with existing entries.
 */
class FreezeDictionaryPolicy final : public IDictionaryFullPolicy {
public:
    [[nodiscard]] DictionaryFullStrategy strategy() const noexcept override {
        return DictionaryFullStrategy::Freeze;
    }

    bool handleEncoderFull(IEncoderDictionary& dictionary,
                           IBitWriter& writer,
                           std::uint8_t& bit_width,
                           std::uint8_t min_bits,
                           ITraceObserver& observer) override;

    void handleDecoderClearCode(IDecoderDictionary& dictionary,
                                std::uint8_t& bit_width,
                                std::uint8_t min_bits,
                                ITraceObserver& observer) override;

    void notifyDecoderFull(const IDecoderDictionary& dictionary,
                           std::uint8_t bit_width,
                           ITraceObserver& observer) override;

private:
    bool freeze_logged_encoder_ = false;
    bool freeze_logged_decoder_ = false;
};

[[nodiscard]] std::unique_ptr<IDictionaryFullPolicy> createDictionaryFullPolicy(
    DictionaryFullStrategy strategy);

}  // namespace lzw

#endif  // LZW_DICTIONARY_POLICY_HPP
