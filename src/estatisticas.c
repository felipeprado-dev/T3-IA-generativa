#include "estatisticas.h"
#include <string.h>

void estatisticas_zerar(Estatisticas *e) {
    if (e) memset(e, 0, sizeof *e);
}

FotoVidas estatisticas_foto(const Batalha *b) {
    FotoVidas f = {{0}, {0}};
    if (!b) return f;
    for (int i = 0; i < MAX_JOGADORES; i++) f.jogadores[i] = b->jogadores[i].vida;
    for (int i = 0; i < MAX_INIMIGOS; i++) f.inimigos[i] = b->inimigos[i].vida;
    return f;
}

void estatisticas_registrar(Estatisticas *e, FotoVidas antes, const Batalha *b, int heroi) {
    if (!e || !b) return;
    int dano = 0;
    for (int i = 0; i < b->quantidade_inimigos && i < MAX_INIMIGOS; i++) {
        int perdeu = antes.inimigos[i] - b->inimigos[i].vida;
        if (perdeu > 0) dano += perdeu;
    }
    for (int i = 0; i < b->quantidade_jogadores && i < MAX_JOGADORES; i++) {
        int ganhou = b->jogadores[i].vida - antes.jogadores[i];
        if (ganhou > 0) e->cura_total += ganhou;
    }
    e->dano_total += dano;
    if (heroi >= 0 && heroi < MAX_JOGADORES) {
        e->turnos++;
        e->dano_heroi[heroi] += dano;
    }
}

int estatisticas_melhor_heroi(const Estatisticas *e) {
    if (!e) return -1;
    int melhor = -1;
    for (int i = 0; i < MAX_JOGADORES; i++)
        if (e->dano_heroi[i] > 0 && (melhor < 0 || e->dano_heroi[i] > e->dano_heroi[melhor]))
            melhor = i;
    return melhor;
}
