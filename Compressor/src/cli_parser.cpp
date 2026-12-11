#include "lzw/cli_parser.hpp"

#include <sstream>
#include <string_view>

#include "lzw/types.hpp"

namespace lzw {

CliOptions CliParser::parse(int argc, const char* const argv[]) {
    const std::string program_name =
        (argc > 0 && argv[0] != nullptr) ? std::string(argv[0]) : "./lzw_tool";

    if (argc != 4 && argc != 5) {
        throw CliError("Numero invalido de argumentos.\n" + usage(program_name));
    }

    CliOptions options;
    int index = 1;

    if (argc == 5) {
        if (std::string_view(argv[index]) != "--debug") {
            throw CliError(
                "Opcao invalida '" + std::string(argv[index]) +
                "'. Quando presente, '--debug' deve preceder o modo.\n" +
                usage(program_name));
        }
        options.debug = true;
        ++index;
    }

    const std::string_view mode_arg(argv[index++]);
    if (mode_arg == "--com") {
        options.mode = OperationMode::Compress;
    } else if (mode_arg == "--desc") {
        options.mode = OperationMode::Decompress;
    } else {
        throw CliError("Modo invalido '" + std::string(mode_arg) +
                       "'. Esperado '--com' ou '--desc'.\n" + usage(program_name));
    }

    options.input_path = argv[index++];
    options.output_path = argv[index++];

    if (options.input_path.empty() || options.output_path.empty()) {
        throw CliError("Caminhos de arquivo nao podem ser vazios.\n" + usage(program_name));
    }

    return options;
}

std::string CliParser::usage(const std::string& program_name) {
    std::ostringstream oss;
    oss << "Uso: " << program_name
        << " [--debug] <--com|--desc> <arquivo_entrada> <arquivo_saida>";
    return oss.str();
}

}  // namespace lzw
