#include "lzw/lzw_application.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "lzw/debug_trace.hpp"
#include "lzw/lzw_decoder.hpp"
#include "lzw/lzw_encoder.hpp"
#include "lzw/types.hpp"

namespace lzw {

namespace {

namespace fs = std::filesystem;

void validatePaths(const std::string& input_path, const std::string& output_path) {
    std::error_code ec;
    if (!fs::exists(input_path, ec)) {
        throw IoError("Arquivo de entrada nao encontrado: " + input_path);
    }
    if (fs::is_directory(input_path, ec)) {
        throw IoError("O caminho de entrada e um diretorio, nao um arquivo: " + input_path);
    }
    if (fs::is_directory(output_path, ec)) {
        throw IoError("O caminho de saida e um diretorio, nao um arquivo: " + output_path);
    }
    if (fs::exists(output_path, ec) && fs::equivalent(input_path, output_path, ec)) {
        throw IoError("Arquivo de entrada e saida nao podem ser o mesmo arquivo.");
    }
}

}  // namespace

void runApplication(const CliOptions& options, std::ostream& debug_out) {
    validatePaths(options.input_path, options.output_path);

    std::ifstream input(options.input_path, std::ios::binary);
    if (!input) {
        throw IoError("Nao foi possivel abrir o arquivo de entrada: " + options.input_path);
    }

    // Abrir a saída apaga o conteúdo dela. Se já existe um arquivo ali, o .lzw é conferido
    // por inteiro antes, para que uma entrada malformada não destrua o arquivo anterior.
    std::error_code ec;
    if (options.mode == OperationMode::Decompress && fs::is_regular_file(options.output_path, ec) &&
        fs::is_regular_file(options.input_path, ec)) {
        std::ofstream discard("/dev/null", std::ios::binary);
        decompress(input, discard);
        input.clear();
        input.seekg(0);
    }

    std::ofstream output(options.output_path, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw IoError("Nao foi possivel criar o arquivo de saida: " + options.output_path);
    }

    try {
        DebugTrace trace(debug_out);
        DebugTrace* const trace_or_null = options.debug ? &trace : nullptr;
        if (options.mode == OperationMode::Compress) {
            compress(input, output, trace_or_null);
        } else {
            decompress(input, output, trace_or_null);
        }
        output.close();
        if (!output) {
            throw IoError("Falha ao finalizar a escrita no arquivo de saida.");
        }
    } catch (...) {
        // Remove a saída parcial, mas não um dispositivo como /dev/null. O caminho canônico
        // faz com que, em um link simbólico, saia o arquivo apontado e não o link.
        output.close();
        if (fs::is_regular_file(options.output_path, ec)) {
            fs::remove(fs::canonical(options.output_path, ec), ec);
        }
        throw;
    }
}

}  // namespace lzw
