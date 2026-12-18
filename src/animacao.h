#ifndef ANIMACAO_H
#define ANIMACAO_H
#include "jogo.h"
#include <raylib.h>
#define DURACAO 1.08f
Rectangle retrato(const Jogo *j, const Personagem *p);
void mostrar_condicoes(const Personagem *p, Rectangle r, int x, int y, float vida, float gelo, bool mundo);
void animar(const Jogo *j, float t, bool mundo);
void icone_efeito(int tipo,int x,int y,int escala);
void definir_fonte_interface(Font fonte);
/* Acessibilidade: tamanho mínimo dos textos (0 = sem mínimo) e redução de efeitos de movimento. */
void definir_texto_minimo(int tamanho);
void definir_movimento_reduzido(bool reduzir);
/* Nome da condição (Gelo, Fogo...) para legendas e narração. */
const char *nome_condicao(int tipo);
int medir_texto_espacado(const char *texto, int tamanho, float espacamento);
int medir_texto(const char *texto, int tamanho);
void desenhar_texto_espacado(const char *texto, int x, int y, int tamanho, float espacamento, Color cor);
void desenhar_texto(const char *texto, int x, int y, int tamanho, Color cor);
#endif
