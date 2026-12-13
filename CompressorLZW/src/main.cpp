#include <exception>
#include <iostream>

#include "lzw/cli_parser.hpp"
#include "lzw/lzw_application.hpp"
#include "lzw/types.hpp"

int main(int argc, char* argv[]) {
    try {
        const lzw::CliOptions options = lzw::CliParser::parse(argc, argv);
        lzw::runApplication(options, std::cout);
        if (!std::cout.flush()) {
            throw lzw::IoError("Falha ao imprimir o rastro na saida padrao.");
        }
        return 0;
    } catch (const lzw::LzwError& ex) {
        std::cerr << "Erro: " << ex.what() << '\n';
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "Erro inesperado: " << ex.what() << '\n';
        return 2;
    }
}
