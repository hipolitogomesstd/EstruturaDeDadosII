#include "lzw/lzw_encoder.hpp"

#include <cstddef>
#include <vector>

#include "lzw/file_header.hpp"

namespace lzw {

namespace {

constexpr std::size_t kIoChunkSize = 65536;

}  // namespace

LzwEncoder::LzwEncoder(CodecConfig config,
                       IEncoderDictionary& dictionary,
                       IDictionaryFullPolicy& policy,
                       ITraceObserver& observer)
    : config_(config),
      dictionary_(dictionary),
      policy_(policy),
      observer_(observer) {
    if (dictionary_.capacity() != config_.maxEntries()) {
        throw LzwError("Capacidade do dicionario divergente da configuracao do codificador.");
    }
    if (policy_.strategy() != config_.strategy) {
        throw LzwError("Politica de dicionario divergente da configuracao do codificador.");
    }
}

void LzwEncoder::compress(std::istream& input, std::ostream& output) {
    FileHeader::write(output, config_);
    BufferedBitWriter writer(output);
    compressPayload(input, writer);
}

void LzwEncoder::compressPayload(std::istream& input, IBitWriter& writer) {
    dictionary_.reset();
    std::uint8_t bit_width = config_.min_bits;
    const bool debug_enabled = observer_.isEnabled();

    observer_.onStart(OperationMode::Compress, config_);

    std::vector<Byte> read_buffer(kIoChunkSize);
    std::vector<Byte> current_bytes;

    bool has_prefix = false;
    Code prefix = 0;
    std::size_t step = 0;

    while (true) {
        input.read(reinterpret_cast<char*>(read_buffer.data()),
                   static_cast<std::streamsize>(read_buffer.size()));
        const std::streamsize bytes_read = input.gcount();
        if (bytes_read <= 0) {
            break;
        }

        for (std::streamsize i = 0; i < bytes_read; ++i) {
            const Byte next_byte = read_buffer[static_cast<std::size_t>(i)];

            if (!has_prefix) {
                prefix = next_byte;
                has_prefix = true;
                if (debug_enabled) {
                    current_bytes.assign(1, next_byte);
                }
                continue;
            }

            const auto found = dictionary_.find(prefix, next_byte);
            if (found.has_value()) {
                prefix = *found;
                if (debug_enabled) {
                    current_bytes.push_back(next_byte);
                }
                continue;
            }

            // Emit code for current longest matched prefix.
            ++step;
            const std::uint8_t emit_width = bit_width;
            const Code next_before_insert = dictionary_.nextCode();
            writer.writeBits(prefix, emit_width);

            if (!dictionary_.isFull()) {
                const Code new_code = dictionary_.insert(prefix, next_byte);

                if (debug_enabled) {
                    DictionaryInsertion insertion;
                    insertion.new_code = new_code;
                    insertion.prefix = prefix;
                    insertion.suffix = next_byte;
                    insertion.sequence = current_bytes;
                    insertion.sequence.push_back(next_byte);
                    observer_.onEncodeStep(step, emit_width, current_bytes, prefix, insertion);
                }

                // Synchronized bit-width bump: next_before_insert equals decoder's nextCode
                // immediately after processing the emitted code.
                const Code width_limit = static_cast<Code>(1u) << bit_width;
                if (next_before_insert == width_limit && bit_width < config_.max_bits) {
                    const std::uint8_t old_width = bit_width;
                    ++bit_width;
                    observer_.onBitWidthChange(old_width, bit_width);
                }
            } else {
                if (debug_enabled) {
                    observer_.onEncodeStep(step, emit_width, current_bytes, prefix, std::nullopt);
                }
                policy_.handleEncoderFull(
                    dictionary_, writer, bit_width, config_.min_bits, observer_);
            }

            prefix = next_byte;
            if (debug_enabled) {
                current_bytes.assign(1, next_byte);
            }
        }
    }

    if (input.bad()) {
        throw IoError("Erro de leitura no arquivo de entrada durante a compressao.");
    }

    if (has_prefix) {
        ++step;
        const std::uint8_t emit_width = bit_width;
        const Code next_at_emit = dictionary_.nextCode();
        writer.writeBits(prefix, emit_width);

        if (debug_enabled) {
            observer_.onEncodeStep(step, emit_width, current_bytes, prefix, std::nullopt);
        }

        // Keep bit width synchronized with decoder before emitting EOF_CODE.
        const Code width_limit = static_cast<Code>(1u) << bit_width;
        if (next_at_emit == width_limit && bit_width < config_.max_bits) {
            const std::uint8_t old_width = bit_width;
            ++bit_width;
            observer_.onBitWidthChange(old_width, bit_width);
        }
    }

    writer.writeBits(kEofCode, bit_width);
    observer_.onEof(bit_width, kEofCode);
    writer.flush();
}

}  // namespace lzw
