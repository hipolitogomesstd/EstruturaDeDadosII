#include "lzw/lzw_decoder.hpp"

#include <cstddef>
#include <utility>
#include <vector>

#include "lzw/file_header.hpp"

namespace lzw {

namespace {

constexpr std::size_t kOutBufferThreshold = 65536;

void flushOutputBuffer(std::ostream& output, std::vector<Byte>& buffer) {
    if (buffer.empty()) {
        return;
    }
    output.write(reinterpret_cast<const char*>(buffer.data()),
                 static_cast<std::streamsize>(buffer.size()));
    if (!output) {
        throw IoError("Falha ao escrever dados descomprimidos no arquivo de saida.");
    }
    buffer.clear();
}

}  // namespace

LzwDecoder::LzwDecoder(ITraceObserver& observer,
                       DictionaryFactory dictionary_factory,
                       PolicyFactory policy_factory)
    : observer_(observer),
      dictionary_factory_(std::move(dictionary_factory)),
      policy_factory_(std::move(policy_factory)) {}

std::unique_ptr<IDecoderDictionary> LzwDecoder::defaultDictionaryFactory(Code max_entries) {
    return std::make_unique<ArrayDecoderDictionary>(max_entries);
}

void LzwDecoder::decompress(std::istream& input, std::ostream& output) {
    const CodecConfig config = FileHeader::read(input);
    auto dictionary = dictionary_factory_(config.maxEntries());
    auto policy = policy_factory_(config.strategy);

    BufferedBitReader reader(input);
    decompressPayload(reader, output, config, *dictionary, *policy);
}

void LzwDecoder::decompressPayload(IBitReader& reader,
                                   std::ostream& output,
                                   const CodecConfig& config,
                                   IDecoderDictionary& dictionary,
                                   IDictionaryFullPolicy& policy) {
    dictionary.reset();
    std::uint8_t bit_width = config.min_bits;
    const bool debug_enabled = observer_.isEnabled();

    observer_.onStart(OperationMode::Decompress, config);

    std::vector<Byte> output_buffer;
    output_buffer.reserve(kOutBufferThreshold * 2);

    std::vector<Byte> decoded_bytes;
    std::vector<Byte> debug_inserted_bytes;

    bool has_prev = false;
    Code prev_code = 0;
    std::size_t step = 0;

    while (true) {
        const std::uint8_t read_width = bit_width;
        const auto maybe_code = reader.readBits(read_width);
        if (!maybe_code.has_value()) {
            throw FormatError("Arquivo comprimido truncado (EOF esperado nao encontrado).");
        }

        const Code code = *maybe_code;

        if (code == kEofCode) {
            observer_.onEof(read_width, code);
            if (reader.hasNonZeroPaddingBits() || reader.hasRemainingFullBytes()) {
                throw FormatError(
                    "Arquivo comprimido mal-formado (dados excedentes apos o codigo EOF).");
            }
            break;
        }

        if (code == kClearCode) {
            policy.handleDecoderClearCode(dictionary, bit_width, config.min_bits, observer_);
            has_prev = false;
            continue;
        }

        ++step;

        if (!has_prev) {
            if (!dictionary.contains(code)) {
                throw FormatError("Codigo inicial invalido no fluxo comprimido.");
            }

            dictionary.decode(code, decoded_bytes);
            output_buffer.insert(output_buffer.end(), decoded_bytes.begin(), decoded_bytes.end());
            if (output_buffer.size() >= kOutBufferThreshold) {
                flushOutputBuffer(output, output_buffer);
            }

            if (debug_enabled) {
                observer_.onDecodeStep(
                    step, read_width, code, decoded_bytes, std::nullopt, false);
            }

            prev_code = code;
            has_prev = true;
            continue;
        }

        bool is_kwkwk = false;
        std::optional<DictionaryInsertion> insertion;

        if (dictionary.contains(code)) {
            dictionary.decode(code, decoded_bytes);
            const Byte first = dictionary.firstByte(code);

            if (!dictionary.isFull()) {
                const Code new_code = dictionary.insert(prev_code, first);
                if (debug_enabled) {
                    dictionary.decode(new_code, debug_inserted_bytes);
                    insertion = DictionaryInsertion{
                        new_code, prev_code, first, debug_inserted_bytes};
                }
                if (dictionary.isFull()) {
                    policy.notifyDecoderFull(dictionary, bit_width, observer_);
                }
            } else {
                policy.notifyDecoderFull(dictionary, bit_width, observer_);
            }
        } else if (code == dictionary.nextCode() && !dictionary.isFull()) {
            // Special KwKwK case: entry is created using prev_code + firstByte(prev_code).
            is_kwkwk = true;
            const Byte first = dictionary.firstByte(prev_code);
            const Code new_code = dictionary.insert(prev_code, first);
            dictionary.decode(new_code, decoded_bytes);

            if (debug_enabled) {
                insertion = DictionaryInsertion{new_code, prev_code, first, decoded_bytes};
            }
            if (dictionary.isFull()) {
                policy.notifyDecoderFull(dictionary, bit_width, observer_);
            }
        } else {
            throw FormatError("Codigo LZW fora de faixa ou fluxo comprimido corrompido.");
        }

        output_buffer.insert(output_buffer.end(), decoded_bytes.begin(), decoded_bytes.end());
        if (output_buffer.size() >= kOutBufferThreshold) {
            flushOutputBuffer(output, output_buffer);
        }

        if (debug_enabled) {
            observer_.onDecodeStep(
                step, read_width, code, decoded_bytes, insertion, is_kwkwk);
        }

        const Code width_limit = static_cast<Code>(1u) << bit_width;
        if (dictionary.nextCode() == width_limit && bit_width < config.max_bits) {
            const std::uint8_t old_width = bit_width;
            ++bit_width;
            observer_.onBitWidthChange(old_width, bit_width);
        }

        prev_code = code;
    }

    flushOutputBuffer(output, output_buffer);
    output.flush();
    if (!output) {
        throw IoError("Falha ao finalizar escrita no arquivo de saida.");
    }
}

}  // namespace lzw
