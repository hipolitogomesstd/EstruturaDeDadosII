#include "lzw/debug_trace.hpp"

#include <iomanip>
#include <string>

namespace lzw {

namespace {

/// Byte legível: caractere ASCII imprimível, escape conhecido ou \xHH.
std::string escapeByte(Byte byte, char quote) {
    static const char* const kHex = "0123456789ABCDEF";
    switch (byte) {
        case '\n': return "\\n";
        case '\r': return "\\r";
        case '\t': return "\\t";
        case '\\': return "\\\\";
        default: break;
    }
    if (byte == static_cast<Byte>(quote)) {
        return std::string("\\") + quote;
    }
    if (byte >= 0x20 && byte <= 0x7E) {
        return std::string(1, static_cast<char>(byte));
    }
    return std::string("\\x") + kHex[byte >> 4] + kHex[byte & 0x0F];
}

std::string formatWord(const std::vector<Byte>& word) {
    std::string text = "\"";
    for (const Byte byte : word) {
        text += escapeByte(byte, '"');
    }
    return text + '"';
}

}  // namespace

void DebugTrace::onCompressStart(std::uint8_t max_bits) {
    out_ << "=== LZW DEBUG (COMPRESSAO) | bits: " << unsigned{kMinBitWidth} << ".."
         << unsigned{max_bits} << " | dicionario cheio: RESET ===\n"
         << std::left << std::setw(8) << "passo" << std::setw(6) << "bits" << std::setw(19)
         << "string" << std::setw(8) << "emite" << "nova entrada\n";
}

void DebugTrace::onDecompressStart(std::uint8_t max_bits) {
    out_ << "=== LZW DEBUG (DESCOMPRESSAO) | bits: " << unsigned{kMinBitWidth} << ".."
         << unsigned{max_bits} << " | dicionario cheio: RESET ===\n"
         << std::left << std::setw(8) << "passo" << std::setw(6) << "bits" << std::setw(8)
         << "lido" << std::setw(19) << "string" << "nova entrada\n";
}

void DebugTrace::onEncodeStep(std::size_t step,
                              std::uint8_t bit_width,
                              const std::vector<Byte>& word,
                              Code emitted_code,
                              const std::optional<NewEntry>& new_entry) {
    std::vector<Byte> new_word = word;
    if (new_entry) {
        new_word.push_back(new_entry->suffix);
    }
    out_ << std::left << std::setw(8) << step << std::setw(6) << unsigned{bit_width}
         << std::setw(18) << formatWord(word) << ' ' << std::setw(8) << emitted_code;
    printNewEntry(new_entry, new_word);
    out_ << '\n';
}

void DebugTrace::onDecodeStep(std::size_t step,
                              std::uint8_t bit_width,
                              Code read_code,
                              const std::vector<Byte>& word,
                              const std::optional<NewEntry>& new_entry,
                              const std::vector<Byte>& new_word,
                              bool is_kwkwk) {
    out_ << std::left << std::setw(8) << step << std::setw(6) << unsigned{bit_width}
         << std::setw(8) << read_code << std::setw(18) << formatWord(word) << ' ';
    printNewEntry(new_entry, new_word);
    out_ << (is_kwkwk ? "  [KwKwK]\n" : "\n");
}

void DebugTrace::printNewEntry(const std::optional<NewEntry>& new_entry,
                               const std::vector<Byte>& word) {
    if (!new_entry) {
        out_ << '-';
        return;
    }
    out_ << new_entry->code << " = (" << new_entry->prefix << ", '"
         << escapeByte(new_entry->suffix, '\'') << "') " << formatWord(word);
}

void DebugTrace::onWidthChange(std::uint8_t new_width) {
    out_ << "[EVENTO] Largura dos codigos: " << new_width - 1 << " -> " << unsigned{new_width}
         << " bits\n";
}

void DebugTrace::onDictionaryFull(Code entries) {
    out_ << "[EVENTO] Dicionario cheio (" << entries << " codigos)\n";
}

void DebugTrace::onReset(std::uint8_t clear_width) {
    out_ << "[EVENTO] RESET do dicionario: CLEAR_CODE=" << kClearCode << " em "
         << unsigned{clear_width} << " bits, largura volta para " << unsigned{kMinBitWidth}
         << " bits\n";
}

void DebugTrace::onEof(std::uint8_t bit_width) {
    out_ << "[EOF]    codigo=" << kEofCode << " (" << unsigned{bit_width} << " bits)\n";
}

}  // namespace lzw
