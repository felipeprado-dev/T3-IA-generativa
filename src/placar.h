#ifndef PLACAR_H
#define PLACAR_H

#include "recorde.h"
#include <stddef.h>

#define PLACAR_ARQUIVO "placar.txt"
#define PLACAR_TAM_EQUIPE 64

typedef enum {
    MODO_CLASSICO = 0,
    MODO_SERENO = 1,
    TOTAL_MODOS = 2
} ModoJogo;

#define PLACAR_EMPATE    (-1)
#define PLACAR_SEM_DUELO (-2)

typedef struct {
    int total;
    int progresso;      // fases vencidas + bônus de campanha completa
    int estilo;         // Clássico: rapidez | Sereno: cuidado (cura em combate, sem punir turnos)
    int sobreviventes;  // heróis que terminaram de pé
} DetalhePontos;

typedef struct {
    int pontos;
    int fases;
    int turnos;
    int sobreviventes;
    int cura_total;
    int dano_total;
    char equipe[PLACAR_TAM_EQUIPE];
} RegistroModo;

/* Placar comparativo entre o Modo Clássico e o Modo Sereno. */
typedef struct {
    RegistroModo melhor[TOTAL_MODOS];
    int partidas[TOTAL_MODOS];
} Placar;

const char *placar_nome_modo(ModoJogo modo);
const char *placar_foco_modo(ModoJogo modo);

/* Calcula a pontuação usando métricas adaptadas ao ritmo de cada modo. */
DetalhePontos placar_detalhar_pontos(ModoJogo modo, int fases, int turnos, int sobreviventes, int cura_total);
int placar_calcular_pontos(ModoJogo modo, int fases, int turnos, int sobreviventes, int cura_total);

RegistroModo placar_criar_registro(ModoJogo modo, int fases, int turnos, int sobreviventes,
                                   int cura_total, int dano_total, const char *equipe);

/* 1 se novo supera atual dentro do mesmo modo. */
int placar_supera(RegistroModo novo, RegistroModo atual);

void placar_zerar(Placar *p);
int placar_carregar(const char *caminho, Placar *p);
int placar_salvar(const char *caminho, const Placar *p);

/* Carrega, atualiza partidas e grava o melhor do modo se superar.
   Retorna 1 se bateu o recorde daquele modo, 0 caso contrário. */
int placar_registrar(const char *caminho, ModoJogo modo, RegistroModo novo, Placar *atualizado);

/* Retorna MODO_CLASSICO, MODO_SERENO, PLACAR_EMPATE ou PLACAR_SEM_DUELO. */
int placar_lider(const Placar *p, int *diferenca);

/* Mensagens prontas para tela e narração. */
void placar_resumo_duelo(const Placar *p, char *buf, size_t tam);
void placar_comparar_partida(const Placar *p, ModoJogo modo_jogado, int pontos_partida, char *buf, size_t tam);

#endif
