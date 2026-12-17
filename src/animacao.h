#ifndef ANIMACAO_H
#define ANIMACAO_H
#include "jogo.h"
#include <raylib.h>
#define DURACAO 1.08f
Rectangle retrato(const Jogo *j, const Personagem *p);
void mostrar_condicoes(const Personagem *p, Rectangle r, int x, int y, float vida, float gelo, bool mundo);
void animar(const Jogo *j, float t, bool mundo);
void icone_efeito(int tipo,int x,int y,int escala);
#endif
