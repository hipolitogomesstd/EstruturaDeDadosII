# Compressor LZW (`lzw_tool`)

Trabalho prático de **MATA54 – Algoritmos e Estruturas de Dados II** (UFBA / IC / DCC, 2026.2, Prof. George Lima).

Compressão e descompressão de arquivos com o método LZW, em C++17, usando apenas a biblioteca padrão.

## 1. Equipe

- Hipólito Gomes
- Valque Pinho
- Vinícius Schedler

## 2. Compilação e execução

Ambiente: Ubuntu 24.04 LTS, `g++` 13 e `make`. Na raiz do projeto:

```bash
make          # gera o executável ./lzw_tool
make clean    # remove o executável e a pasta build/
```

Sintaxe:

```bash
./lzw_tool [--debug] <--com|--desc> <arquivo_entrada> <arquivo_saida>
```

```bash
./lzw_tool --com dados.txt dados.lzw
./lzw_tool --desc dados.lzw dados_restaurado.txt
./lzw_tool --debug --com teste.txt teste.lzw
./lzw_tool --debug --desc teste.lzw teste_restaurado.txt
```

Sem `--debug`, o programa não imprime nada. Com `--debug` (sempre antes do modo), ele também imprime na saída padrão o rastro do algoritmo: passo, largura do código, palavra avaliada, código emitido ou lido e nova entrada `código = (prefixo, sufixo)`, além das trocas de largura, do caso KwKwK, do dicionário cheio, do reset e do EOF.

Em caso de erro (parâmetros inválidos, arquivo inexistente, arquivo comprimido malformado), a mensagem vai para `stderr` e o código de retorno é diferente de zero. A saída parcial é removida. Se o arquivo de saída já existia, o `.lzw` é conferido por inteiro antes de sobrescrevê-lo; assim, uma entrada malformada não destrói o conteúdo anterior.

### Testes

```bash
make test                 # testes unitários (só g++)
make integracao           # testes do executável (exige python3)
make integracao-grandes   # inclui arquivos de 20 MiB
```

Os testes de integração comparam a saída com um codificador e um decodificador de referência escritos à parte, em Python, e com exercícios de LZW resolvidos no gabarito da lista 03. Há casos que terminam antes, em cima e depois de cada troca de largura e do reset.

## 3. Versão implementada

Versão avançada, com códigos de **largura variável de 9 a 16 bits**. São no máximo 65536 códigos:

| Código | Significado |
|---|---|
| 0 a 255 | raízes (um código para cada byte) |
| 256 | `CLEAR_CODE`: limpar o dicionário |
| 257 | `EOF_CODE`: fim dos dados |
| 258 a 65535 | palavras aprendidas |

Em relação ao pseudocódigo da disciplina, a diferença está nos dois códigos reservados: a primeira palavra aprendida recebe o código 258, e não 256. Para `ABABABA`, o exemplo da especificação emite 65, 66, 256, 258; este programa emite 65, 66, **258, 260** e depois 257 (EOF). Os passos são os mesmos, com os códigos aprendidos deslocados em 2.

## 4. Estruturas de dados

### 4.1 Compressão: tabela hash

O codificador precisa descobrir, a cada byte lido, se a palavra atual seguida desse byte já está no dicionário. Para isso implementamos uma tabela hash com encadeamento implícito (endereçamento aberto) e sondagem linear, em `encoder_dictionary`.

- **Entrada:** `{chave, código, geração}`, três inteiros de 32 bits (12 bytes), em um vetor contíguo.
- **Chave:** o par (código do prefixo, byte sufixo), e não a palavra inteira. O par é guardado em um inteiro, `chave = (prefixo << 8) | sufixo`. Como o prefixo ocupa até 16 bits e o sufixo 8, pares diferentes têm sempre chaves diferentes.
- **Função de dispersão:** método da multiplicação, com a constante 2654435761 (aproximadamente 0,618 × 2³²):

  ```
  h = chave * 2654435761   (mod 2^32)
  h = h XOR (h >> 16)
  posição = h AND (m - 1)
  ```

  Os bits mais altos do produto são os mais bem espalhados; o XOR os mistura aos bits baixos, que formam a posição. Como m é potência de 2, o AND equivale a `h mod m`.
- **Colisões:** sondagem linear circular, `posição = (posição + 1) AND (m - 1)`, até achar a chave ou uma posição vazia.
- **Tamanho:** m = 131072, o dobro do número de códigos. O fator de carga fica sempre abaixo de 0,5, o que limita a clusterização primária, e a tabela nunca enche. São cerca de 1,5 MiB.
- **Reset:** uma posição só vale se a sua geração for igual à geração atual da tabela. Para esvaziá-la basta incrementar a geração, sem percorrer as 131072 posições.

