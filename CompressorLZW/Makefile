CXX      := g++
CXXFLAGS := -std=c++17 -O3 -Wall -Wextra -Wpedantic -Iinclude

TARGET   := lzw_tool
TEST_BIN := build/test_lzw

LIB_OBJS := $(patsubst src/%.cpp,build/%.o,$(filter-out src/main.cpp,$(wildcard src/*.cpp)))
MAIN_OBJ := build/main.o
TEST_OBJ := build/test_lzw.o

.PHONY: all test integracao integracao-grandes clean

all: $(TARGET)

$(TARGET): $(LIB_OBJS) $(MAIN_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

# -MMD gera as dependências dos cabeçalhos (.d), para recompilar quando um .hpp mudar
build/%.o: src/%.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

build/%.o: tests/%.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

$(TEST_BIN): $(LIB_OBJS) $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

# Testes unitários dos módulos (só g++)
test: $(TEST_BIN)
	./$(TEST_BIN)

# Testes do executável: formato, ida e volta, erros e debug (exige python3)
integracao: $(TARGET)
	python3 tests/test_integracao.py

# Os mesmos testes mais os arquivos de 20 MiB
integracao-grandes: $(TARGET)
	python3 tests/test_integracao.py --grandes

clean:
	rm -rf build $(TARGET)

-include $(wildcard build/*.d)
