CXX      := g++
CXXFLAGS := -std=c++17 -O3 -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS  :=

TARGET   := lzw_tool
TEST_BIN := build/test_lzw

LIB_SRCS := \
	src/cli_parser.cpp \
	src/bit_stream.cpp \
	src/file_header.cpp \
	src/encoder_dictionary.cpp \
	src/decoder_dictionary.cpp \
	src/dictionary_policy.cpp \
	src/trace_observer.cpp \
	src/lzw_encoder.cpp \
	src/lzw_decoder.cpp \
	src/lzw_application.cpp

MAIN_SRC := src/main.cpp
TEST_SRC := tests/test_lzw.cpp

LIB_OBJS  := $(patsubst src/%.cpp,build/%.o,$(LIB_SRCS))
MAIN_OBJ  := build/main.o
TEST_OBJ  := build/test_lzw.o

.PHONY: all clean test casos casos-rapido integracao

all: $(TARGET)

$(TARGET): $(LIB_OBJS) $(MAIN_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

build/%.o: src/%.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TEST_OBJ): $(TEST_SRC)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TEST_BIN): $(LIB_OBJS) $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

# Gera os arquivos de teste em tests/casos/ (com e sem os arquivos de 20 MB)
casos:
	python3 tests/gerar_casos.py

casos-rapido:
	python3 tests/gerar_casos.py --rapido

# Testes de integracao: ida e volta com cmp, erros de CLI/formato e modo debug
integracao: $(TARGET)
	@test -d tests/casos || python3 tests/gerar_casos.py --rapido
	bash tests/rodar_testes.sh

clean:
	rm -rf build $(TARGET) tests/casos
