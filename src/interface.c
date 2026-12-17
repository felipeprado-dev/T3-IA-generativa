#include "interface.h"
#include <raylib.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

static Sprites sprites;

/* As folhas agrupam artes. O recorte acontece uma vez ao abrir a janela. */
static Texture2D recorte(Image folha, Rectangle area, bool espelhar) {
    Image parte = ImageFromImage(folha, area);
    if (espelhar) ImageFlipHorizontal(&parte);
    Texture2D textura = LoadTextureFromImage(parte);
    UnloadImage(parte);
    return textura;
}

static bool carregar_sprites(void) {
    Image atores = LoadImage("assets/medieval/atores.png");
    Image cartas = LoadImage("assets/medieval/cartas.png");
    sprites.background = LoadTexture("assets/medieval/fundo.png");
    if (!atores.data || !cartas.data || !sprites.background.id) {
        if (atores.data) UnloadImage(atores);
        if (cartas.data) UnloadImage(cartas);
        if (sprites.background.id) UnloadTexture(sprites.background);
        return false;
    }
    sprites.herois[GUERREIRO] = recorte(atores,(Rectangle){88,33,414,414},false);
    sprites.herois[ARQUEIRO] = recorte(atores,(Rectangle){565,56,392,392},false);
    sprites.herois[MAGO] = recorte(atores,(Rectangle){1089,49,400,400},false);
    sprites.inimigo = recorte(atores,(Rectangle){44,575,400,400},true);
    sprites.chefe = recorte(atores,(Rectangle){540,536,452,452},true);
    sprites.coracao = recorte(atores,(Rectangle){1128,614,304,300},false);
    UnloadImage(atores);
    const int y[] = {0,323,630,971};
    for (int i=0; i<NUM_CARTAS; i++) {
        int linha=i/POR_CLASSE, col=i%POR_CLASSE;
        Rectangle area={col*cartas.width/5+4,y[linha]+4,cartas.width/5-8,y[linha+1]-y[linha]-8};
        sprites.cartas[i]=recorte(cartas,area,false);
    }
    UnloadImage(cartas);
    return true;
}

static void descarregar_sprites(void) {
    UnloadTexture(sprites.background);
    UnloadTexture(sprites.coracao);
    for (int i = 0; i < NUM_CLASSES; i++) {
        UnloadTexture(sprites.herois[i]);
    }
    UnloadTexture(sprites.inimigo);
    UnloadTexture(sprites.chefe);
    for (int i = 0; i < POR_CLASSE; i++) {
        UnloadTexture(sprites.cartas[i]);
    }
}

static void desenhar_textura_em(Texture2D tex, Rectangle destino, Color tint) {
    if (tex.id == 0) return;
    Rectangle origem = {0.0f, 0.0f, (float)tex.width, (float)tex.height};
    DrawTexturePro(tex, origem, destino, (Vector2){0.0f, 0.0f}, 0.0f, tint);
}

int interface_inicializar(Jogo *jogo){
    if (!jogo) return 0;
    srand((unsigned)time(NULL));
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Manjuba | T3");
    if (!IsWindowReady()) return 0;
    SetTargetFPS(60);
    if (!carregar_sprites()) { CloseWindow(); return 0; }
    return 1;
}

void interface_finalizar(Jogo *jogo){
    descarregar_sprites();
    jogo_finalizar(jogo);
    CloseWindow();
    return;
}

static const char *classes[] = {"Guerreiro", "Arqueiro", "Mago"};
static const Color cores[] = {{222,161,111,255},{141,195,151,255},{194,160,216,255}};
static const Color noite = {24,27,38,244}, ouro = {238,204,144,255};

static void centro(const char *texto, int x, int y, int tamanho, Color cor) {
    DrawText(texto, x - MeasureText(texto,tamanho)/2, y, tamanho, cor);
}

static const Color bronze = {153,119,78,255};

