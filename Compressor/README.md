# Compressor LZW (`lzw_tool`)

Trabalho prático da disciplina **MATA54 – Algoritmos e Estruturas de Dados II** (UFBA / IC / DCC – 2026.2 – Prof. George Lima).

Implementação completa em **C++17** (utilizando apenas a biblioteca padrão) do algoritmo de compressão e descompressão **LZW (Lempel-Ziv-Welch)** para arquivos reais binários e de texto.

---

## 1. Equipe

- **[Preencher com o(s) nome(s) do(s) componente(s) da equipe]**

---

## 2. Compilação e Execução

### Ambiente de Referência
- Ubuntu 24.04 LTS
- `g++` 13 (`-std=c++17`, apenas biblioteca padrão)
- `make`

### Comandos de Build

```bash
# Compilar o executável ./lzw_tool na raiz do projeto
make

# Compilar e executar a suíte de testes automatizados (unitários, integração e borda)
make test

# Gerar os arquivos de teste em tests/casos/ (use "make casos-rapido" para omitir os de 20 MB)
make casos

# Testes de integração: ida e volta com cmp, erros de CLI/formato e modo --debug
make integracao

# Remover artefatos de compilação e casos gerados
make clean
```

### Sintaxe de Execução

```bash
./lzw_tool [--debug] <MODO> <arquivo_entrada> <arquivo_saida>
```

Onde `<MODO>` é obrigatório:
- `--com`: comprime `<arquivo_entrada>` e grava o resultado em `<arquivo_saida>` silenciosamente.
- `--desc`: descomprime `<arquivo_entrada>` e restaura o arquivo original em `<arquivo_saida>`.
- `--debug` (opcional, deve preceder o modo): executa normalmente a operação e imprime na saída padrão (`stdout`) o rastro passo a passo do algoritmo, incluindo strings avaliadas, códigos emitidos/lidos, novas entradas do dicionário, trocas de largura de bits, ocorrências do caso especial `KwKwK` e eventos de dicionário cheio.

Exemplos:

```bash
./lzw_tool --com dados.txt dados.lzw
./lzw_tool --desc dados.lzw dados_restaurado.txt
./lzw_tool --debug --com teste.txt teste.lzw
./lzw_tool --debug --desc teste.lzw teste_restaurado.txt
```

Em caso de parâmetros inválidos, arquivo inexistente ou arquivo comprimido mal-formado, uma mensagem descritiva é escrita em `stderr` e o programa encerra com código de retorno diferente de zero.

---

## 3. Versão Implementada e Largura dos Códigos

Foi implementada a **versão avançada com códigos de largura variável**:

- **Largura inicial (`min_bits`):** 9 bits (códigos `0..511`).
- **Largura máxima padrão (`max_bits`):** 16 bits (até `65536` entradas, códigos `0..65535`). O formato de cabeçalho e os motores suportam qualquer largura máxima entre 12 e 16 bits.
- **Crescimento dinâmico:** a largura cresce automaticamente (`9 → 10 → 11 → 12 → 13 → 14 → 15 → 16` bits) conforme o dicionário atinge os limites de potência de dois (`512, 1024, ..., 32768`). Em arquivos pequenos, apenas 9–12 bits são usados; em arquivos maiores, o dicionário aproveita até 65.536 entradas para melhorar a taxa de compressão.

---

## 4. Estruturas de Dados Utilizadas

### 4.1 Codificador (`HashEncoderDictionary`)
Foi implementada uma **Tabela Hash própria com endereçamento aberto e sondagem linear**:

- **Organização dos nós (`Slot`):** vetor contíguo em memória de structs `{ uint32_t key; uint32_t code; uint32_t generation; }`, evitando alocações dinâmicas por nó e maximizando localidade de cache.
- **Chave:** cada entrada é identificada estritamente pelo par **(código do prefixo, byte sufixo)**, nunca pela string completa. Como `prefix < 65536` e `suffix < 256`, o par é empacotado de forma bijetora em 24 bits: `key = (prefix << 8) | suffix`.
- **Capacidade e fator de carga:** o tamanho da tabela é a menor potência de dois maior ou igual a `2 × max_entries` (`131.072` slots para `max_bits = 16`), garantindo fator de carga sempre $\le 0{,}5$.
- **Função de dispersão:** dispersão multiplicativa de Knuth seguida de mistura de bits (*bit mixing*):
  `h = key * 2654435761u; h ^= (h >> 16); index = h & (table_size - 1)`.
