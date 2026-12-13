#include "lzw/lzw_decoder.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "lzw/bit_stream.hpp"
#include "lzw/decoder_dictionary.hpp"
#include "lzw/file_header.hpp"

namespace lzw {

namespace {

void writeOutput(std::ostream& output, std::vector<Byte>& buffer) {
    output.write(reinterpret_cast<const char*>(buffer.data()),
                 static_cast<std::streamsize>(buffer.size()));
    if (!output) {
        throw IoError("Falha ao escrever no arquivo de saida.");
    }
    buffer.clear();
}

}  // namespace

void decompress(std::istream& input, std::ostream& output, DebugTrace* trace) {
    const std::uint8_t max_bits = FileHeader::read(input);
    if (trace) {
        trace->onDecompressStart(max_bits);
    }

    BitReader reader(input);
    ArrayDecoderDictionary dictionary(maxEntries(max_bits));
    std::uint8_t bit_width = kMinBitWidth;

    std::vector<Byte> output_buffer;
    std::vector<Byte> word;        // palavra do código lido (x no pseudocódigo)
    std::optional<Code> previous;  // código da palavra anterior (p); vazio no início e no reset
    std::size_t step = 0;

    while (true) {
        const auto read = reader.readBits(bit_width);
        if (!read) {
            throw FormatError("Arquivo comprimido truncado (codigo EOF nao encontrado).");
        }
        const Code code = *read;

        if (code == kEofCode) {
            if (!reader.onlyPaddingLeft()) {
                throw FormatError("Arquivo comprimido malformado (dados apos o codigo EOF).");
            }
            if (trace) {
                trace->onEof(bit_width);
            }
            break;
        }

        if (code == kClearCode) {
            if (trace) {
                trace->onReset(bit_width);
            }
            dictionary.reset();
            bit_width = kMinBitWidth;
            previous.reset();
            continue;
        }

        std::optional<NewEntry> new_entry;
        bool is_kwkwk = false;

        if (previous) {
            if (dictionary.isFull()) {
                throw FormatError("Arquivo comprimido malformado (dicionario cheio sem CLEAR).");
            }
            // Caso especial KwKwK: o codificador usou a entrada que acabou de criar e que
            // aqui ainda não existe. Ela é a palavra anterior mais o primeiro byte dela mesma.
            is_kwkwk = code == dictionary.nextCode();
            const Byte suffix = dictionary.firstByte(is_kwkwk ? *previous : code);
            const Code new_code = dictionary.insert(*previous, suffix);
            new_entry = NewEntry{new_code, *previous, suffix};
        }

        dictionary.decode(code, word);  // rejeita códigos que não existem
        output_buffer.insert(output_buffer.end(), word.begin(), word.end());
        if (output_buffer.size() >= kIoBufferSize) {
            writeOutput(output, output_buffer);
        }

        if (trace) {
            std::vector<Byte> new_word;
            if (new_entry) {
                dictionary.decode(new_entry->code, new_word);
            }
            trace->onDecodeStep(++step, bit_width, code, word, new_entry, new_word, is_kwkwk);
            if (dictionary.isFull()) {
                trace->onDictionaryFull(dictionary.nextCode());
            }
        }

        if (needsWiderCode(dictionary.nextCode(), bit_width, max_bits)) {
            ++bit_width;
            if (trace) {
                trace->onWidthChange(bit_width);
            }
        }
        previous = code;
    }

    writeOutput(output, output_buffer);
}

}  // namespace lzw