static void moldura(Rectangle r, Color fundo, Color borda) {
    DrawRectangleRec(r,fundo);
    DrawRectangleLinesEx(r,3,(Color){15,14,21,255});
    DrawRectangleLinesEx((Rectangle){r.x+3,r.y+3,r.width-6,r.height-6},2,borda);
    for(int i=0;i<4;i++) {
        int x=r.x+((i&1)?r.width-5:4), y=r.y+((i&2)?r.height-5:4);
        DrawRectangle(x-4,y-4,9,9,bronze);
        DrawRectangle(x-2,y-2,5,5,ouro);
    }
}

static void desenhar_personagem(const Personagem* p, Texture2D sprite, int x, int y, int tam, int vez, bool aliado) {
    int px = aliado ? x-188 : x+tam+4, py = y+tam/2-36;
    DrawEllipse(x+tam/2,y+tam-6,tam*0.40f,8,(Color){9,12,18,125});
    desenhar_textura_em(sprite,(Rectangle){x,y,tam,tam},p->vivo ? WHITE : DARKGRAY);
    moldura((Rectangle){px,py,184,73},noite,vez ? ouro : bronze);
    int size=18;
    while(size>10 && MeasureText(p->nome,size)>158) size--;
    centro(p->nome,px+92,py+11,size,vez ? ouro : RAYWHITE);
    DrawRectangle(px+34,py+36,138,22,bronze);
    DrawRectangle(px+36,py+38,134,18,(Color){50,31,38,255});
    int vida = p->vida_max>0 && p->vida>0 ? 134*p->vida/p->vida_max : 0;
    DrawRectangle(px+36,py+38,vida,18,(Color){154,52,56,255});
    DrawRectangle(px+36,py+38,vida,3,(Color){217,98,82,255});
    desenhar_textura_em(sprites.coracao,(Rectangle){px+7,py+30,34,34},WHITE);
    centro(TextFormat("%d / %d",p->vida,p->vida_max),px+103,py+40,14,WHITE);
    if (vez) {
        centro("V E Z",px+92,py-20,16,ouro);
        DrawRectangle(px+56,py+69,72,4,ouro);
    }
}

static bool clique(Rectangle r) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(),r);
}

static void seta(int x, int y, int sentido) {
    Rectangle r = {x-25,y-33,50,66};
    bool sobre = CheckCollisionPointRec(GetMousePosition(),r);
    moldura(r,sobre ? ouro : noite,bronze);
    Vector2 meio = {x+5*sentido,y};
    DrawLineEx((Vector2){x-5*sentido,y-11},meio,4,sobre ? noite : WHITE);
    DrawLineEx(meio,(Vector2){x-5*sentido,y+11},4,sobre ? noite : WHITE);

}

/* GetCharPressed entrega um caractere por vez. UTF-8 pode ocupar vários bytes. */
static void editar_nome(char *nome) {
    int n = strlen(nome);
    if (n && (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))) {
        do { n--; } while (n && (nome[n] & 0xc0) == 0x80);
        nome[n] = 0;
    }
    for (int cp = GetCharPressed(); cp; cp = GetCharPressed()) {
        if (cp < 32 || cp > 255 || (cp >= 127 && cp < 161)) continue;
        if (cp == ' ' && (!n || nome[n-1] == ' ')) continue;
        if (GetCodepointCount(nome) >= LIMITE_NOME) continue;
        int bytes;
        const char *letra = CodepointToUTF8(cp,&bytes);
        memcpy(nome+n,letra,bytes);
        n += bytes;
        nome[n] = 0;
    }
}

