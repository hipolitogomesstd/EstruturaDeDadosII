#include "lzw/lzw_encoder.hpp"

#include <cstddef>
#include <optional>
#include <vector>

#include "lzw/bit_stream.hpp"
#include "lzw/encoder_dictionary.hpp"
#include "lzw/file_header.hpp"

namespace lzw {

void compress(std::istream& input,
              std::ostream& output,
              DebugTrace* trace,
              std::uint8_t max_bits) {
    FileHeader::write(output, max_bits);
    if (trace) {
        trace->onCompressStart(max_bits);
    }

    BitWriter writer(output);
    HashEncoderDictionary dictionary(maxEntries(max_bits));
    std::uint8_t bit_width = kMinBitWidth;

    std::vector<Byte> read_buffer(kIoBufferSize);
    std::optional<Code> prefix;  // código da palavra atual (w no pseudocódigo)
    std::vector<Byte> word;      // bytes da palavra atual, mantidos só no modo debug
    std::size_t step = 0;

    const auto growWidth = [&](Code next_code) {
        if (needsWiderCode(next_code, bit_width, max_bits)) {
            ++bit_width;
            if (trace) {
                trace->onWidthChange(bit_width);
            }
        }
    };

    while (true) {
        input.read(reinterpret_cast<char*>(read_buffer.data()),
                   static_cast<std::streamsize>(read_buffer.size()));
        const auto bytes_read = static_cast<std::size_t>(input.gcount());
        if (bytes_read == 0) {
            break;
        }

        for (std::size_t i = 0; i < bytes_read; ++i) {
            const Byte symbol = read_buffer[i];

            if (!prefix) {
                prefix = symbol;
                if (trace) {
                    word.assign(1, symbol);
                }
                continue;
            }

            if (const auto found = dictionary.find(*prefix, symbol)) {
                prefix = *found;
                if (trace) {
                    word.push_back(symbol);
                }
                continue;
            }

            writer.writeBits(*prefix, bit_width);
            ++step;

            if (!dictionary.isFull()) {
                const Code new_code = dictionary.insert(*prefix, symbol);
                if (trace) {
                    trace->onEncodeStep(
                        step, bit_width, word, *prefix, NewEntry{new_code, *prefix, symbol});
                    if (dictionary.isFull()) {
                        trace->onDictionaryFull(dictionary.nextCode());
                    }
                }
                // O decodificador ainda não tem new_code: para ele, esse é o próximo livre.
                growWidth(new_code);
            } else {
                if (trace) {
                    trace->onEncodeStep(step, bit_width, word, *prefix, std::nullopt);
                    trace->onReset(bit_width);
                }
                writer.writeBits(kClearCode, bit_width);
                dictionary.reset();
                bit_width = kMinBitWidth;
            }

            prefix = symbol;
            if (trace) {
                word.assign(1, symbol);
            }
        }
    }

    if (input.bad()) {
        throw IoError("Erro de leitura no arquivo de entrada.");
    }

    if (prefix) {
        writer.writeBits(*prefix, bit_width);
        if (trace) {
            trace->onEncodeStep(step + 1, bit_width, word, *prefix, std::nullopt);
        }
        // O decodificador ainda insere uma entrada ao ler este código, então a largura
        // pode mudar também antes do EOF.
        growWidth(dictionary.nextCode());
    }

    writer.writeBits(kEofCode, bit_width);
    if (trace) {
        trace->onEof(bit_width);
    }
    writer.flush();
}

}  // namespace lzw
