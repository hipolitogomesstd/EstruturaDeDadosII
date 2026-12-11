#ifndef LZW_ENCODER_HPP
#define LZW_ENCODER_HPP

#include <istream>
#include <ostream>

#include "lzw/bit_stream.hpp"
#include "lzw/dictionary_policy.hpp"
#include "lzw/encoder_dictionary.hpp"
#include "lzw/trace_observer.hpp"
#include "lzw/types.hpp"

namespace lzw {

/**
 * LZW compression engine (SRP / DIP).
 * Depends only on abstractions for dictionary, full-dictionary policy,
 * bit-level output, and trace observation.
 */
class LzwEncoder {
public:
    LzwEncoder(CodecConfig config,
               IEncoderDictionary& dictionary,
               IDictionaryFullPolicy& policy,
               ITraceObserver& observer);

    /**
     * Writes the LZW file header and compresses the entire input stream into output.
     */
    void compress(std::istream& input, std::ostream& output);

    /**
     * Compresses raw bytes from input into an injected IBitWriter (without writing header).
     */
    void compressPayload(std::istream& input, IBitWriter& writer);

private:
    CodecConfig config_;
    IEncoderDictionary& dictionary_;
    IDictionaryFullPolicy& policy_;
    ITraceObserver& observer_;
};

}  // namespace lzw

#endif  // LZW_ENCODER_HPP
