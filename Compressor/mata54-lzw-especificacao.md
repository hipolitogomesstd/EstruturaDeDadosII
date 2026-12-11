Universidade Federal da Bahia (UFBA) Instituto de Computação (IC)

Departamento de Ciência da Computação (DCC)

MATA54 - Algoritmos e Estruturas de Dados II – 2026.2 – Prof. George Lima

### Compressão de Dados – Método LZW

**Especificação:** 16/11/2026 – **Entrega:** 13/12/2026.

# 1 Introdução e Objetivo

O objetivo deste trabalho prático é consolidar o conhecimento sobre algoritmos de compressão de dados baseados em dicionário, especificamente o algoritmo **LZW** **(Lempel-Ziv-Welch)**. O trabalho prevê o projeto e implementação de um programa completo capaz de codificar (com- primir) e decodificar (descomprimir) arquivos reais binários e de texto, utilizando estruturas de dados adequadas para garantir eficiência.

# 2 Especificação do Programa

O programa deve ser executável via linha de comando. A sintaxe de execução esperada é:

```
./lzw_tool [--debug] <MODO> <arquivo_entrada> <arquivo_saida>
```

onde `<MODO>` é obrigatório e assume um dos valores abaixo:

- `--com` : Executa a **compressão** do `arquivo_entrada` e salva no `arquivo_saida` de forma silenciosa.
- `--desc` : Executa a **descompressão** do `arquivo_entrada` (que deve estar no formato comprimido) e restaura os dados originais no `arquivo_saida`.

A opção `--debug` é um parâmetro opcional que deve ser considerado na implementação. Quando esta opção estiver presente, ela deve preceder o modo. Exemplos:

```
./lzw_tool --com dados.txt dados.lzw
./lzw_tool --desc dados.lzw dados_restaurado.txt
./lzw_tool --debug --com teste.txt teste.lzw
./lzw_tool --debug --desc teste.lzw teste_restaurado.txt
```

Em caso de parâmetros inválidos, arquivo de entrada inexistente ou arquivo comprimido mal- formado, o programa deve imprimir uma mensagem de erro na saída de erro (_stderr_) e terminar com código de retorno diferente de zero.

## 2.1 Modo Debug

No modo `--debug`, o programa executa normalmente a operação indicada (gerando o arquivo de saída) e, adicionalmente, imprime na saída padrão (_stdout_) o rastro passo a passo do algo- ritmo. Para cada passo devem ser exibidos: a _string_ atual sendo avaliada, o código emitido (na compressão) ou lido (na descompressão), e as novas entradas adicionadas ao dicionário (índice e par prefixo/sufixo). Eventos de dicionário cheio (congelamento ou _reset_) também devem ser registrados.

O formato exato fica a critério da equipe, desde que seja legível e contenha as informações acima. Um formato possível, para a entrada `ABABABA`, é:

| `passo` `string` | `emite` `nova` | `entrada` |  |
| --- | ---: | --- | --- |
| `4` `ABA` | `258` - |  |  |
| necessário que seja | eficiente para | arquivos | grandes. |

```
"AB""BA"
"ABA"
```

(de alguns bytes a poucos kilobytes); não é

# 3 Requisitos Técnicos e Estruturas de Dados

Para que a implementação seja validada e alcance um desempenho aceitável em arquivos reais (como imagens JPG, documentos PDF ou executáveis), as seguintes restrições de projeto devem ser seguidas:

## 3.1 Codificador (Compressão)

Durante a compressão, o programa precisa buscar rapidamente se uma sequência de bytes já existe no dicionário.

- É **obrigatório** o uso de uma estrutura de busca eficiente, como uma **Trie** **(Árvore** **de** **Prefixos)** ou uma **Tabela** **Hash**. Buscas lineares em vetores resultarão em perda sig- nificativa de eficiência, o que deve ser refletido na avaliação do trabalho. Um programa ineficiente pode ser inviável para arquivos grandes.
- Cada entrada do dicionário deve ser identificada pelo par **(código** **do** **prefixo,** **byte** **sufixo)**, e não pela _string_ completa. Dessa forma, cada passo da compressão custa tempo _O_(1) (esperado, no caso da Hash), independentemente do comprimento das sequências armazenadas. Usar a _string_ inteira como chave torna cada busca proporcional ao seu tamanho e será considerado uso ineficiente.
- É permitido usar estruturas da biblioteca padrão da linguagem (por exemplo, `dict` em Python ou `std::unordered_map` em C++), desde que respeitado o item anterior. Equi- pes que implementarem a própria Trie ou Tabela Hash devem descrever no relatório a organização dos nós, a função de dispersão e o tratamento de colisões, conforme o caso.