- **Tratamento de colisões:** sondagem linear circular `index = (index + 1) & mask`.
- **Reset em $O(1)$:** cada slot armazena um inteiro `generation`; limpar o dicionário consiste apenas em incrementar `generation_` (sem precisar zerar os 131.072 slots), garantindo $O(1)$ amortizado no reset e $O(1)$ esperado em `find` e `insert`.

### 4.2 Decodificador (`ArrayDecoderDictionary`)
Foi utilizado um **Vetor de Indexação Direta (`std::vector<Entry>`)** com tamanho pré-alocado igual à capacidade do dicionário:

- **Organização dos nós (`Entry`):** `{ uint32_t prefix; uint8_t suffix; uint8_t first_byte; uint32_t length; }`.
- **Acesso em $O(1)$:** dado um código numérico `c`, o acesso é direto por índice (`entries_[c]`), e a consulta ao primeiro byte (`firstByte(c)`) é $O(1)$ — essencial para o caso especial **`KwKwK`** (quando o código lido ainda não existe no dicionário do decodificador e coincide com `next_code`, sendo reconstruído como `string(prev_code) + firstByte(prev_code)`).
- **Reconstrução iterativa sem recursão:** como cada nó guarda o `length` exato da sequência, `decode()` redimensiona um buffer reutilizável para `length` e preenche de trás para frente (`pos = length - 1` até `0`) seguindo `prefix`, rodando em tempo $O(\text{comprimento})$ sem risco de estouro de pilha (*stack overflow*) mesmo em cadeias longas de bytes repetidos.

---

## 5. Estratégia de Tratamento do Dicionário Cheio

A estratégia padrão adotada é o **Reset do Dicionário com código explícito (`CLEAR_CODE = 256`)** (a arquitetura também implementa a política **Freeze**, selecionável via cabeçalho).

### Sincronização Exata entre Codificador e Decodificador
Como o decodificador insere novas entradas um passo atrás do codificador, a sincronização é garantida por duas regras invariantes:

1. **Incremento de largura de bits:** imediatamente após emitir um código `c` (antes de inserir a nova entrada), o `next_code` do codificador é idêntico ao `next_code` do decodificador após ler `c` e inserir a entrada anterior (para todo código a partir do segundo). Ambos incrementam `bit_width` sob exatamente a mesma condição: `next_code == (1 << bit_width)` e `bit_width < max_bits`. O codificador também aplica essa verificação após o último prefixo antes de emitir `EOF_CODE`, mantendo `EOF_CODE` perfeitamente alinhado mesmo quando o arquivo termina exatamente numa fronteira de largura de bits.
2. **Reset do dicionário:** quando o dicionário do codificador está cheio (`next_code == max_entries`) e ocorre uma nova quebra de prefixo, o codificador emite o prefixo atual, emite `CLEAR_CODE` (`256`) na largura atual (`max_bits`), limpa o dicionário para `next_code = 258` e volta `bit_width` para `9`. Ao ler `CLEAR_CODE`, o decodificador executa exatamente o mesmo reset e reinicia o estado (`has_prev = false`), mantendo ambos em perfeita sincronia independentemente de quantas vezes o dicionário encha.

---

## 6. Especificação do Formato do Arquivo Comprimido (`.lzw`)

Qualquer decodificador compatível pode ser implementado seguindo exatamente esta especificação:

### 6.1 Cabeçalho Binário (8 bytes fixos)

| Offset | Tamanho | Campo | Valor / Descrição |
|---:|---:|---|---|
| `0` | 4 bytes | `magic` | Identificador ASCII `"LZW1"` (`0x4C 0x5A 0x57 0x31`) |
| `4` | 1 byte | `version` | Versão do formato: `0x01` |
| `5` | 1 byte | `min_bits` | Largura inicial dos códigos: `9` (`0x09`) |
| `6` | 1 byte | `max_bits` | Largura máxima dos códigos: `12..16` (padrão `16` = `0x10`) |
| `7` | 1 byte | `strategy` | Política de dicionário cheio: `0x00` = Reset, `0x01` = Freeze |

### 6.2 Tabela de Códigos
- `0 .. 255`: símbolos literais de 1 byte.
- `256` (`CLEAR_CODE`): sinaliza limpeza do dicionário para `next_code = 258` e retorno da largura de bits para `min_bits` (apenas quando `strategy == 0x00`).
- `257` (`EOF_CODE`): marca inequivocamente o fim do fluxo comprimido.
- `258 .. (2^max_bits - 1)`: entradas aprendidas dinamicamente.

