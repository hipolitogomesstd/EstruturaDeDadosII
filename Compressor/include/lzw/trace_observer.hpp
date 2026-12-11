#ifndef LZW_TRACE_OBSERVER_HPP
#define LZW_TRACE_OBSERVER_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

#include "lzw/cli_parser.hpp"
#include "lzw/types.hpp"

namespace lzw {

struct DictionaryInsertion {
    Code new_code = 0;
    Code prefix = 0;
    Byte suffix = 0;
    std::vector<Byte> sequence;
};

/**
 * Observer abstraction for --debug step-by-step tracing (SRP / OCP / Null-Object).
 */
class ITraceObserver {
public:
    virtual ~ITraceObserver() = default;

    [[nodiscard]] virtual bool isEnabled() const noexcept = 0;

    virtual void onStart(OperationMode mode, const CodecConfig& config) = 0;

    virtual void onEncodeStep(std::size_t step,
                              std::uint8_t bit_width,
                              const std::vector<Byte>& current_bytes,
                              Code emitted_code,
                              const std::optional<DictionaryInsertion>& insertion) = 0;

    virtual void onDecodeStep(std::size_t step,
                              std::uint8_t bit_width,
                              Code read_code,
                              const std::vector<Byte>& decoded_bytes,
                              const std::optional<DictionaryInsertion>& insertion,
                              bool is_kwkwk) = 0;

    virtual void onBitWidthChange(std::uint8_t old_width, std::uint8_t new_width) = 0;

    virtual void onDictionaryFull(DictionaryFullStrategy strategy,
                                  Code capacity,
                                  std::uint8_t new_bit_width) = 0;

    virtual void onEof(std::uint8_t bit_width, Code eof_code) = 0;
};

/**
 * Zero-overhead no-op observer used when --debug is not active.
 */
class NullTraceObserver final : public ITraceObserver {
public:
    [[nodiscard]] bool isEnabled() const noexcept override { return false; }

    void onStart(OperationMode, const CodecConfig&) override {}
    void onEncodeStep(std::size_t,
                      std::uint8_t,
                      const std::vector<Byte>&,
                      Code,
                      const std::optional<DictionaryInsertion>&) override {}
    void onDecodeStep(std::size_t,
                      std::uint8_t,
                      Code,
                      const std::vector<Byte>&,
                      const std::optional<DictionaryInsertion>&,
                      bool) override {}
    void onBitWidthChange(std::uint8_t, std::uint8_t) override {}
    void onDictionaryFull(DictionaryFullStrategy, Code, std::uint8_t) override {}
    void onEof(std::uint8_t, Code) override {}
};

/**
 * Human-readable formatted trace observer writing to a given std::ostream (e.g. stdout).
 */
class StreamTraceObserver final : public ITraceObserver {
public:
    explicit StreamTraceObserver(std::ostream& out);

    [[nodiscard]] bool isEnabled() const noexcept override { return true; }

    void onStart(OperationMode mode, const CodecConfig& config) override;

    void onEncodeStep(std::size_t step,
                      std::uint8_t bit_width,
                      const std::vector<Byte>& current_bytes,
                      Code emitted_code,
                      const std::optional<DictionaryInsertion>& insertion) override;

    void onDecodeStep(std::size_t step,
                      std::uint8_t bit_width,
                      Code read_code,
                      const std::vector<Byte>& decoded_bytes,
                      const std::optional<DictionaryInsertion>& insertion,
                      bool is_kwkwk) override;

    void onBitWidthChange(std::uint8_t old_width, std::uint8_t new_width) override;

    void onDictionaryFull(DictionaryFullStrategy strategy,
                          Code capacity,
                          std::uint8_t new_bit_width) override;

    void onEof(std::uint8_t bit_width, Code eof_code) override;

    [[nodiscard]] static std::string formatByte(Byte byte);
    [[nodiscard]] static std::string formatSequence(const std::vector<Byte>& bytes);

private:
    std::ostream& out_;
};

}  // namespace lzw

#endif  // LZW_TRACE_OBSERVER_HPP