## 3.2 Decodificador (Descompressão)

Como os códigos são gerados de forma sequencial, o dicionário de descompressão pode ser modelado usando uma estrutura de indexação direta.

- O uso de um **Vetor** **(Array)** de strings ou nós estruturados (por exemplo, pares pre- fixo/sufixo) é suficiente e recomendado para o decodificador, garantindo acesso em tempo _O_(1) a partir do código numérico lido.
- Atenção ao caso especial em que o código lido ainda não existe no dicionário do decodifi- cador (o chamado caso _KwKwK_, que ocorre, por exemplo, em entradas como `ABABABA` ou `AAAA`). O decodificador insere entradas um passo atrás do codificador, e esse caso precisa ser tratado explicitamente.

## 3.3 Manipulação de Bits

Os índices originais (0 a 255) cabem em 8 bits, mas os novos códigos gerados pelo LZW exigirão mais do que isso. Duas versões são aceitas:

1. **Versão** **básica:** códigos de largura fixa de, no mínimo, **12** **bits**.
2. **Versão** **avançada** **(opcional):** códigos de largura variável, iniciando em 9 bits e cres- cendo dinamicamente até uma largura máxima de, no mínimo, 12 bits, definida pela equipe.

- Como os sistemas de arquivos operam com pacotes de 8 bits (1 byte), o aluno deverá implementar operações _bitwise_ (deslocamentos lógicos `<<`, `>>` e máscaras `AND`, `OR`) para agrupar e escrever códigos de 12 bits corretamente (ex: dois códigos de 12 bits ocupam exatamente 3 bytes).
- Recomenda-se escrever os bits a partir do mais significativo (_MSB_ _first_). Qualquer que seja a convenção adotada, ela deve constar no relatório.

## 3.4 Formato do Arquivo Comprimido

O formato do arquivo comprimido fica a critério da equipe, mas deve ser **descrito** **no** **relatório** com precisão suficiente para que outra pessoa possa implementar um decodificador compatível. Recomenda-se:

- um pequeno cabeçalho contendo um identificador do formato (_magic_ _number_) e os parâ- metros necessários à descompressão (largura dos códigos, largura máxima e estratégia de dicionário cheio, conforme o caso);
- um mecanismo inequívoco de término dos dados: na versão de largura fixa, os bits de preenchimento do último byte são insuficientes para formar um código e podem ser des- cartados; na versão de largura variável, é necessário um código de fim (EOF) reservado ou

    1. registro do tamanho original no cabeçalho.

## 3.5 Tratamento do Dicionário Cheio

Se códigos de 12 bits forem usados, o dicionário suportará até 4096 entradas (0 a 4095). A implementação deve especificar uma estratégia clara para quando o limite for atingido:

1. Congelar o dicionário e continuar operando apenas com os códigos já aprendidos; ou
2. Limpar o dicionário (reset), mantendo apenas as raízes (0 a 255), e reiniciar o aprendizado.

A estratégia escolhida deve constar no relatório e ser suportada tanto na compressão quanto na descompressão. Como o decodificador insere entradas um passo atrás do codificador, o momento exato do congelamento ou do _reset_ deve ser idêntico nos dois lados; erros nesse ponto costumam aparecer apenas em arquivos grandes o suficiente para encher o dicionário. Na versão de largura variável com _reset_, recomenda-se reservar um código de limpeza (por exemplo, 256) emitido pelo codificador.

# 4 Testes e Desempenho

A correção será verificada comprimindo e descomprimindo um conjunto de arquivos de teste e comparando o resultado com o original por meio de `md5sum` ou `cmp`. O conjunto incluirá:

- **arquivos** **com** **redundância**, como textos, código-fonte e imagens BMP, nos quais se espera redução de tamanho;

