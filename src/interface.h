#ifndef INTERFACE_H
#define INTERFACE_H

#include <raylib.h>
#include "jogo.h"

typedef struct {
    Font fonte;
    Texture2D formas[TOTAL_CAMINHOS], especiais[12];
    Texture2D fases[TOTAL_NIVEIS];
    Texture2D background, clareira, lanceiro, xama;
    RenderTexture2D mundo;
    Texture2D herois[NUM_CLASSES];
    Texture2D inimigo;
    Texture2D chefe;
    Texture2D coracao;
    Texture2D cartas[NUM_CARTAS];
} Sprites;


#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720

/* Recebe o endereço do jogo e inicializa a interface, criando a janela e preparando a seleção */
int interface_inicializar(Jogo *jogo); 
void interface_finalizar(Jogo *jogo);
void loop_jogo(Jogo *jogo,bool teste);

#endif