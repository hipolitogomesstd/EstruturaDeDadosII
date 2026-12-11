#ifndef LZW_CLI_PARSER_HPP
#define LZW_CLI_PARSER_HPP

#include <string>

namespace lzw {

enum class OperationMode {
    Compress,
    Decompress,
};

struct CliOptions {
    OperationMode mode = OperationMode::Compress;
    bool debug = false;
    std::string input_path;
    std::string output_path;
};

/**
 * Parses and validates CLI arguments according to the specification:
 *   ./lzw_tool [--debug] <--com|--desc> <arquivo_entrada> <arquivo_saida>
 */
class CliParser {
public:
    [[nodiscard]] static CliOptions parse(int argc, const char* const argv[]);
    [[nodiscard]] static std::string usage(const std::string& program_name);
};

}  // namespace lzw

#endif  // LZW_CLI_PARSER_HPP
