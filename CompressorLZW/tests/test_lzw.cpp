// Testes unitários dos módulos. Os valores esperados dos bits foram calculados à mão.
#include <cstdint>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "lzw/bit_stream.hpp"
#include "lzw/decoder_dictionary.hpp"
#include "lzw/encoder_dictionary.hpp"
#include "lzw/lzw_decoder.hpp"
#include "lzw/lzw_encoder.hpp"

namespace {

int total = 0;
int failures = 0;

void check(bool ok, const std::string& name) {
    ++total;
    if (!ok) {
        ++failures;
        std::cout << "FALHOU: " << name << '\n';
    }
}

template <typename Error, typename Function>
void checkThrows(Function function, const std::string& name) {
    try {
        function();
        check(false, name + " (nao lancou erro)");
    } catch (const Error&) {
        check(true, name);
    }
}

using CodeWidth = std::pair<lzw::Code, std::uint8_t>;

std::string pack(const std::vector<CodeWidth>& codes) {
    std::ostringstream out;
    lzw::BitWriter writer(out);
    for (const auto& [code, width] : codes) {
        writer.writeBits(code, width);
    }
    writer.flush();
    return out.str();
}

void testBits() {
    using namespace std::string_literals;
    check(pack({{0xABC, 12}, {0xDEF, 12}}) == "\xAB\xCD\xEF"s, "dois codigos de 12 bits = 3 bytes");
    check(pack({{257, 9}}) == "\x80\x80"s, "EOF em 9 bits + 7 zeros");
    check(pack({{511, 9}, {512, 10}}) == "\xFF\xC0\x00"s, "troca de 9 para 10 bits");
    check(pack({{65535, 16}, {256, 16}, {65, 9}}) == "\xFF\xFF\x01\x00\x20\x80"s,
          "16 bits, CLEAR e volta para 9 bits");
    check(pack({{0xFFFFFFFF, 9}}) == "\xFF\x80"s, "bits acima da largura sao descartados");
    check(pack({}).empty(), "nenhum bit escrito");

    // Mistura de larguras, passando pela fronteira do buffer de 64 KiB.
    std::mt19937 rng(7);
    std::vector<CodeWidth> codes;
    for (int i = 0; i < 100000; ++i) {
        const auto width = static_cast<std::uint8_t>(9 + rng() % 8);
        codes.emplace_back(rng() & ((1u << width) - 1u), width);
    }
    std::istringstream in(pack(codes));
    lzw::BitReader reader(in);
    bool same = true;
    for (const auto& [code, width] : codes) {
        same = same && reader.readBits(width) == code;
    }
    check(same && reader.onlyPaddingLeft(), "leitura devolve os codigos escritos");
    check(!reader.readBits(9), "leitura alem do fim");
}

void testEncoderDictionary() {
    lzw::HashEncoderDictionary dictionary(1u << 16);
    std::mt19937 rng(11);
    for (int round = 0; round < 3; ++round) {
        // std::map serve de oráculo; com a tabela cheia há muitas colisões de endereço.
        std::map<std::pair<lzw::Code, int>, lzw::Code> expected;
        while (!dictionary.isFull()) {
            const lzw::Code prefix = rng() % 65536;
            const auto suffix = static_cast<lzw::Byte>(rng());
            if (expected.count({prefix, suffix}) == 0) {
                expected[{prefix, suffix}] = dictionary.insert(prefix, suffix);
            }
        }
        check(expected.size() == 65536 - 258, "capacidade da tabela");
        bool same = true;
        for (const auto& [key, code] : expected) {
            same = same && dictionary.find(key.first, static_cast<lzw::Byte>(key.second)) == code;
        }
        for (int i = 0; i < 100000; ++i) {
            const lzw::Code prefix = rng() % 65536;
            const auto suffix = static_cast<lzw::Byte>(rng());
            same = same && dictionary.find(prefix, suffix).has_value() ==
                               (expected.count({prefix, suffix}) == 1);
        }
        check(same, "busca igual ao oraculo");
        checkThrows<lzw::LzwError>([&] { dictionary.insert(1, 1); }, "insercao com tabela cheia");
        dictionary.reset();
        const auto first = expected.begin()->first;
        check(!dictionary.find(first.first, static_cast<lzw::Byte>(first.second)) &&
                  dictionary.nextCode() == lzw::kFirstFreeCode,
              "reset esvazia a tabela");
    }
}

void testDecoderDictionary() {
    lzw::ArrayDecoderDictionary dictionary(4096);
    std::vector<lzw::Byte> word;
    check(dictionary.insert('A', 'B') == 258 && dictionary.insert(258, 'C') == 259, "insercao");
    dictionary.decode(259, word);
    check(std::string(word.begin(), word.end()) == "ABC", "reconstrucao pelos prefixos");
    check(dictionary.firstByte(259) == 'A', "primeiro byte");
    check(!dictionary.contains(256) && !dictionary.contains(257) && !dictionary.contains(260),
          "codigos reservados e futuros nao existem");
    dictionary.reset();
    check(!dictionary.contains(258) && dictionary.contains(255), "reset mantem so as raizes");
    checkThrows<lzw::FormatError>([&] { dictionary.decode(258, word); }, "codigo inexistente");
}

/// Ida e volta com qualquer largura máxima; a linha de comando sempre usa 16.
void testMaxWidths() {
    std::mt19937 rng(13);
    std::string data;
    for (int i = 0; i < 300000; ++i) {
        data += static_cast<char>(rng() % (i < 150000 ? 256 : 4));
    }
    for (std::uint8_t max_bits = 12; max_bits <= 16; ++max_bits) {
        std::istringstream original(data);
        std::stringstream compressed;
        std::ostringstream restored;
        lzw::compress(original, compressed, nullptr, max_bits);
        lzw::decompress(compressed, restored);
        check(restored.str() == data, "ida e volta com largura maxima " + std::to_string(max_bits));
    }
}

}  // namespace

int main() {
    testBits();
    testEncoderDictionary();
    testDecoderDictionary();
    testMaxWidths();
    std::cout << total << " verificacoes, " << failures << " falhas\n";
    return failures == 0 ? 0 : 1;
}
