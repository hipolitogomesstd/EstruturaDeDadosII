#ifndef LZW_APPLICATION_HPP
#define LZW_APPLICATION_HPP

#include <ostream>

#include "lzw/cli_parser.hpp"

namespace lzw {

/**
 * Valida os caminhos, abre os arquivos e executa a operação pedida na linha de comando.
 * Se houver erro, a saída parcial é removida. Um .lzw malformado não altera uma saída que
 * já existia.
 */
void runApplication(const CliOptions& options, std::ostream& debug_out);

}  // namespace lzw

#endif  // LZW_APPLICATION_HPP
