#ifndef ESTATISTICAS_H
#define ESTATISTICAS_H

#include "batalha.h"

/* Contagem da campanha. Só lógica: a interface apenas lê. */
typedef struct {
    int fases;                        // combates vencidos na campanha
    int turnos;                       // jogadas dos heróis (carta ou rotação)
    int dano_total;                   // vida perdida pelos inimigos, inclusive veneno e fogo
    int cura_total;                   // vida recuperada pelos heróis em combate
    int dano_heroi[MAX_JOGADORES];    // dano causado durante a jogada de cada herói
} Estatisticas;

/* Vida de todos antes de uma ação, para comparar depois. */
typedef struct {
    int jogadores[MAX_JOGADORES];
    int inimigos[MAX_INIMIGOS];
} FotoVidas;

void estatisticas_zerar(Estatisticas *e);
FotoVidas estatisticas_foto(const Batalha *b);

/* heroi: índice do herói que agiu, ou -1 quando foi um inimigo. */
void estatisticas_registrar(Estatisticas *e, FotoVidas antes, const Batalha *b, int heroi);

/* Índice do herói com mais dano, ou -1 se ninguém causou dano. Empate fica com o primeiro. */
int estatisticas_melhor_heroi(const Estatisticas *e);

#endif