static bool selecionar(Equipe *e, int *foco, bool erro) {
    desenhar_textura_em(sprites.background,(Rectangle){0,0,1280,720},WHITE);
    DrawRectangle(0,0,1280,720,(Color){7,11,26,152});
    centro("M A N J U B A",640,30,19,ouro);
    centro("Monte sua equipe",640,65,43,WHITE);
    centro("Use as setas para escolher as classes. Você pode repetir heróis.",640,122,19,LIGHTGRAY);
    if (IsKeyPressed(KEY_TAB)) *foco = (*foco+1)%MAX_JOGADORES;
    editar_nome(e->heroi[*foco].nome);
    for (int i=0; i<MAX_JOGADORES; i++) {
        Escolha *h = &e->heroi[i];
        int x = 248+i*392;
        Rectangle painel = {x-182,174,364,296}, campo = {x-182,485,364,62};
        if (clique(campo)) *foco = i;
        int delta = 0;
        if (*foco == i) delta = IsKeyPressed(KEY_RIGHT)-IsKeyPressed(KEY_LEFT);
        if (clique((Rectangle){x-169,266,50,66})) delta = -1;
        if (clique((Rectangle){x+119,266,50,66})) delta = 1;
        if (delta) {
            h->classe = (h->classe+NUM_CLASSES+delta)%NUM_CLASSES;
            *foco = i;
        }
        Color cor = cores[h->classe];
        moldura(painel,noite,*foco==i ? ouro : bronze);
        DrawRectangle(x-58,174,116,4,cor);
        centro(TextFormat("HERÓI  0%d",i+1),x,195,17,cor);
        DrawCircleV((Vector2){x,313},96,(Color){cor.r,cor.g,cor.b,30});
        DrawEllipse(x,391,75,9,(Color){0,0,0,120});
        desenhar_textura_em(sprites.herois[h->classe],(Rectangle){x-84,228,168,168},WHITE);
        seta(x-144,299,-1);
        seta(x+144,299,1);
        centro(classes[h->classe],x,415,29,WHITE);
        moldura(campo,noite,*foco==i ? ouro : bronze);
        int tam = 23;
        while (tam>12 && MeasureText(h->nome,tam)>320) tam--;
        if (*h->nome) centro(h->nome,x,516-tam/2,tam,WHITE);
        else centro("Digite o nome",x,506,20,(Color){160,169,190,255});
        if (*foco==i && GetTime()-(int)GetTime()<0.55)
            DrawRectangle(x+(*h->nome ? MeasureText(h->nome,tam)/2+3 : -89),504,2,24,ouro);
    }
    bool ok = equipe_valida(e);
    centro(erro ? "Falha ao iniciar. Tente novamente." : "Tab muda o campo   /   Até 12 caracteres por nome",640,568,17,erro ? RED : LIGHTGRAY);
    Rectangle iniciar = {470,610,340,65};
    moldura(iniciar,!ok ? noite : CheckCollisionPointRec(GetMousePosition(),iniciar) ? RAYWHITE : ouro,bronze);
    centro(ok ? "Iniciar partida" : "Preencha os três nomes",640,631,22,ok ? noite : LIGHTGRAY);
    if (ok && (clique(iniciar) || IsKeyPressed(KEY_ENTER))) {
        for (int i=0;i<MAX_JOGADORES;i++) {
            char *nome = e->heroi[i].nome;
            int n = strlen(nome);
            if (n && nome[n-1]==' ') nome[n-1]=0;
        }
        return true;
    }
    return false;
}

static void desenhar_cartas(Jogo *jogo){
    int largc = 148;
    int altc = 184;
    int espaco = 28;
    int total_larg = CARTAS_MAO * largc + (CARTAS_MAO - 1) * espaco;
    int xc = (WINDOW_WIDTH - total_larg) / 2;
    int yc = WINDOW_HEIGHT - altc - 16;

    int cartas_ids[CARTAS_MAO];
    int qtd = jogo_obter_mao_atual(jogo, cartas_ids);
    Vector2 mouse = GetMousePosition();

    for(int i = 0; i < qtd; i++){
        int id = cartas_ids[i];
        Carta c = jogo_obter_carta(jogo, id);
        int x = xc + i * (largc + espaco);
        Rectangle carta = (Rectangle){(float)x, (float)yc, (float)largc, (float)altc};
        bool em_cima = CheckCollisionPointRec(mouse, carta);

        if (em_cima) {
            carta.y -= 10.0f;
        }

        int meio=x+largc/2;
        moldura(carta,noite,em_cima ? ouro : bronze);
        desenhar_textura_em(sprites.cartas[id],(Rectangle){x+18,carta.y+9,112,112},WHITE);
        int tam=18;
        while(tam>11 && MeasureText(c.nome,tam)>132) tam--;
        centro(c.nome,meio,carta.y+129,tam,ouro);
        const char *tipo = c.tipo=='C' ? "Cura +" : c.area ? "�rea " : "Dano ";
        centro(TextFormat("%s%d",tipo,c.efeito),meio,carta.y+154,16,c.tipo=='C' ? cores[ARQUEIRO] : RAYWHITE);
        if (em_cima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            jogo_usar_carta(jogo,i+1);
            break;
        }
    }
}

