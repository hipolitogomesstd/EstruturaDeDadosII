#include "lzw/lzw_application.hpp"

#include <filesystem>
#include <fstream>
#include <memory>

#include "lzw/dictionary_policy.hpp"
#include "lzw/encoder_dictionary.hpp"
#include "lzw/lzw_decoder.hpp"
#include "lzw/lzw_encoder.hpp"
#include "lzw/trace_observer.hpp"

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
    if (fs::exists(output_path, ec)) {
        if (fs::is_directory(output_path, ec)) {
            throw IoError("O caminho de saida e um diretorio, nao um arquivo: " + output_path);
        }
        if (fs::equivalent(input_path, output_path, ec) && !ec) {
            throw IoError("Arquivo de entrada e saida nao podem ser o mesmo arquivo.");
        }
    }
}

}  // namespace

LzwApplication::LzwApplication(CodecConfig default_config)
    : default_config_(default_config) {}

void LzwApplication::run(const CliOptions& options, std::ostream& debug_out) const {
    validatePaths(options.input_path, options.output_path);

    std::ifstream input(options.input_path, std::ios::binary);
    if (!input.is_open()) {
        throw IoError("Nao foi possivel abrir o arquivo de entrada: " + options.input_path);
    }

    std::ofstream output(options.output_path, std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        throw IoError("Nao foi possivel criar o arquivo de saida: " + options.output_path);
    }

    std::unique_ptr<ITraceObserver> observer;
    if (options.debug) {
        observer = std::make_unique<StreamTraceObserver>(debug_out);
    } else {
        observer = std::make_unique<NullTraceObserver>();
    }

    try {
        if (options.mode == OperationMode::Compress) {
            HashEncoderDictionary dictionary(default_config_.maxEntries());
            auto policy = createDictionaryFullPolicy(default_config_.strategy);
            LzwEncoder encoder(default_config_, dictionary, *policy, *observer);
            encoder.compress(input, output);
        } else {
            LzwDecoder decoder(*observer);
            decoder.decompress(input, output);
        }
    } catch (...) {
        output.close();
        std::error_code ec;
        if (fs::is_regular_file(options.output_path, ec)) {
            fs::remove(options.output_path, ec);
        }
        throw;
    }
}

}  // namespace lzw
