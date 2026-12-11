#include "lzw/trace_observer.hpp"

#include <iomanip>
#include <sstream>

namespace lzw {

namespace {

std::string strategyName(DictionaryFullStrategy strategy) {
    return strategy == DictionaryFullStrategy::Reset ? "RESET (CLEAR_CODE=256)" : "CONGELAMENTO";
}

}  // namespace

StreamTraceObserver::StreamTraceObserver(std::ostream& out) : out_(out) {}

void StreamTraceObserver::onStart(OperationMode mode, const CodecConfig& config) {
    out_ << "=== LZW DEBUG ("
         << (mode == OperationMode::Compress ? "COMPRESSAO" : "DESCOMPRESSAO")
         << ") | bits: " << static_cast<unsigned>(config.min_bits) << ".."
         << static_cast<unsigned>(config.max_bits)
         << " | politica: " << strategyName(config.strategy) << " ===\n";

    if (mode == OperationMode::Compress) {
        out_ << std::left
             << std::setw(8) << "passo"
             << std::setw(6) << "bits"
             << std::setw(18) << "string"
             << std::setw(8) << "emite"
             << "nova entrada\n";
    } else {
        out_ << std::left
             << std::setw(8) << "passo"
             << std::setw(6) << "bits"
             << std::setw(8) << "lido"
             << std::setw(18) << "string"
             << "nova entrada\n";
    }
}

void StreamTraceObserver::onEncodeStep(std::size_t step,
                                       std::uint8_t bit_width,
                                       const std::vector<Byte>& current_bytes,
                                       Code emitted_code,
                                       const std::optional<DictionaryInsertion>& insertion) {
    out_ << std::left
         << std::setw(8) << step
         << std::setw(6) << static_cast<unsigned>(bit_width)
         << std::setw(18) << formatSequence(current_bytes)
         << std::setw(8) << emitted_code;

    if (insertion.has_value()) {
        out_ << insertion->new_code << " = (" << insertion->prefix << ", "
             << formatByte(insertion->suffix) << ") "
             << formatSequence(insertion->sequence);
    } else {
        out_ << "-";
    }
    out_ << '\n';
}

void StreamTraceObserver::onDecodeStep(std::size_t step,
                                       std::uint8_t bit_width,
                                       Code read_code,
                                       const std::vector<Byte>& decoded_bytes,
                                       const std::optional<DictionaryInsertion>& insertion,
                                       bool is_kwkwk) {
    out_ << std::left
         << std::setw(8) << step
         << std::setw(6) << static_cast<unsigned>(bit_width)
         << std::setw(8) << read_code
         << std::setw(18) << formatSequence(decoded_bytes);

    if (insertion.has_value()) {
        out_ << insertion->new_code << " = (" << insertion->prefix << ", "
             << formatByte(insertion->suffix) << ") "
             << formatSequence(insertion->sequence);
    } else {
        out_ << "-";
    }

    if (is_kwkwk) {
        out_ << "  [KwKwK]";
    }
    out_ << '\n';
}

void StreamTraceObserver::onBitWidthChange(std::uint8_t old_width, std::uint8_t new_width) {
    out_ << "[EVENTO] Largura de bits aumentada: "
         << static_cast<unsigned>(old_width) << " -> "
         << static_cast<unsigned>(new_width) << '\n';
}

void StreamTraceObserver::onDictionaryFull(DictionaryFullStrategy strategy,
                                           Code capacity,
                                           std::uint8_t new_bit_width) {
    if (strategy == DictionaryFullStrategy::Reset) {
        out_ << "[EVENTO] Dicionario cheio (" << capacity
             << " entradas): RESET (CLEAR_CODE=" << kClearCode
             << ", largura -> " << static_cast<unsigned>(new_bit_width) << " bits)\n";
    } else {
        out_ << "[EVENTO] Dicionario cheio (" << capacity
             << " entradas): CONGELADO (mantendo entradas atuais)\n";
    }
}

void StreamTraceObserver::onEof(std::uint8_t bit_width, Code eof_code) {
    out_ << "[EOF]    codigo=" << eof_code
         << " (" << static_cast<unsigned>(bit_width) << " bits)\n";
}

std::string StreamTraceObserver::formatByte(Byte byte) {
    std::ostringstream oss;
    switch (byte) {
        case '\n':
            return "'\\n'";
        case '\r':
            return "'\\r'";
        case '\t':
            return "'\\t'";
        case '\\':
            return "'\\\\'";
        case '\'':
            return "'\\''";
        default:
            if (byte >= 0x20 && byte <= 0x7E) {
                oss << '\'' << static_cast<char>(byte) << '\'';
            } else {
                oss << "'\\x" << std::uppercase << std::hex << std::setw(2)
                    << std::setfill('0') << static_cast<unsigned>(byte) << '\'';
            }
            return oss.str();
    }
}

std::string StreamTraceObserver::formatSequence(const std::vector<Byte>& bytes) {
    constexpr std::size_t kMaxDisplayedBytes = 24;
    std::ostringstream oss;
    oss << '"';
    const std::size_t limit = std::min(bytes.size(), kMaxDisplayedBytes);
    for (std::size_t i = 0; i < limit; ++i) {
        const Byte b = bytes[i];
        switch (b) {
            case '\n':
                oss << "\\n";
                break;
            case '\r':
                oss << "\\r";
                break;
            case '\t':
                oss << "\\t";
                break;
            case '\\':
                oss << "\\\\";
                break;
            case '"':
                oss << "\\\"";
                break;
            default:
                if (b >= 0x20 && b <= 0x7E) {
                    oss << static_cast<char>(b);
                } else {
                    oss << "\\x" << std::uppercase << std::hex << std::setw(2)
                        << std::setfill('0') << static_cast<unsigned>(b) << std::dec;
                }
                break;
        }
    }
    if (bytes.size() > kMaxDisplayedBytes) {
        oss << "...(" << bytes.size() << "B)";
    }
    oss << '"';
    return oss.str();
}

}  // namespace lzw