Escolhemos a hash porque uma trie com 256 ponteiros por nó gastaria muito mais memória, e uma trie com lista de filhos exigiria percorrer os irmãos a cada byte. A sondagem linear tem a vantagem de visitar posições vizinhas na memória.

**Custo.** Cada busca ou inserção é O(1) esperado, independentemente do tamanho da palavra, e comprimir n bytes custa O(n) esperado. Nos arquivos medidos, a média ficou entre 1,0 e 1,5 sondagens por busca. No pior caso, se muitas chaves caírem no mesmo agrupamento, uma busca pode percorrer O(m) posições. Isso não ocorreu em arquivos comuns, mas é possível construir uma entrada que provoque o problema, pois a função de dispersão é fixa.

### 4.2 Descompressão: vetor

Os códigos são criados em sequência, então o dicionário do decodificador é um vetor indexado pelo próprio código, em `decoder_dictionary`. Cada entrada guarda `{prefixo, sufixo, primeiro byte, tamanho}`: prefixo e tamanho com 32 bits, os outros dois com 8. Com o alinhamento são 12 bytes por entrada, 768 KiB no total.

- O **acesso** a uma entrada é O(1) no pior caso.
- A **reconstrução** de uma palavra segue os prefixos até a raiz e custa O(tamanho da palavra). Como o tamanho está guardado, os bytes são escritos de trás para frente direto na posição final, sem recursão. Somando todas as palavras, descomprimir custa O(tamanho do arquivo restaurado).
- O **primeiro byte** fica guardado para montar a nova entrada sem reconstruir a palavra.

**Caso KwKwK.** O decodificador cria as entradas um passo atrás do codificador. Se o código lido é exatamente o próximo a ser criado, a palavra dele é a palavra anterior seguida do primeiro byte dela mesma. Qualquer código maior que esse é rejeitado como erro.

## 5. Dicionário cheio

A estratégia é o **reset**, com um código de limpeza. Quando os 65536 códigos estão em uso e uma nova palavra precisaria ser inserida, o codificador:

1. emite o código da palavra atual;
2. emite `CLEAR_CODE` (256) em 16 bits;
3. volta ao dicionário só com as raízes, ao próximo código 258 e à largura de 9 bits.

Ao ler o `CLEAR_CODE`, o decodificador faz o mesmo. Como o momento do reset está escrito no arquivo, os dois lados não precisam deduzi-lo. Escolhemos o reset no lugar do congelamento porque o dicionário volta a se adaptar quando o conteúdo do arquivo muda.

## 6. Formato do arquivo comprimido

### 6.1 Cabeçalho (8 bytes)

| Posição | Tamanho | Conteúdo |
|---:|---:|---|
| 0 | 4 | identificador `LZW1` (`4C 5A 57 31`) |
| 4 | 1 | versão do formato: `1` |
| 5 | 1 | largura inicial dos códigos: `9` |
| 6 | 1 | largura máxima dos códigos, L: o programa grava `16`; na leitura aceita de 12 a 16 |
| 7 | 1 | estratégia de dicionário cheio: `0` (reset) |

### 6.2 Códigos e ordem dos bits

Depois do cabeçalho vêm os códigos, sem separação entre eles, do bit mais significativo para o menos significativo (**MSB-first**). O primeiro bit do código ocupa o bit mais alto ainda livre do byte atual. Com 12 bits, por exemplo, `0xABC` e `0xDEF` formam os bytes `AB CD EF`.

### 6.3 Como decodificar

Os códigos 0 a 255 são as raízes: cada um representa o byte de mesmo valor. O decodificador mantém o vetor de palavras `V`, a largura atual `w`, o próximo índice livre `k` e a palavra anterior `p`. No início e após cada `CLEAR_CODE`: `w = 9`, `k = 258` e `p` não existe. Para cada código `c`, lido com `w` bits:

1. Se `c = 257`, os dados terminaram.
2. Se `c = 256`, limpar o dicionário e voltar ao estado inicial.
3. Se `p` existe:
   - se `c = k`, a palavra de `c` é `p` seguida do primeiro byte de `p` (KwKwK);
   - inserir `V[k] = p + primeiro byte da palavra de c` e fazer `k = k + 1`.
4. Escrever a palavra de `c`, que passa a ser `p`.
5. Se `k = 2^w` e `w < L`, fazer `w = w + 1`. O novo valor já vale para o código seguinte, inclusive se ele for EOF.

São inválidos e devem ser rejeitados: um código maior que `k`; um código a partir de 258 quando `p` não existe; e um cabeçalho com valores diferentes dos da tabela acima. Quando `k` chega a `2^L`, o dicionário está cheio e o próximo código é obrigatoriamente `CLEAR_CODE` ou `EOF_CODE`.

No codificador, a entrada gerada ao emitir `c` é criada um passo antes do decodificador. Por isso ele compara com `2^w` o valor de `k` **anterior** à inserção, e repete a verificação depois do último código, antes do EOF. Os dois lados usam a mesma função, `needsWiderCode`.