### 6.3 Ordem dos Bits e Término do Fluxo
- **Empacotamento:** **MSB-first** (o bit mais significativo de cada código é inserido primeiro no fluxo de saída). Por exemplo, dois códigos de 12 bits `0xABC` e `0xDEF` produzem exatamente os 3 bytes `0xAB 0xCD 0xEF`.
- **Término:** o codificador sempre finaliza o fluxo emitindo `EOF_CODE` (`257`) na largura de bits corrente (incluindo para arquivos vazios, que produzem cabeçalho + `EOF_CODE` em 9 bits).
- **Preenchimento (*padding*):** se o último byte estiver incompleto após `EOF_CODE`, os bits menos significativos restantes (`1..7` bits) são preenchidos com `0`. O decodificador valida que não há bits de preenchimento diferentes de zero nem bytes excedentes após `EOF_CODE`.

---

## 7. Testes de Desempenho e Taxas de Compressão

Os testes foram executados na máquina de referência (Ubuntu 24.04 LTS, `g++ 13.3.0 -O3`, configuração padrão `9..16` bits com `RESET`). A integridade byte a byte de todos os arquivos foi verificada com `cmp`.

A **taxa de compressão** é definida conforme a especificação como $\text{tamanho comprimido} / \text{tamanho original}$ (valores menores que `1.0` indicam redução de tamanho).

| Categoria | Arquivo | Tamanho Original (B) | Tamanho Comprimido (B) | Taxa | Tempo Com. (s) | Tempo Desc. (s) | Integridade |
|---|---|---:|---:|---:|---:|---:|---|
| Redundante (Texto) | `mata54-lzw-especificacao.md` | 12.028 | 6.324 | `0.5258` | 0,009 | 0,005 | OK (`cmp`) |
| Redundante (Código-fonte) | `codigo_fonte.cpp` (concatenado) | 58.595 | 20.552 | `0.3507` | 0,009 | 0,006 | OK (`cmp`) |
| Redundante (Imagem BMP) | `imagem.bmp` (512×512, 24 bits) | 786.486 | 158.394 | `0.2014` | 0,030 | 0,011 | OK (`cmp`) |
| Já comprimido (PDF) | `mata54-lzw-especificacao.pdf` | 72.218 | 97.473 | `1.3497` | 0,008 | 0,006 | OK (`cmp`) |
| Já comprimido (ZIP) | `spec.zip` (PDF compactado) | 69.133 | 97.205 | `1.4061` | 0,008 | 0,006 | OK (`cmp`) |
| Borda (Vazio) | `vazio.bin` | 0 | 10 | `N/A` | 0,004 | 0,005 | OK (`cmp`) |
| Borda (1 byte) | `um_byte.bin` | 1 | 11 | `11.0000` | 0,005 | 0,004 | OK (`cmp`) |
| Borda (Byte repetido) | `repetido_1mb.bin` (`'A'` × 1 MiB) | 1.048.576 | 1.873 | `0.0018` | 0,030 | 0,008 | OK (`cmp`) |
| Borda (Grande 20 MiB redundante) | `grande_texto_20mb.txt` | 20.971.520 | 4.851.665 | `0.2313` | 0,732 | 0,195 | OK (`cmp`) |
| Borda (Grande 20 MiB aleatório) | `grande_aleatorio_20mb.bin` | 20.971.520 | 28.826.812 | `1.3746` | 0,642 | 0,559 | OK (`cmp`) |

### Análise dos Resultados
- **Arquivos com redundância:** o LZW reduziu o texto Markdown em **47,4%**, o código-fonte em **64,9%**, a imagem BMP sem compressão em **79,9%** e o arquivo de 20 MiB de texto/código em **76,9%**. No caso extremo de 1 MiB de um único byte repetido, o crescimento quadrático dos prefixos aprendidos comprimiu o arquivo para apenas **1.873 bytes** (taxa `0.0018`).
- **Arquivos já comprimidos e aleatórios:** como PDF, ZIP e dados pseudoaleatórios possuem alta entropia (poucos padrões repetidos), quase todo byte gera uma nova entrada e os códigos passam de 8 bits para 9–16 bits, resultando em expansão esperada (~1,35× a 1,41×), com integridade 100% preservada.
- **Casos de borda pequenos:** arquivos de 0 e 1 byte possuem sobrecarga fixa do cabeçalho (8 bytes) mais o código `EOF_CODE` (9 bits, arredondado para 2 bytes no vazio) e eventual byte literal.
- **Desempenho:** graças à tabela hash contígua com reset em $O(1)$, ao vetor de decodificação direta e ao I/O com buffer de 64 KiB, arquivos de **20 MiB** foram comprimidos e descomprimidos em **menos de 0,75 segundos** (cerca de 80× abaixo do limite de 60 segundos da especificação), incluindo centenas de resets completos do dicionário no teste aleatório de 20 MiB.
