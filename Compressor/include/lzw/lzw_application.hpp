#ifndef LZW_APPLICATION_HPP
#define LZW_APPLICATION_HPP

#include <ostream>

#include "lzw/cli_parser.hpp"
#include "lzw/types.hpp"

namespace lzw {

/**
 * Application facade / composition root that wires concrete implementations
 * to the encoder/decoder engines and manages file I/O streams.
 */
class LzwApplication {
public:
    explicit LzwApplication(CodecConfig default_config = CodecConfig{});

    void run(const CliOptions& options, std::ostream& debug_out) const;

private:
    CodecConfig default_config_;
};

}  // namespace lzw

#endif  // LZW_APPLICATION_HPP
