#ifndef NIVEL_H
#define NIVEL_H
#include "personagem.h"

typedef enum {
    CLAREIRA, FLORESTA, RUINAS, ACAMPAMENTO, PANTANO, TORRE,
    NIVEL_FORTALEZA, TRONO, TOTAL_NIVEIS
} NivelId;

typedef struct {
    const char *nome;
    int quantidade;
    TipoInimigo tipos[3];
    int vida[3];
    int dano;
    int etapa;
} Nivel;

#define COMBATES_CAMPANHA 5
#define CURA_ACAMPAMENTO 18
#define CURA_ACAMPAMENTO_SERENO 27
extern const Nivel niveis[TOTAL_NIVEIS];
// TOTAL_NIVEIS representa o ponto de partida, antes da Clareira.
int nivel_disponivel(NivelId origem, NivelId destino);
#endif
