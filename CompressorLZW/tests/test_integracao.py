#!/usr/bin/env python3
"""Testes de integração do lzw_tool (só biblioteca padrão, sem módulos de compressão).

Uso: python3 tests/test_integracao.py [--grandes]

O codificador e o decodificador de referência abaixo foram escritos a partir da
descrição do formato no README, sem reaproveitar o código C++. Assim, um erro
cometido igualmente nos dois lados do lzw_tool aparece na comparação.
"""
import os
import random
import subprocess
import sys
import tempfile
import time

FERRAMENTA = os.path.abspath(os.environ.get("LZW_TOOL", "./lzw_tool"))
LIMITE_S = 60
CABECALHO = b"LZW1" + bytes([1, 9, 16, 0])
CLEAR, EOF, PRIMEIRO = 256, 257, 258

falhas = 0
total = 0


def verifica(condicao, nome):
    global falhas, total
    total += 1
    if not condicao:
        falhas += 1
        print("FALHOU:", nome)


# ---------------------------------------------------------------- referência

def empacota(pares):
    """Junta pares (código, largura) como texto binário, MSB-first."""
    bits = "".join(format(codigo, "0%db" % largura) for codigo, largura in pares)
    bits += "0" * (-len(bits) % 8)
    return int("1" + bits, 2).to_bytes(len(bits) // 8 + 1, "big")[1:]


def largura_para(maior_codigo, max_bits):
    return min(max(9, maior_codigo.bit_length()), max_bits)


def codifica(dados, max_bits=16):
    """Devolve (pares, cortes); cortes[i] = bytes consumidos até o i-ésimo código."""
    limite = 1 << max_bits
    d, proximo = {}, PRIMEIRO
    pares, cortes = [], []
    w = None
    for pos, s in enumerate(dados):
        if w is None:
            w = s
        elif (w, s) in d:
            w = d[(w, s)]
        else:
            # O maior código que pode sair agora é proximo - 1.
            largura = largura_para(proximo - 1, max_bits)
            pares.append((w, largura))
            cortes.append(pos)
            if proximo < limite:
                d[(w, s)] = proximo
                proximo += 1
            else:
                pares.append((CLEAR, largura))
                d, proximo = {}, PRIMEIRO
            w = s
    if w is not None:
        pares.append((w, largura_para(proximo - 1, max_bits)))
        cortes.append(len(dados))
        proximo += 1
    pares.append((EOF, largura_para(proximo - 1, max_bits)))
    return pares, cortes


def comprime_ref(dados):
    return CABECALHO + empacota(codifica(dados)[0])


def descomprime_ref(arquivo):
    """Decodificador com vetor de palavras completas (simples, só para teste)."""
    assert arquivo[:4] == b"LZW1" and arquivo[4:6] == b"\x01\x09" and arquivo[7] == 0
    limite = 1 << arquivo[6]
    bits = acumulado = 0
    it = iter(arquivo[8:])
    raizes = [bytes([i]) for i in range(256)] + [None, None]
    v, anterior, saida = list(raizes), None, []
    while True:
        # O codificador está uma entrada à frente: o maior código possível é len(v).
        maior = len(v) if anterior is not None else len(v) - 1
        largura = largura_para(min(maior, limite - 1), arquivo[6])
        while bits < largura:
            acumulado = (acumulado << 8) | next(it)
            bits += 8
        bits -= largura
        c = acumulado >> bits
        acumulado &= (1 << bits) - 1
        if c == EOF:
            return b"".join(saida)
        if c == CLEAR:
            v, anterior = list(raizes), None
            continue
        if c < len(v):
            x = v[c]
        else:
            assert c == len(v) and anterior is not None
            x = anterior + anterior[:1]
        saida.append(x)
        if anterior is not None and len(v) < limite:
            v.append(anterior + x[:1])
        anterior = x


# ---------------------------------------------------------------- execução

def roda(*args, **kw):
    return subprocess.run([FERRAMENTA, *args], stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, timeout=LIMITE_S, **kw)


def grava(nome, dados):
    with open(nome, "wb") as f:
        f.write(dados)


def le(nome):
    with open(nome, "rb") as f:
        return f.read()


def ida_e_volta(nome, dados, referencia=True):
    grava("e.bin", dados)
    t0 = time.perf_counter()
    c = roda("--com", "e.bin", "c.lzw")
    t1 = time.perf_counter()
    d = roda("--desc", "c.lzw", "d.bin")
    t2 = time.perf_counter()
    verifica(c.returncode == 0 and d.returncode == 0, nome + ": código de retorno")
    verifica(not (c.stdout + c.stderr + d.stdout + d.stderr), nome + ": modo normal silencioso")
    verifica(le("d.bin") == dados, nome + ": restaurado difere do original")
    if referencia:
        comprimido = le("c.lzw")
        verifica(comprimido == comprime_ref(dados), nome + ": formato difere da referência")
        verifica(descomprime_ref(comprimido) == dados, nome + ": referência não decodifica")
    return t1 - t0, t2 - t1


def bmp(largura, altura):
    linhas = bytearray()
    for y in range(altura):
        for x in range(largura):
            linhas += bytes((x // 8 % 256, y // 8 % 256, (x // 32 + y // 32) % 2 * 255))
        linhas += b"\0" * (-3 * largura % 4)
    tam = len(linhas)
    return (b"BM" + (54 + tam).to_bytes(4, "little") + bytes(4) + (54).to_bytes(4, "little")
            + (40).to_bytes(4, "little") + largura.to_bytes(4, "little")
            + altura.to_bytes(4, "little") + b"\x01\x00\x18\x00" + bytes(4)
            + tam.to_bytes(4, "little") + bytes(16) + bytes(linhas))


def texto(rng, tamanho):
    vocabulario = ["".join(rng.choices("aeiourstlnmdcp", k=rng.randint(2, 9)))
                   for _ in range(3000)]
    partes, n = [], 0
    while n < tamanho:
        p = vocabulario[min(int(rng.paretovariate(0.8)) - 1, 2999)]
        partes.append(p)
        n += len(p) + 1
    return " ".join(partes).encode()[:tamanho]


# ---------------------------------------------------------------- grupos de teste

def testa_vetores_conhecidos():
    """Fluxos calculados à mão ou tirados do gabarito da lista 03 da disciplina."""
    vetores = {
        # 65, 66, 258, 260, EOF em 9 bits: 45 bits + 3 de preenchimento
        b"ABABABA": "20 90 A0 50 48 08",
        # 65, 258, 65, EOF
        b"AAAA": "20 C0 88 30 10",
        b"": "80 80",
        b"A": "20 C0 40",
    }
    for dados, esperado in vetores.items():
        grava("e.bin", dados)
        roda("--com", "e.bin", "c.lzw")
        verifica(le("c.lzw") == CABECALHO + bytes.fromhex(esperado), "vetor manual %r" % dados)

    # Lista 03 v1.1, questão 9, com {0: a, 1: b, 2: c}: códigos >= 3 viram código + 255.
    gabarito = [0, 1, 3, 2, 4, 7, 0, 9, 10, 0]
    codigos = [c + 97 if c < 3 else c + 255 for c in gabarito] + [EOF]
    arquivo = CABECALHO + empacota([(c, 9) for c in codigos])
    grava("e.bin", b"ababcbababaaaaaaa")
    roda("--com", "e.bin", "c.lzw")
    verifica(le("c.lzw") == arquivo, "lista 03, questão 9 (compressão)")

    # Questão 11, com {0: A, 1: B, 2: C}: 0 0 1 3 5 0 2 -> AABAABAAC
    codigos = [c + 65 if c < 3 else c + 255 for c in [0, 0, 1, 3, 5, 0, 2]] + [EOF]
    grava("c.lzw", CABECALHO + empacota([(c, 9) for c in codigos]))
    roda("--desc", "c.lzw", "d.bin")
    verifica(le("d.bin") == b"AABAABAAC", "lista 03, questão 11 (descompressão)")

    # Questão 15: 0 0 1 2 6 -> AABCCC (o código 6 é o caso especial KwKwK)
    codigos = [c + 65 if c < 3 else c + 255 for c in [0, 0, 1, 2, 6]] + [EOF]
    grava("c.lzw", CABECALHO + empacota([(c, 9) for c in codigos]))
    roda("--desc", "c.lzw", "d.bin")
    verifica(le("d.bin") == b"AABCCC", "lista 03, questão 15 (KwKwK)")


def testa_casos_pequenos(rng):
    casos = {
        "vazio": b"", "1 byte": b"A", "1 byte nulo": b"\0", "2 bytes": b"AB",
        "2 bytes iguais": b"AA", "256 bytes distintos": bytes(range(256)),
        "256 bytes x 40": bytes(range(256)) * 40, "ABABABA": b"ABABABA", "AAAA": b"AAAA",
        "14 letras A": b"A" * 14, "alternado": b"\x00\xff" * 5000,
        "utf-8": "Compressão é útil: ação, ☃, 日本語\n".encode() * 50,
        "nulos": bytes(10000), "bytes altos": bytes(rng.randrange(128, 256) for _ in range(5000)),
        "quebras de linha": b"a\nb\r\nc\rd\n\n\r\r\n" * 200,
        "bmp": bmp(200, 150), "texto": texto(rng, 200000),
        "codigo-fonte": le(os.path.join(RAIZ, "src", "lzw_encoder.cpp")),
        "executavel": le(FERRAMENTA),
    }
    for nome, dados in casos.items():
        ida_e_volta(nome, dados)
    for n in range(1, 300):  # todos os comprimentos curtos, alfabeto pequeno
        ida_e_volta("curto %d" % n, bytes(rng.choices(b"AB", k=n)))


def testa_transicoes(rng):
    """Entradas que terminam antes, em cima e depois de cada troca de largura e do reset."""
    dados = rng.randbytes(200000)
    pares, cortes = codifica(dados)
    literais = [i for i, (c, _) in enumerate(pares) if c not in (CLEAR, EOF)]
    for potencia in range(9, 17):
        alvo = (1 << potencia) - 258      # entradas aprendidas até a fronteira
        for n in range(alvo - 2, alvo + 5):
            trecho = dados[:cortes[n - 1]]
            # Sem CLEAR antes do reset, n códigos são emitidos e depois vem o EOF.
            pares_n = codifica(trecho)[0]
            verifica(sum(c not in (CLEAR, EOF) for c, _ in pares_n) == n, "corte do teste")
            ida_e_volta("fronteira 2^%d, %d codigos" % (potencia, n), trecho)
    larguras = {l for _, l in pares}
    verifica(larguras == set(range(9, 17)), "entrada passa por todas as larguras")
    depois = pares[pares.index((CLEAR, 16)) + 1]
    verifica(depois[1] == 9 and len(literais) > 65536 - 258, "reset volta de 16 para 9 bits")


def testa_resets(rng):
    for nome, dados in {
        "aleatorio 1 MB": rng.randbytes(1000000),
        "texto 3 MB": texto(rng, 3000000),
        "byte repetido 1 MiB": b"A" * (1 << 20),
        "misto": rng.randbytes(300000) + bytes(300000) + texto(rng, 300000),
    }.items():
        ida_e_volta(nome, dados)
    verifica(sum(c == CLEAR for c, _ in codifica(rng.randbytes(1000000))[0]) > 5,
             "entrada aleatória provoca vários resets")


def testa_larguras_maximas(rng):
    """O formato aceita largura máxima de 12 a 16; aqui o arquivo vem da referência."""
    dados = rng.randbytes(60000) + texto(rng, 60000)
    for max_bits in range(12, 17):
        fluxo = empacota(codifica(dados, max_bits)[0])
        grava("c.lzw", CABECALHO[:6] + bytes([max_bits, 0]) + fluxo)
        r = roda("--desc", "c.lzw", "d.bin")
        verifica(r.returncode == 0 and le("d.bin") == dados, "largura máxima %d" % max_bits)


def testa_malformados(rng):
    original = b"ABABABA" * 300 + rng.randbytes(2000)
    valido = comprime_ref(original)
    nove = lambda *codigos: CABECALHO + empacota([(c, 9) for c in codigos])
    cheio = codifica(rng.randbytes(100000))[0]
    cheio = cheio[:cheio.index((CLEAR, 16))]  # dicionário cheio, CLEAR ainda não lido
    casos = {
        "vazio": b"", "cabecalho incompleto": CABECALHO[:7], "so cabecalho": CABECALHO,
        "magic incorreto": b"LZW2" + valido[4:], "versao invalida": b"LZW1\x02" + valido[5:],
        "largura inicial invalida": b"LZW1\x01\x08" + valido[6:],
        "largura maxima 11": valido[:6] + b"\x0b" + valido[7:],
        "largura maxima 17": valido[:6] + b"\x11" + valido[7:],
        "estrategia invalida": valido[:7] + b"\x02" + valido[8:],
        "primeiro codigo inexistente": nove(258, EOF), "codigo alem do proximo": nove(65, 259, EOF),
        "codigo 511": nove(65, 511, EOF), "sem EOF": nove(65, 66, 67, 68, 69, 70, 71, 72),
        "codigo apos CLEAR inexistente": nove(65, 66, CLEAR, 258, EOF),
        "byte extra apos EOF": valido + b"\0", "fluxo duplicado": valido + valido,
        "preenchimento nao nulo": CABECALHO + bytes.fromhex("2090A0504809"),
        "texto comum": b"isto nao e um arquivo lzw\n" * 10, "aleatorio": rng.randbytes(500),
        "dicionario cheio sem EOF": CABECALHO + empacota(cheio),
    }
    for corte in range(len(valido)):
        if corte < 40 or corte % 97 == 0 or corte > len(valido) - 10:
            casos["truncado em %d" % corte] = valido[:corte]
    for nome, dados in casos.items():
        grava("ruim.lzw", dados)
        grava("existente.bin", b"conteudo anterior")
        r = roda("--desc", "ruim.lzw", "existente.bin")
        verifica(r.returncode == 1 and r.stderr.startswith(b"Erro: ") and not r.stdout,
                 "malformado (%s): rc=%d" % (nome, r.returncode))
        verifica(os.path.exists("existente.bin") and le("existente.bin") == b"conteudo anterior",
                 "malformado (%s): saída anterior foi destruída" % nome)
        roda("--desc", "ruim.lzw", "nova.bin")
        verifica(not os.path.exists("nova.bin"), "malformado (%s): saída parcial" % nome)
    grava("ruim.lzw", CABECALHO + empacota(cheio + [(65, 16), (EOF, 16)]))
    r = roda("--desc", "ruim.lzw", "nova.bin")
    verifica(r.returncode == 1 and b"sem CLEAR" in r.stderr, "dicionário cheio sem CLEAR")

    # Fluxo de exatos 64 KiB (o buffer do leitor), com e sem um byte sobrando depois.
    bloco = CABECALHO + empacota([(65, 9), (CLEAR, 9)] * 29126 + [(65, 9), (EOF, 9)])
    verifica(len(bloco) == 8 + 65536, "tamanho do bloco de teste")
    grava("ruim.lzw", bloco)
    verifica(roda("--desc", "ruim.lzw", "nova.bin").returncode == 0
             and le("nova.bin") == b"A" * 29127, "EOF no fim do buffer")
    grava("ruim.lzw", bloco + b"\0")
    verifica(roda("--desc", "ruim.lzw", "nova.bin").returncode == 1, "byte extra após o buffer")

    grava("ruim.lzw", comprime_ref(rng.randbytes(200000))[:-5])  # erro só no final
    os.symlink("alvo", "quebrado")
    roda("--desc", "ruim.lzw", "quebrado")
    verifica(os.path.islink("quebrado") and not os.path.exists("alvo"), "link quebrado com erro")

    # Trocas arbitrárias de bits: pode dar erro ou outro conteúdo, nunca travar ou abortar.
    for _ in range(300):
        dados = bytearray(valido)
        dados[rng.randrange(8, len(dados))] ^= 1 << rng.randrange(8)
        grava("ruim.lzw", dados)
        verifica(roda("--desc", "ruim.lzw", "x.bin").returncode in (0, 1), "bit trocado")


def testa_cli():
    grava("e.txt", b"ABABABA")
    os.makedirs("dir", exist_ok=True)
    erros = [
        [], ["--com"], ["--com", "e.txt"], ["--com", "e.txt", "s", "extra"],
        ["--debug", "--com", "e.txt"], ["--debug", "--com", "e.txt", "s", "extra"],
        ["--com", "--debug", "e.txt", "s"], ["--com", "e.txt", "s", "--debug"],
        ["--zip", "e.txt", "s"], ["com", "e.txt", "s"], ["--verbose", "--com", "e.txt", "s"],
        ["--com", "", "s"], ["--com", "e.txt", ""], ["--com", "nao_existe", "s"],
        ["--com", "dir", "s"], ["--desc", "dir", "s"], ["--com", "e.txt", "dir"],
        ["--com", "e.txt", "dir_inexistente/s"], ["--com", "e.txt", "e.txt"],
        ["--com", "e.txt", "./dir/../e.txt"], ["--desc", "e.txt", "s"],
    ]
    for args in erros:
        r = roda(*args)
        verifica(r.returncode != 0 and r.stderr and not r.stdout, "CLI deveria falhar: %s" % args)
        verifica(not os.path.exists("s"), "CLI criou saída em erro: %s" % args)
    verifica(le("e.txt") == b"ABABABA", "entrada preservada após erros")

    if os.geteuid() != 0:  # root ignora permissões
        grava("trancado", b"x")
        os.chmod("trancado", 0)
        verifica(roda("--com", "trancado", "s").returncode != 0, "entrada sem permissão")
        verifica(roda("--com", "e.txt", "trancado").returncode != 0, "saída sem permissão")
        verifica(os.path.getsize("trancado") == 1, "saída sem permissão foi preservada")
        os.chmod("trancado", 0o600)

        os.mkdir("somente_leitura")
        grava("somente_leitura/s", b"antigo")
        os.chmod("somente_leitura", 0o555)
        verifica(roda("--com", "e.txt", "somente_leitura/s").returncode == 0,
                 "saída gravável em diretório sem escrita")
        os.chmod("somente_leitura", 0o755)

    grava("s.lzw", b"antigo")
    os.chmod("s.lzw", 0o640)
    verifica(roda("--com", "e.txt", "s.lzw").returncode == 0, "sobrescreve saída existente")
    verifica(os.stat("s.lzw").st_mode & 0o777 == 0o640, "permissões da saída mantidas")
    os.symlink("s.lzw", "atalho")
    verifica(roda("--com", "e.txt", "atalho").returncode == 0 and os.path.islink("atalho")
             and le("s.lzw") == comprime_ref(b"ABABABA"), "saída por link simbólico")
    os.link("s.lzw", "outro_nome")
    roda("--desc", "atalho", "d.txt")
    roda("--desc", "atalho", "d.txt")  # segunda vez: a saída já existe
    verifica(le("d.txt") == b"ABABABA", "descompressão sobre saída existente")
    grava("e2.txt", b"outro")
    roda("--com", "e2.txt", "s.lzw")
    verifica(le("outro_nome") == comprime_ref(b"outro"), "hard link da saída mantido")
    with open("/dev/full", "wb") as cheio:
        r = subprocess.run([FERRAMENTA, "--debug", "--com", "e.txt", "x.lzw"], stdout=cheio,
                           stderr=subprocess.PIPE, timeout=LIMITE_S)
    verifica(r.returncode != 0 and r.stderr, "falha ao imprimir o rastro é informada")
    verifica(roda("--com", "e.txt", "/dev/full").returncode != 0, "disco cheio")
    verifica(roda("--com", "e.txt", "/dev/null").returncode == 0, "saída em /dev/null")


def testa_debug(rng):
    grava("e.txt", b"ABABABA")
    c = roda("--debug", "--com", "e.txt", "c.lzw")
    d = roda("--debug", "--desc", "c.lzw", "d.txt")
    verifica(c.returncode == 0 and d.returncode == 0 and not c.stderr + d.stderr, "debug: retorno")
    linhas_c = [l.split() for l in c.stdout.decode().splitlines()]
    linhas_d = [l.split() for l in d.stdout.decode().splitlines()]
    for passo in (["1", "9", '"A"', "65", "258", "=", "(65,", "'B')", '"AB"'],
                  ["2", "9", '"B"', "66", "259", "=", "(66,", "'A')", '"BA"'],
                  ["3", "9", '"AB"', "258", "260", "=", "(258,", "'A')", '"ABA"'],
                  ["4", "9", '"ABA"', "260", "-"]):
        verifica(passo in linhas_c, "debug da compressão: %s" % passo)
    for passo in (["1", "9", "65", '"A"', "-"],
                  ["2", "9", "66", '"B"', "258", "=", "(65,", "'B')", '"AB"'],
                  ["3", "9", "258", '"AB"', "259", "=", "(66,", "'A')", '"BA"'],
                  ["4", "9", "260", '"ABA"', "260", "=", "(258,", "'A')", '"ABA"', "[KwKwK]"]):
        verifica(passo in linhas_d, "debug da descompressão: %s" % passo)

    grava("e.bin", b"A" * 1000)
    r = roda("--debug", "--com", "e.bin", "c.lzw")
    verifica(b'"' + b"A" * 40 + b'"' in r.stdout, "debug mostra a palavra inteira")

    dados = rng.randbytes(90000)  # passa por todas as larguras e por um reset
    grava("e.bin", dados)
    roda("--com", "e.bin", "normal.lzw")
    c = roda("--debug", "--com", "e.bin", "debug.lzw")
    d = roda("--debug", "--desc", "debug.lzw", "d.bin")
    verifica(le("normal.lzw") == le("debug.lzw"), "debug não altera o comprimido")
    verifica(le("d.bin") == dados, "debug não altera o restaurado")
    for rastro in (c.stdout, d.stdout):
        verifica(b"RESET do" in rastro and b"cheio (65536" in rastro and b"15 -> 16" in rastro and b"[EOF]" in rastro,
                 "debug registra largura, reset e EOF")


def testa_grandes(rng):
    mib20 = 20 * (1 << 20)
    base = texto(rng, 2000000)
    for nome, dados in {
        "aleatorio 20 MiB": rng.randbytes(mib20), "texto 20 MiB": texto(rng, mib20),
        "byte repetido 20 MiB": b"A" * mib20,
        "misto 20 MiB": (base + rng.randbytes(2000000)) * 5 + bytes(mib20 - 20000000),
    }.items():
        tc, td = ida_e_volta(nome, dados, referencia=False)
        print("  %-22s compressão %.2f s, descompressão %.2f s" % (nome, tc, td))


if __name__ == "__main__":
    RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    with tempfile.TemporaryDirectory() as pasta:
        os.chdir(pasta)
        testa_vetores_conhecidos()
        testa_casos_pequenos(random.Random(1))
        testa_transicoes(random.Random(2))
        testa_resets(random.Random(3))
        testa_larguras_maximas(random.Random(7))
        testa_malformados(random.Random(4))
        testa_cli()
        testa_debug(random.Random(5))
        if "--grandes" in sys.argv[1:]:
            testa_grandes(random.Random(6))
        os.chdir(RAIZ)
    print("%d verificações, %d falhas" % (total, falhas))
    sys.exit(falhas != 0)
