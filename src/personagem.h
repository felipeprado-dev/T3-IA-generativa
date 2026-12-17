
#ifndef personagem_h
#define personagem_h

typedef enum { GUERREIRO, ARQUEIRO, MAGO, NUM_CLASSES, SEM_CLASSE } ClasseHeroi;
typedef enum { ERRANTE, LANCEIRO, XAMA, OGRO } TipoInimigo;

typedef enum {
    GELO, IMUNE, FOGO, VENENO, SANGUE, VULNERAVEL,
    FRAQUEZA, MARCA, CARGA, ESCUDO, INSTINTO, TOTAL_EFEITOS
} Condicao;

typedef enum Caminho {
    BASE, BERSERKER, TEMPLARIO, ASSASSINO, SNIPER, AJUDANTE, VAMPIRA, TOTAL_CAMINHOS
} Caminho;

typedef struct Personagem {
    Caminho caminho;
    TipoInimigo especie;
    int passo;
    const char *intencao;
    int alvo_previsto;
    int dano_previsto;
    int area_prevista;
    int dano_base;
    int status[TOTAL_EFEITOS]; // turnos, cargas ou pontos de escudo
    ClasseHeroi classe;
    char nome[50];
    int vida;
    int vida_max;
    int vivo;
    int iniciativa;
    char jogavel;
    int numero_baralho;
} Personagem;

//funções
Personagem criar_personagem(const char* nome, int vida, int vida_max, int iniciativa, int jogavel, int numero_baralho);
void tomar_dano(Personagem* personagem, int dano, int vivo);
void curar(Personagem* personagem, int cura, int vivo, int vida_max);

#endif
