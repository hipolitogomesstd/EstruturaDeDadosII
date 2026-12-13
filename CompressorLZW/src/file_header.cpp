#include "lzw/file_header.hpp"

#include <algorithm>

namespace lzw {

namespace {

bool isValidMaxWidth(std::uint8_t max_bits) {
    return max_bits >= kMinAllowedMaxBitWidth && max_bits <= kMaxBitWidth;
}

}  // namespace

void FileHeader::write(std::ostream& output, std::uint8_t max_bits) {
    if (!isValidMaxWidth(max_bits)) {
        throw LzwError("Largura maxima invalida para gravacao de cabecalho.");
    }

    const std::array<Byte, kHeaderSize> header = {
        kMagic[0], kMagic[1], kMagic[2], kMagic[3],
        kFormatVersion, kMinBitWidth, max_bits, kResetStrategy,
    };
    output.write(reinterpret_cast<const char*>(header.data()),
                 static_cast<std::streamsize>(header.size()));
    if (!output) {
        throw IoError("Falha ao gravar cabecalho do arquivo comprimido.");
    }
}

std::uint8_t FileHeader::read(std::istream& input) {
    std::array<Byte, kHeaderSize> header{};
    input.read(reinterpret_cast<char*>(header.data()),
               static_cast<std::streamsize>(header.size()));

    if (input.gcount() != static_cast<std::streamsize>(kHeaderSize)) {
        throw FormatError("Arquivo comprimido invalido ou truncado (cabecalho incompleto).");
    }
    if (!std::equal(kMagic.begin(), kMagic.end(), header.begin())) {
        throw FormatError("Arquivo comprimido invalido (identificador incorreto).");
    }
    if (header[4] != kFormatVersion) {
        throw FormatError("Versao de formato LZW nao suportada.");
    }
    if (header[5] != kMinBitWidth || !isValidMaxWidth(header[6])) {
        throw FormatError("Parametros de largura de bits invalidos no cabecalho.");
    }
    if (header[7] != kResetStrategy) {
        throw FormatError("Estrategia de dicionario cheio nao suportada.");
    }
    return header[6];
}

}  // namespace lzw
