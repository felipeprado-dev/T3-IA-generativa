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

#define TETO_VENENO     5
#define TETO_FOGO       4
#define TETO_SANGUE     4
#define TETO_VULNERAVEL 4
#define TETO_FRAQUEZA   3
#define TETO_MARCA      2
#define TETO_CARGA      2
#define TETO_ESCUDO     12
#define TETO_INSTINTO   10

void aplicar_habilidade(Batalha *b, Acao *a, Carta carta, Personagem *alvo);
void agir_inimigo(Acao *a, Personagem *vitima, int dano, int chefe);
void preparar_inimigo(Personagem *p, TipoInimigo especie);
void atualizar_intencao(Personagem *p, const Batalha *b, int dano_base);
void executar_plano(Acao *a, Batalha *b, Personagem *vitima, int dano_base);
#endif
