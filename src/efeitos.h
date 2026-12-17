#ifndef EFEITOS_H
#define EFEITOS_H
#include "batalha.h"
#include "carta.h"

// A interface só lê os eventos. A lógica não depende da raylib.
typedef struct {
    Personagem *alvo;
    int valor; // positivo para cura, negativo para dano
    int cor;   // Condicao ou uma das categorias abaixo
} Evento;
enum { NORMAL = TOTAL_EFEITOS, BONUS, QUEBROU, BLOQUEADO };
typedef struct {
    Personagem *ator;
    Habilidade habilidade;
    Evento eventos[12];
    int quantidade;
    const char *nome_inimigo; // ação realizada, distinta da intenção do próximo turno
} Acao;

void aplicar_habilidade(Batalha *b, Acao *a, Carta carta, Personagem *alvo);
void agir_inimigo(Acao *a, Personagem *vitima, int dano, int chefe);
void preparar_inimigo(Personagem *p, TipoInimigo especie);
void executar_plano(Acao *a, Batalha *b, Personagem *vitima, int dano_base);
#endif
