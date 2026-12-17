#include "nivel.h"

const Nivel niveis[TOTAL_NIVEIS] = {
    [CLAREIRA] = {"Clareira", 2, {ERRANTE, LANCEIRO}, {27, 30}, 8, 1},
    [FLORESTA] = {"Floresta Sombria", 3, {ERRANTE, XAMA, ERRANTE}, {24, 32, 24}, 8, 2},
    [RUINAS] = {"Ruínas do Castelo", 2, {LANCEIRO, LANCEIRO}, {41, 42}, 10, 2},
    [ACAMPAMENTO] = {.nome="Acampamento"},
    [PANTANO] = {"Pântano", 3, {XAMA, ERRANTE, XAMA}, {34, 30, 34}, 11, 3},
    [TORRE] = {"Torre dos Magos", 2, {XAMA, XAMA}, {48, 52}, 15, 3},
    [NIVEL_FORTALEZA] = {"Fortaleza", 2, {LANCEIRO, XAMA}, {64, 45}, 14, 4},
    [TRONO] = {"Salão do Trono", 1, {OGRO}, {150}, 19, 5}
};

// O mesmo grafo de rotas alimenta o mapa e valida as transições.
int nivel_disponivel(NivelId origem, NivelId destino) {
    static const unsigned char rotas[TOTAL_NIVEIS+1][TOTAL_NIVEIS] = {
        [TOTAL_NIVEIS] = {[CLAREIRA]=1},
        [CLAREIRA] = {[FLORESTA]=1, [RUINAS]=1},
        [FLORESTA] = {[ACAMPAMENTO]=1},
        [RUINAS] = {[ACAMPAMENTO]=1},
        [ACAMPAMENTO] = {[PANTANO]=1, [TORRE]=1},
        [PANTANO] = {[NIVEL_FORTALEZA]=1},
        [TORRE] = {[NIVEL_FORTALEZA]=1},
        [NIVEL_FORTALEZA] = {[TRONO]=1}
    };
    return (unsigned)origem<=TOTAL_NIVEIS && (unsigned)destino<TOTAL_NIVEIS &&
           rotas[origem][destino];
}