<div></div>

- **arquivos** **já** **comprimidos**, como JPG, PDF e ZIP, que servem para verificar a integri- dade. Nesses arquivos é esperado que a saída do LZW seja _maior_ que a entrada (até cerca de 1,5 vez com códigos de 12 bits), e isso não será penalizado;
- **casos** **de** **borda**: arquivo vazio, arquivo de 1 byte, arquivo formado por um único byte repetido e arquivos grandes o suficiente para encher o dicionário diversas vezes. Os arquivos de teste terão até 20 MB. Cada operação de compressão ou descompressão deve

terminar em até 60 segundos na máquina de correção. Programas que excederem esse limite serão considerados ineficientes no respectivo teste.

O relatório deve conter uma tabela com a taxa de compressão (tamanho comprimido / tamanho original) obtida para pelo menos um arquivo de cada categoria acima, acompanhada de um breve comentário sobre os resultados.

# 5 Ambiente de Execução

O código deve compilar e rodar no seguinte ambiente de referência: **Ubuntu** **24.04** **LTS**, com **gcc/g++** **13** (padrões `-std=c11` ou `-std=c++17`) ou **Python** **3.12**, utilizando apenas a biblioteca padrão.

- **C/C++:** o comando `make`, executado na raiz do projeto, deve gerar o executável `lzw_tool` nessa mesma pasta.
- **Python:** a raiz do projeto deve conter um arquivo `lzw_tool` executável, iniciado pela linha `#!/usr/bin/env` `python3`. Nesse caso, o `Makefile` pode se limitar a ajustar a permissão de execução (`chmod` `+x` `lzw_tool`).
- É proibido o uso de bibliotecas ou módulos de compressão de terceiros ou da biblioteca padrão (como `zlib`, ou os módulos `zlib`, `gzip`, `bz2` e `lzma` do Python).

# 6 Critérios de Avaliação

O trabalho valerá 10 pontos, distribuídos da seguinte forma:

**Critério** **Pontuação**

**Correção** **e** **Integridade:** O arquivo descomprimido é exatamente 4 pts (byte a byte) idêntico ao arquivo original de entrada, em todos os arqui- vos do conjunto de teste, incluindo os casos de borda, comprovado por

comandos como `cmp` ou `md5sum`. **Manipulação** **de** **Bits:** O arquivo comprimido realmente empacota 2 pts bits de forma eficiente (ex: 12 bits), reduzindo o tamanho de arquivos

com redundância. **Estruturas** **de** **Dados** **Eficientes:** Uso correto de Hash ou Trie na 2 pts compressão, com entradas identificadas por (código do prefixo, byte), e

de vetor na descompressão, respeitando os limites de tempo da Seção 4. **Modo** **Debug** **e** **CLI:** O programa responde corretamente aos parâme- 1 pt tros `--com`, `--desc` e `--debug`, exibindo o rastro lógico da compressão e

da descompressão no modo debug e tratando parâmetros inválidos. **Qualidade** **de** **Código** **e** **Relatório:** Código limpo, comentado e mo- 1 pt dularizado, e relatório (`README.md`) contendo os itens da Seção 7.

O professor poderá convocar as equipes para uma arguição sobre o trabalho entregue. A nota de cada componente poderá ser ajustada conforme o domínio demonstrado sobre a implementação.

# 7 Instruções de Entrega

O trabalho pode ser feito em equipes de no máximo 3 componentes. A implementação deve ser entregue em código fonte (em C, C++ ou Python), acompanhado de um arquivo `Makefile` e do relatório `README.md` até a data estipulada. O relatório deve conter:

- nomes dos componentes da equipe;
- instruções de compilação e execução;
- versão implementada (largura fixa ou variável) e largura dos códigos;
- estrutura de dados usada na compressão e na descompressão, com justificativa;
- estratégia de tratamento do dicionário cheio;
- descrição do formato do arquivo comprimido (cabeçalho, ordem dos bits e término);
- tabela de taxas de compressão (Seção 4).

Falhas de compilação no ambiente de referência implicarão em atribuição de nota zero ao trabalho. Portanto, tenham certeza de que o código fonte compilará corretamente e que os scripts e processo de compilação estejam bem especificados no arquivo `README.md`.