static void desenhar_arena(Jogo* jogo) {
    Personagem* atual = jogo_personagem_atual(jogo);
    int eh_chefe = jogo_eh_chefe(jogo);

    desenhar_textura_em(sprites.background, (Rectangle){0.0f, 0.0f, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT}, WHITE);

    DrawRectangle(0,0,1280,720,(Color){11,15,27,50});
    moldura((Rectangle){457,16,366,74},noite,bronze);
    centro(TextFormat("COMBATE   %d / %d",jogo_obter_combate_atual(jogo),NUM_COMBATES),640,28,17,ouro);
    if (atual) centro(TextFormat("Vez de %s",atual->nome),640,54,20,WHITE);

    /* Aliados na esquerda */
    int qtd_jogadores = jogo_obter_quantidade_jogadores(jogo);
    for (int i = 0; i < qtd_jogadores; i++) {
        const Personagem* p = jogo_obter_jogador(jogo, i);
        desenhar_personagem(p, sprites.herois[p->classe], 233, 113 + i * 163, 154, (p == atual), true);
    }

    /* Inimigos na direita */
    int qtd_inimigos = jogo_obter_quantidade_inimigos(jogo);
    for (int i = 0; i < qtd_inimigos; i++) {
        const Personagem* p = jogo_obter_inimigo(jogo, i);
        if (eh_chefe) {
            desenhar_personagem(p, sprites.chefe, 772, 167, 270, (p == atual), false);
        } else {
            desenhar_personagem(p, sprites.inimigo, 895, 113 + i * 163, 154, (p == atual), false);
        }
    }

    desenhar_cartas(jogo);
}


void loop_jogo(Jogo *jogo){
    Equipe equipe = {{{GUERREIRO,""},{ARQUEIRO,""},{MAGO,""}}};
    int foco = 0;
    bool criando = true, erro = false;
    float timer = 0;
    Color background = (Color){18, 20, 26, 255};
    while (!WindowShouldClose()){
        BeginDrawing();

        ClearBackground(background);
        
        if (criando) {
            if (selecionar(&equipe,&foco,erro)) {
                erro = !jogo_inicializar(jogo,&equipe);
                criando = erro;
                timer = 0;
            }
            EndDrawing();
            continue;
        }
        EstadoJogo estado = jogo_obter_estado(jogo);

        if(estado == JOGO_EM_ANDAMENTO){
            if(!jogo_eh_turno_jogador(jogo)){
                if (timer >= 0.8f){
                    jogo_executar_turno_inimigo(jogo);
                    timer = 0;
                }
                timer += GetFrameTime();
            } else {
                timer = 0;
            }
            desenhar_arena(jogo);
        }

        else {
            bool proximo = estado == JOGO_VITORIA_COMBATE;
            desenhar_textura_em(sprites.background,(Rectangle){0,0,1280,720},WHITE);
            DrawRectangle(0,0,1280,720,(Color){10,13,22,148});
            moldura((Rectangle){310,245,660,215},noite,ouro);
            centro(estado==JOGO_DERROTA ? "Derrota" : proximo ? "Combate vencido!" : "Vitória!",640,289,46,ouro);
            centro(proximo ? "Clique para avançar" : "Clique para voltar à seleção",640,380,23,WHITE);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (proximo) jogo_proximo_combate(jogo);
                else {
                    jogo_finalizar(jogo);
                    criando = true;
                }
            }
        }
        EndDrawing();
    }
}


