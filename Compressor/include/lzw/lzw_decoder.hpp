#ifndef LZW_DECODER_HPP
#define LZW_DECODER_HPP

#include <functional>
#include <istream>
#include <memory>
#include <ostream>

#include "lzw/bit_stream.hpp"
#include "lzw/decoder_dictionary.hpp"
#include "lzw/dictionary_policy.hpp"
#include "lzw/trace_observer.hpp"
#include "lzw/types.hpp"

namespace lzw {

/**
 * LZW decompression engine (SRP / DIP).
 * Reads format parameters from the file header and uses injected factories
 * to instantiate the decoding dictionary and full-dictionary policy.
 */
class LzwDecoder {
public:
    using DictionaryFactory = std::function<std::unique_ptr<IDecoderDictionary>(Code)>;
    using PolicyFactory =
        std::function<std::unique_ptr<IDictionaryFullPolicy>(DictionaryFullStrategy)>;

    explicit LzwDecoder(ITraceObserver& observer,
                        DictionaryFactory dictionary_factory = defaultDictionaryFactory,
                        PolicyFactory policy_factory = createDictionaryFullPolicy);

    /**
     * Reads and validates the LZW file header, then decompresses input into output.
     */
    void decompress(std::istream& input, std::ostream& output);

    /**
     * Decompresses a bitstream payload with explicit configuration and injected dependencies.
     */
    void decompressPayload(IBitReader& reader,
                           std::ostream& output,
                           const CodecConfig& config,
                           IDecoderDictionary& dictionary,
                           IDictionaryFullPolicy& policy);

private:
    static std::unique_ptr<IDecoderDictionary> defaultDictionaryFactory(Code max_entries);

    ITraceObserver& observer_;
    DictionaryFactory dictionary_factory_;
    PolicyFactory policy_factory_;
};

}  // namespace lzw

#endif  // LZW_DECODER_HPP
