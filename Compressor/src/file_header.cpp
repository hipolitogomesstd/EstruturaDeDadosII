#include "lzw/file_header.hpp"

#include <array>

namespace lzw {

void FileHeader::write(std::ostream& output, const CodecConfig& config) {
    if (config.min_bits != kMinBitWidth ||
        config.max_bits < kMinAllowedMaxBitWidth ||
        config.max_bits > kMaxAllowedMaxBitWidth) {
        throw LzwError("Configuracao de largura de bits invalida para gravacao de cabecalho.");
    }

    const std::array<Byte, kHeaderSize> header = {
        kMagic[0],
        kMagic[1],
        kMagic[2],
        kMagic[3],
        kFormatVersion,
        config.min_bits,
        config.max_bits,
        static_cast<Byte>(config.strategy),
    };

    output.write(reinterpret_cast<const char*>(header.data()),
                 static_cast<std::streamsize>(header.size()));
    if (!output) {
        throw IoError("Falha ao gravar cabecalho do arquivo comprimido.");
    }
}

CodecConfig FileHeader::read(std::istream& input) {
    std::array<Byte, kHeaderSize> header{};
    input.read(reinterpret_cast<char*>(header.data()),
               static_cast<std::streamsize>(header.size()));

    if (input.gcount() != static_cast<std::streamsize>(kHeaderSize)) {
        throw FormatError("Arquivo comprimido invalido ou truncado (cabecalho incompleto).");
    }

    for (std::size_t i = 0; i < kMagic.size(); ++i) {
        if (header[i] != kMagic[i]) {
            throw FormatError("Arquivo comprimido invalido (magic number incorreto).");
        }
    }

    if (header[4] != kFormatVersion) {
        throw FormatError("Versao de formato LZW nao suportada.");
    }

    const std::uint8_t min_bits = header[5];
    const std::uint8_t max_bits = header[6];
    const Byte strategy_raw = header[7];

    if (min_bits != kMinBitWidth ||
        max_bits < kMinAllowedMaxBitWidth ||
        max_bits > kMaxAllowedMaxBitWidth) {
        throw FormatError("Parametros de largura de bits invalidos no cabecalho.");
    }

    if (strategy_raw != static_cast<Byte>(DictionaryFullStrategy::Reset) &&
        strategy_raw != static_cast<Byte>(DictionaryFullStrategy::Freeze)) {
        throw FormatError("Estrategia de dicionario invalida no cabecalho.");
    }

    CodecConfig config;
    config.min_bits = min_bits;
    config.max_bits = max_bits;
    config.strategy = static_cast<DictionaryFullStrategy>(strategy_raw);
    return config;
}

}  // namespace lzw
