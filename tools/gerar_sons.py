"""Gera os sons 8-bit do Manjuba em assets/sons (python3 tools/gerar_sons.py)."""
import math
import os
import random
import struct
import wave

TAXA = 22050
PASTA = os.path.join(os.path.dirname(__file__), "..", "assets", "sons")


def quadrada(freq, t, duty=0.5):
    return 1.0 if (freq * t) % 1.0 < duty else -1.0


def triangulo(freq, t):
    f = (freq * t) % 1.0
    return 4 * f - 1 if f < 0.5 else 3 - 4 * f


def envelope(i, n, ataque=0.01, queda=1.0):
    t = i / TAXA
    a = min(1.0, t / ataque) if ataque > 0 else 1.0
    return a * (1.0 - i / n) ** queda


def salvar(nome, amostras):
    os.makedirs(PASTA, exist_ok=True)
    with wave.open(os.path.join(PASTA, nome), "w") as w:
        w.setparams((1, 2, TAXA, 0, "NONE", ""))
        w.writeframes(b"".join(struct.pack("<h", int(max(-1, min(1, s)) * 26000)) for s in amostras))


def carta():
    # ruido filtrado subindo: papel deslizando
    n = int(0.16 * TAXA)
    random.seed(1)
    saida, ant = [], 0.0
    for i in range(n):
        corte = 0.08 + 0.5 * i / n
        ant += corte * (random.uniform(-1, 1) - ant)
        saida.append(ant * envelope(i, n, 0.005, 1.5) * 1.6)
    return saida


def dano():
    # queda de frequencia + ruido: impacto
    n = int(0.28 * TAXA)
    random.seed(2)
    saida = []
    for i in range(n):
        t = i / TAXA
        f = 220 * (1 - 0.75 * i / n)
        s = 0.6 * quadrada(f, t, 0.3) + 0.5 * random.uniform(-1, 1) * (1 - i / n) ** 3
        saida.append(s * envelope(i, n, 0.002, 2.0) * 0.8)
    return saida


def cura():
    # arpejo subindo com brilho
    notas = [523.25, 659.25, 783.99, 1046.5]
    saida = []
    for k, f in enumerate(notas):
        n = int(0.09 * TAXA) if k < 3 else int(0.35 * TAXA)
        for i in range(n):
            t = i / TAXA
            vib = 1 + 0.01 * math.sin(2 * math.pi * 7 * t)
            s = 0.6 * triangulo(f * vib, t) + 0.25 * quadrada(f * 2, t, 0.125)
            saida.append(s * envelope(i, n, 0.004, 1.2) * 0.6)
    return saida


def vitoria():
    # fanfarra curta
    melodia = [(523.25, 0.12), (523.25, 0.12), (523.25, 0.12), (659.25, 0.36),
               (587.33, 0.12), (659.25, 0.12), (783.99, 0.7)]
    saida = []
    for f, d in melodia:
        n = int(d * TAXA)
        for i in range(n):
            t = i / TAXA
            s = 0.5 * quadrada(f, t, 0.25) + 0.35 * triangulo(f / 2, t)
            saida.append(s * envelope(i, n, 0.005, 0.6) * 0.55)
    return saida


def musica():
    # loop medieval em la menor: melodia (quadrada) + baixo (triangulo), 120 bpm
    batida = 0.25
    acordes = [("A", 220.0), ("F", 174.61), ("C", 261.63), ("G", 196.0)] * 2
    escala = {"A": [440, 523.25, 659.25, 523.25], "F": [349.23, 440, 523.25, 440],
              "C": [523.25, 659.25, 783.99, 659.25], "G": [392, 493.88, 587.33, 493.88]}
    melodia = []
    for c, _ in acordes:
        e = escala[c]
        melodia += [e[0], e[1], e[2], e[1], e[3], e[2], e[1], 0]
    n_total = int(len(melodia) * batida * TAXA)
    saida = [0.0] * n_total
    n_nota = int(batida * TAXA)
    for k, f in enumerate(melodia):
        if not f:
            continue
        for i in range(n_nota):
            t = i / TAXA
            saida[k * n_nota + i] += 0.22 * quadrada(f, t, 0.25) * envelope(i, n_nota, 0.01, 0.8)
    n_acorde = 8 * n_nota
    for k, (_, f) in enumerate(acordes):
        for i in range(n_acorde):
            t = i / TAXA
            pulso = 1.0 if (i // n_nota) % 2 == 0 else 0.7
            saida[k * n_acorde + i] += 0.3 * triangulo(f / 2, t) * pulso
    return saida


if __name__ == "__main__":
    salvar("carta.wav", carta())
    salvar("dano.wav", dano())
    salvar("cura.wav", cura())
    salvar("vitoria.wav", vitoria())
    salvar("musica.wav", musica())
    print("sons gerados em", os.path.abspath(PASTA))
