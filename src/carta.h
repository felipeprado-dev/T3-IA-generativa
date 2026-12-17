#ifndef CARTA
#define CARTA

typedef enum {
    ESPADADA, QUEBRA, TERREMOTO, INVESTIDA, FORTALEZA,
    FLECHADA, VENENOSA, MARCAR, CHUVA, INSTINTO_SELVAGEM,
    PRISAO, BOLA_FOGO, RELAMPAGO, NEVASCA, LUZ, SOCO
} Habilidade;

typedef struct{
    Habilidade habilidade;
    char nome[48];
    char descricao[200];
    char tipo; // A = Ataque, C = cura
    int area;
    int efeito;
} Carta;

Carta criar_carta(const char* nome, const char* descricao, char tipo, int area, int efeito);

void print_carta(Carta carta);

#endif
