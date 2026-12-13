#include "lzw/cli_parser.hpp"

#include <string_view>

#include "lzw/types.hpp"

namespace lzw {

CliOptions CliParser::parse(int argc, const char* const argv[]) {
    const std::string program_name =
        (argc > 0 && argv[0] != nullptr) ? std::string(argv[0]) : "./lzw_tool";

    CliOptions options;
    int index = 1;
    if (argc > 1 && std::string_view(argv[1]) == "--debug") {
        options.debug = true;
        ++index;
    }

    if (argc - index != 3) {
        throw CliError("Numero invalido de argumentos.\n" + usage(program_name));
    }

    const std::string_view mode_arg(argv[index]);
    if (mode_arg == "--com") {
        options.mode = OperationMode::Compress;
    } else if (mode_arg == "--desc") {
        options.mode = OperationMode::Decompress;
    } else {
        throw CliError("Modo invalido '" + std::string(mode_arg) +
                       "'. Esperado '--com' ou '--desc'.\n" + usage(program_name));
    }

    options.input_path = argv[index + 1];
    options.output_path = argv[index + 2];

    if (options.input_path.empty() || options.output_path.empty()) {
        throw CliError("Caminhos de arquivo nao podem ser vazios.\n" + usage(program_name));
    }

    return options;
}

std::string CliParser::usage(const std::string& program_name) {
    return "Uso: " + program_name +
           " [--debug] <--com|--desc> <arquivo_entrada> <arquivo_saida>";
}

}  // namespace lzw