### 6.4 Término

O fim é marcado por `EOF_CODE`, na largura atual. Os bits que sobrarem no último byte são zeros (0 a 7 bits) e não há nada depois deles. O decodificador rejeita arquivo sem EOF, preenchimento diferente de zero e bytes extras. O arquivo vazio vira o cabeçalho mais o EOF em 9 bits, 10 bytes no total.

O formato não tem soma de verificação: um bit trocado que ainda forme códigos válidos produz uma saída diferente sem que o erro seja percebido.

### 6.5 Exemplo completo

`ABABABA` gera os códigos 65, 66, 258, 260, 257, todos com 9 bits:

```
001000001 001000010 100000010 100000100 100000001 + 000

4C 5A 57 31 01 09 10 00   20 90 A0 50 48 08
```

## 7. Taxas de compressão

Taxa = tamanho comprimido / tamanho original; abaixo de 1 houve redução. Medições em contêiner Ubuntu 24.04 com g++ 13.3.0, em um Intel Core i5-12450H. Cada tempo é a mediana de três execuções, e todos os arquivos restaurados foram conferidos com `cmp`.

| Categoria | Arquivo | Original (B) | Comprimido (B) | Taxa | Compr. (s) | Descompr. (s) |
|---|---|---:|---:|---:|---:|---:|
| Texto (TXT) | texto dos slides | 578.629 | 148.095 | 0,2559 | 0,028 | 0,012 |
| Texto (Markdown) | README (versão inicial) | 11.427 | 6.572 | 0,5751 | 0,003 | 0,003 |
| Código-fonte | fontes C++ concatenados | 58.595 | 20.552 | 0,3507 | 0,006 | 0,003 |
| Imagem BMP | foto 1600×1000, 24 bits | 4.800.054 | 2.338.488 | 0,4872 | 0,145 | 0,072 |
| JPG | foto | 542.091 | 712.360 | 1,3141 | 0,021 | 0,013 |
| PDF | especificação do trabalho | 72.218 | 97.473 | 1,3497 | 0,005 | 0,004 |
| ZIP | slides da disciplina | 7.033.422 | 9.651.064 | 1,3722 | 0,215 | 0,183 |
| Executável | `/usr/bin/python3.12` | 8.025.024 | 3.899.960 | 0,4860 | 0,220 | 0,100 |
| Borda | vazio | 0 | 10 | não se aplica | 0,003 | 0,003 |
| Borda | 1 byte | 1 | 11 | 11,0000 | 0,003 | 0,003 |
| Borda | `A` × 1 MiB | 1.048.576 | 1.873 | 0,0018 | 0,031 | 0,009 |
| Texto grande | 20 MiB | 20.971.520 | 8.934.638 | 0,4260 | 0,646 | 0,241 |
| Misto | 20 MiB | 20.971.520 | 16.846.177 | 0,8033 | 0,610 | 0,339 |
| Aleatório | 20 MiB | 20.971.520 | 28.824.012 | 1,3744 | 0,655 | 0,497 |

"Texto grande" são palavras sorteadas do texto dos slides; "misto" é metade código-fonte repetido e metade bytes aleatórios.

**Comentários.**

- Texto, código-fonte, BMP e executável diminuíram, pois têm sequências que se repetem. O código-fonte teve taxa melhor que o Markdown, que é pequeno: em arquivos curtos o dicionário tem pouco tempo para aprender.
- JPG, PDF, ZIP e dados aleatórios aumentaram entre 31% e 38%. Neles quase não há repetição: cada código representa pouco mais de um byte e custa de 9 a 16 bits.
- No arquivo com um único byte repetido, cada palavra nova tem um byte a mais que a anterior. Com isso, 1 MiB é coberto por cerca de 1450 códigos.
- Nos arquivos vazio e de 1 byte, o resultado é dominado pelo cabeçalho e pelo EOF.
- O arquivo aleatório de 20 MiB enche o dicionário 234 vezes. As operações sobre arquivos de 20 MiB levaram cerca de 1 segundo ou menos, para um limite de 60.

## 8. Organização do código

| Arquivo (`src/` e `include/lzw/`) | Responsabilidade |
|---|---|
| `main`, `cli_parser` | argumentos e códigos de retorno |
| `lzw_application` | abertura dos arquivos e proteção da saída |
| `lzw_encoder`, `lzw_decoder` | algoritmos de compressão e descompressão |
| `encoder_dictionary` | tabela hash |
| `decoder_dictionary` | vetor de entradas |
| `bit_stream` | empacotamento e leitura dos bits |
| `file_header` | cabeçalho |
| `debug_trace` | impressão do modo `--debug` |
| `types` | códigos reservados, larguras, regra de troca de largura e erros |
