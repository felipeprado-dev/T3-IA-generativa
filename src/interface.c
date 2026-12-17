#include "interface.h"
#include "animacao.h"
#include "audio.h"
#include "recorde.h"
#include <math.h>
#include <raylib.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

static Sprites sprites;
static Recorde recorde;
static bool bateu_recorde = false;

/* As folhas agrupam artes. O recorte acontece uma vez ao abrir a janela. */
static Texture2D recorte(Image folha, Rectangle area, bool espelhar) {
    Image parte = ImageFromImage(folha, area);
    if (espelhar) ImageFlipHorizontal(&parte);
    // A arte da mão usa 56 pixels, ampliados sem interpolação.
    if (folha.width==1619 || folha.width==1254) ImageResizeNN(&parte,56,56);
    Texture2D textura = LoadTextureFromImage(parte);
    UnloadImage(parte);
    return textura;
}

static bool carregar_sprites(void) {
    Image atores = LoadImage("assets/medieval/atores.png");
    Image novas = LoadImage("assets/medieval/habilidades.png");
    Image cartas = LoadImage("assets/medieval/cartas.png");
    sprites.background = LoadTexture("assets/medieval/fundo.png");
    if (!novas.data || !atores.data || !cartas.data || !sprites.background.id) {
        if (novas.data) UnloadImage(novas);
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
        // Reaproveita o alvo, floco e raio da folha medieval.
        const int arte[]={0,1,2,3,4,5,7,6,8,9,12,11,10,13,14};
        int linha=arte[i]/POR_CLASSE, col=arte[i]%POR_CLASSE;
        Rectangle area={col*cartas.width/5+4,y[linha]+4,cartas.width/5-8,y[linha+1]-y[linha]-8};
        int k=i==QUEBRA?0:i==FORTALEZA?1:i==VENENOSA?2:i==NEVASCA?3:-1;
        if (k>=0) {
            int w=novas.width/2, h=novas.height/2;
            sprites.cartas[i]=recorte(novas,(Rectangle){(k%2)*w,(k/2)*h,w,h},false);
        } else sprites.cartas[i]=recorte(cartas,area,false);
    }
    UnloadImage(novas);
    UnloadImage(cartas);
    Image dupla=LoadImage("assets/medieval/inimigos.png");
    if (!dupla.data) return false;
    sprites.lanceiro=recorte(dupla,(Rectangle){85,115,686,668},false);
    sprites.xama=recorte(dupla,(Rectangle){962,115,666,668},false);
    UnloadImage(dupla);
    sprites.clareira=LoadTexture("assets/medieval/clareira.png");
    Image folha=LoadImage("assets/medieval/fases.png");
    if (!folha.data) return false;
    const NivelId ordem[]={FLORESTA,RUINAS,PANTANO,TORRE,NIVEL_FORTALEZA,TRONO};
    for(int i=0;i<6;i++) {
        int w=folha.width/2, h=folha.height/3;
        sprites.fases[ordem[i]]=recorte(folha,(Rectangle){(i%2)*w+3,(i/2)*h+3,w-6,h-6},false);
    }
    UnloadImage(folha);
    sprites.fases[CLAREIRA]=sprites.clareira;
    sprites.fases[ACAMPAMENTO]=LoadTexture("assets/medieval/acampamento.png");
    if (!sprites.fases[ACAMPAMENTO].id) return false;
    Image formas=LoadImage("assets/medieval/caminhos.png");
    Image especiais=LoadImage("assets/medieval/especiais.png");
    if(!formas.data || !especiais.data) return false;
    const Rectangle caixas[]={{61,14,440,440},{544,30,424,424},{1034,46,408,408},
                              {38,527,448,448},{534,531,444,444},{1037,557,416,416}};
    for(int i=0;i<6;i++) sprites.formas[i+1]=recorte(formas,caixas[i],false);
    for(int i=0;i<12;i++) {
        int w=especiais.width/4,h=especiais.height/3;
        Image parte=ImageFromImage(especiais,(Rectangle){(i%4)*w+4,(i/4)*h+4,w-8,h-8});
        ImageResizeNN(&parte,56,56);
        sprites.especiais[i]=LoadTextureFromImage(parte);
        UnloadImage(parte);
    }
    UnloadImage(especiais);
    UnloadImage(formas);
    sprites.mundo=LoadRenderTexture(320,180);
    SetTextureFilter(sprites.mundo.texture,TEXTURE_FILTER_POINT);
    int codepoints[227];
    int qtd_cp = 0;
    for (int cp = 32; cp <= 255; cp++) codepoints[qtd_cp++] = cp;
    codepoints[qtd_cp++] = 0x2013;
    codepoints[qtd_cp++] = 0x2014;
    codepoints[qtd_cp++] = 0x2022;
    sprites.fonte = LoadFontEx("assets/fontes/PixelatedEleganceRegular-ovawB.ttf", 80, codepoints, qtd_cp);
    if (sprites.fonte.texture.id) {
        SetTextureFilter(sprites.fonte.texture, TEXTURE_FILTER_POINT);
        definir_fonte_interface(sprites.fonte);
    }
    return sprites.clareira.id && sprites.mundo.id && sprites.fonte.texture.id;
}

static void descarregar_sprites(void) {
    definir_fonte_interface((Font){0});
    if (sprites.fonte.texture.id) UnloadFont(sprites.fonte);
    for(int i=1;i<TOTAL_CAMINHOS;i++) UnloadTexture(sprites.formas[i]);
    for(int i=0;i<12;i++) UnloadTexture(sprites.especiais[i]);
    UnloadRenderTexture(sprites.mundo);
    for(int n=0;n<TOTAL_NIVEIS;n++) UnloadTexture(sprites.fases[n]);
    UnloadTexture(sprites.lanceiro);
    UnloadTexture(sprites.xama);
    UnloadTexture(sprites.background);
    UnloadTexture(sprites.coracao);
    for (int i = 0; i < NUM_CLASSES; i++) {
        UnloadTexture(sprites.herois[i]);
    }
    UnloadTexture(sprites.inimigo);
    UnloadTexture(sprites.chefe);
    for (int i = 0; i < NUM_CARTAS; i++) {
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
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    if (!carregar_sprites()) { CloseWindow(); return 0; }
    audio_inicializar();
    recorde_carregar(RECORDE_ARQUIVO, &recorde);
    return 1;
}

void interface_finalizar(Jogo *jogo){
    descarregar_sprites();
    audio_finalizar();
    jogo_finalizar(jogo);
    CloseWindow();
    return;
}

static const char *classes[] = {"Guerreiro", "Caçador", "Mago"};
static const Color cores[] = {{222,161,111,255},{141,195,151,255},{194,160,216,255}};
static const Color noite = {24,27,38,244}, ouro = {238,204,144,255};

static void centro(const char *texto, int x, int y, int tamanho, Color cor) {
    desenhar_texto(texto, x - medir_texto(texto,tamanho)/2, y, tamanho, cor);
}

static void texto_curto(const char *s,int x,int y,int tamanho,int largura,Color cor) {
    while(tamanho>9 && medir_texto(s,tamanho)>largura) tamanho--;
    centro(s,x,y,tamanho,cor);
}

static void paragrafo_centro(const char *s,int x,int y,int tamanho,int largura,int entrelinha,Color cor) {
    if (!s || !*s) return;
    if (medir_texto(s,tamanho) <= largura) {
        centro(s,x,y+entrelinha/2,tamanho,cor);
        return;
    }
    char buf[256];
    snprintf(buf,sizeof buf,"%s",s);
    int n = (int)strlen(buf);
    for (int tam = tamanho; tam >= 11; tam--) {
        int melhor = -1, menor_max = 100000;
        for (int i = 1; i < n; i++) {
            if (buf[i] != ' ') continue;
            buf[i] = '\0';
            int w1 = medir_texto(buf, tam);
            int w2 = medir_texto(buf + i + 1, tam);
            buf[i] = ' ';
            int m = w1 > w2 ? w1 : w2;
            if (m <= largura && m < menor_max) {
                menor_max = m;
                melhor = i;
            }
        }
        if (melhor > 0) {
            buf[melhor] = '\0';
            centro(buf, x, y, tam, cor);
            centro(buf + melhor + 1, x, y + entrelinha, tam, cor);
            return;
        }
    }
    texto_curto(s, x, y + entrelinha / 2, 11, largura, cor);
}

static const Color bronze = {153,119,78,255};

static void moldura(Rectangle r, Color fundo, Color borda) {
    DrawRectangleRec(r,fundo);
    DrawRectangleLinesEx(r,3,(Color){15,14,21,255});
    DrawRectangleLinesEx((Rectangle){r.x+3,r.y+3,r.width-6,r.height-6},2,borda);
}

static bool interacao_bloqueada = false;

typedef struct {
    int selecionada;
    int alvo;       // alvo marcado pelo teclado, no lado da carta selecionada (-1 = nenhum)
    bool teclado;   // o destaque do teclado só aparece depois de usar uma tecla
    float restante;
} Painel;

static float progresso(const Painel *ui) {
    return 1.0f-ui->restante/DURACAO;
}

static bool mouse_sobre_personagem(const Jogo *j, const Personagem *p) {
    if (interacao_bloqueada || !p) return false;
    Rectangle r = retrato(j, p);
    int px = p->jogavel ? r.x - 188 : r.x + r.width + 4;
    Rectangle barra = {px, r.y + r.height / 2 - 36, 184, 73};
    Vector2 mouse = GetMousePosition();
    return CheckCollisionPointRec(mouse, r) || CheckCollisionPointRec(mouse, barra);
}

static bool alvo_valido_carta(Carta c, const Personagem *ator, const Personagem *p) {
    if (!p || !p->vivo) return false;
    if (c.tipo == 'C') {
        if (c.habilidade == LUZ || c.area) return p->jogavel != 0;
        return p == ator;
    }
    return !p->jogavel;
}

static void desenhar_personagem(const Jogo *j, const Personagem *p, Texture2D sprite,
                                 int vez, const Painel *ui, bool sobre, bool esmaecido, bool mundo) {
    Rectangle r=retrato(j,p);
    int x=r.x, y=r.y, tam=r.width;
    int px = p->jogavel ? x-188 : x+tam+4, py = y+tam/2-36;
    Rectangle barra = {px, py, 184, 73};
    float t=progresso(ui);
    float vidaExibida=p->vida;
    const Acao *a=&j->acao;
    if (ui->restante>0) {

        for (int k=0;k<a->quantidade;k++) {
            Evento e=a->eventos[k];
            if (e.alvo!=p) continue;
            if (e.cor!=BLOQUEADO && e.cor!=QUEBROU && !(e.cor==ESCUDO && a->habilidade!=FORTALEZA))
                vidaExibida-=e.valor*(1-fminf(1,fmaxf(0,(t-0.28f)*2.5f)));
            if (e.valor<0 && t>0.3f && t<0.53f) r.x+=(p->jogavel?-1:1)*9;
        }
        if (a->ator==p && (a->habilidade==INVESTIDA || a->habilidade==ESPADADA)) {
            float d=sinf(3.14159f*fminf(1,t*1.6f));
            r.x+=d*(a->habilidade==INVESTIDA ? 358 : 77);
            if (mundo && a->habilidade==INVESTIDA)
                for(int k=1;k<=3;k++) desenhar_textura_em(sprite,(Rectangle){r.x-26*k*d,y,tam,tam},Fade(WHITE,0.17f));
        }
    }
    if (mundo) {
        // A base dos pés acompanha o deslocamento e projeta sombra no gramado.
        int chao=r.y+tam-4;
        DrawEllipse(r.x+tam/2,chao,tam*0.40f,10,(Color){13,18,14,140});
        DrawEllipse(r.x+tam/2,chao-2,tam*0.30f,5,(Color){9,12,9,170});
        desenhar_textura_em(sprite,r,vidaExibida>0 ? WHITE : DARKGRAY);
        if (sobre) {
            Color principal = p->jogavel ? (Color){126,214,152,255} : (Color){218,58,64,255};
            Color nucleo = p->jogavel ? (Color){194,245,206,255} : (Color){255,118,118,255};
            Color ponta = p->jogavel ? (Color){82,158,108,225} : (Color){150,32,38,225};
            int cx = ((int)(r.x + tam * 0.5f) / 4) * 4;
            int fy = ((chao + 6) / 4) * 4;
            int hw = ((int)(tam * 0.30f) / 4) * 4;
            int hi = ((hw / 2) / 4) * 4;
            DrawRectangle(cx - hw + 4, fy + 4, 2 * hw - 8, 4, (Color){18, 8, 12, 175});
            DrawRectangle(cx - hw + 4, fy, 2 * hw - 8, 4, principal);
            DrawRectangle(cx - hi, fy, 2 * hi, 4, nucleo);
            DrawRectangle(cx - hw, fy - 4, 4, 4, ponta);
            DrawRectangle(cx + hw - 4, fy - 4, 4, 4, ponta);
        }
        float gelo=ui->restante>0 && a->habilidade==PRISAO && a->eventos[0].alvo==p ?
            fminf(1,fmaxf(0,(t-0.28f)*2.6f)) : 1;
        mostrar_condicoes(p,r,px,py+74,vidaExibida,gelo,true);
        return;
    }
    Color borda = sobre ? (p->jogavel ? (Color){126,214,152,255} : (Color){218,58,64,255}) :
                  (vez ? ouro : bronze);
    moldura(barra,noite,borda);
    int size=18;
    while(size>10 && medir_texto(p->nome,size)>158) size--;
    centro(p->nome,px+92,py+11,size,vez ? ouro : RAYWHITE);
    DrawRectangle(px+14,py+36,156,22,bronze);
    DrawRectangle(px+16,py+38,152,18,(Color){50,31,38,255});
    int vida = p->vida_max>0 && vidaExibida>0 ? 152*vidaExibida/p->vida_max : 0;
    DrawRectangle(px+16,py+38,vida,18,(Color){154,52,56,255});
    DrawRectangle(px+16,py+38,vida,3,(Color){217,98,82,255});
    centro(TextFormat("%d / %d",(int)roundf(vidaExibida),p->vida_max),px+92,py+40,14,WHITE);
    mostrar_condicoes(p,r,px,py+74,vidaExibida,0,false);
    if (p->jogavel && p->caminho!=BASE) {
        DrawRectangle(px,py-24,184,24,noite);
        centro(nome_caminho(p->caminho),px+92,py-20,16,ouro);
    }
    if (!p->jogavel && p->vivo && p->intencao) {
        Rectangle caixa_int = {px, py - 40, 184, 38};
        DrawRectangleRec(caixa_int, noite);
        DrawRectangleLinesEx(caixa_int, 1, bronze);
        Color cor_golpe = p->status[FRAQUEZA] ? (Color){201, 155, 255, 255} : ouro;
        texto_curto(TextFormat("%s  (%d)", p->intencao, p->dano_previsto), px + 92, py - 36, 15, 174, cor_golpe);
        if (p->area_prevista) {
            texto_curto("Alvo: Todos", px + 92, py - 19, 14, 174, (Color){236, 142, 118, 255});
        } else if (p->alvo_previsto >= 0 && p->alvo_previsto < j->batalha.quantidade_jogadores) {
            const Personagem *alvo_h = &j->batalha.jogadores[p->alvo_previsto];
            texto_curto(TextFormat("Alvo: %s", alvo_h->nome), px + 92, py - 19, 14, 174, cores[alvo_h->classe]);
        }
    }
    if (vez) {
        if (p->jogavel && !p->caminho) {
            DrawRectangle(px,py-24,184,24,noite);
            centro("V E Z",px+92,py-20,16,ouro);
        }
        DrawRectangle(px+56,py+69,72,4,ouro);
    }
    if (esmaecido) {
        Color veu = {6, 9, 18, 128};
        DrawRectangleRec(barra, veu);
        if (p->jogavel && (p->caminho != BASE || vez)) DrawRectangle(px, py - 24, 184, 24, veu);
        if (!p->jogavel && p->vivo && p->intencao) DrawRectangle(px, py - 40, 184, 38, veu);
        for (int k = 0, nb = 0; k < TOTAL_EFEITOS; k++) {
            if (p->status[k]) {
                DrawRectangle(px + 36 * (nb % 5), py + 74 + 24 * (nb / 5), 35, 23, veu);
                nb++;
            }
        }
    }
}

static bool clique(Rectangle r) {
    return !interacao_bloqueada && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(),r);
}

static void seta(int x, int y, int sentido) {
    Rectangle r = {x-25,y-33,50,66};
    bool sobre = !interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(),r);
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
    if (!interacao_bloqueada && IsKeyPressed(KEY_TAB)) *foco = (*foco+1)%MAX_JOGADORES;
    if (!interacao_bloqueada) editar_nome(e->heroi[*foco].nome);
    for (int i=0; i<MAX_JOGADORES; i++) {
        Escolha *h = &e->heroi[i];
        int x = 248+i*392;
        Rectangle painel = {x-182,174,364,296}, campo = {x-182,485,364,62};
        if (clique(campo)) *foco = i;
        int delta = 0;
        if (!interacao_bloqueada && *foco == i) delta = IsKeyPressed(KEY_RIGHT)-IsKeyPressed(KEY_LEFT);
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
        centro(classes[h->classe],x,403,25,WHITE);
        centro(TextFormat("%d PV",vida_classe[h->classe]),x,435,17,ouro);
        moldura(campo,noite,*foco==i ? ouro : bronze);
        int tam = 23;
        while (tam>12 && medir_texto(h->nome,tam)>320) tam--;
        if (*h->nome) centro(h->nome,x,516-tam/2,tam,WHITE);
        else centro("Digite o nome",x,506,20,(Color){160,169,190,255});
        if (*foco==i && GetTime()-(int)GetTime()<0.55) {
            int desloc = *h->nome ? medir_texto(h->nome,tam)/2+4 : -medir_texto("Digite o nome",20)/2-6;
            DrawRectangle(x+desloc,504,2,24,ouro);
        }
    }
    bool ok = equipe_valida(e);
    centro(erro ? "Falha ao iniciar. Tente novamente." : "Tab muda o campo   /   Até 12 caracteres por nome",640,568,17,erro ? RED : LIGHTGRAY);
    Rectangle iniciar = {460,610,360,65};
    moldura(iniciar,!ok ? noite : (!interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(),iniciar)) ? RAYWHITE : ouro,bronze);
    centro(ok ? "Iniciar partida" : "Preencha os três nomes",640,631,22,ok ? noite : LIGHTGRAY);
    if (!interacao_bloqueada && ok && (clique(iniciar) || IsKeyPressed(KEY_ENTER))) {
        for (int i=0;i<MAX_JOGADORES;i++) {
            char *nome = e->heroi[i].nome;
            int n = strlen(nome);
            if (n && nome[n-1]==' ') nome[n-1]=0;
        }
        return true;
    }
    return false;
}

static Rectangle area_carta(int i) {
    return (Rectangle){390+176*i,520,148,184};
}

typedef struct { int jogadores[MAX_JOGADORES]; int inimigos[MAX_INIMIGOS]; } Vidas;

static Vidas guardar_vidas(const Jogo *j) {
    Vidas v;
    for (int i = 0; i < MAX_JOGADORES; i++) v.jogadores[i] = j->batalha.jogadores[i].vida;
    for (int i = 0; i < MAX_INIMIGOS; i++) v.inimigos[i] = j->batalha.inimigos[i].vida;
    return v;
}

/* Compara a vida antes e depois da jogada para escolher o som. */
static void sons_da_jogada(const Jogo *j, Vidas antes) {
    Vidas depois = guardar_vidas(j);
    bool dano = false, cura = false;
    for (int i = 0; i < MAX_JOGADORES; i++) {
        if (depois.jogadores[i] < antes.jogadores[i]) dano = true;
        if (depois.jogadores[i] > antes.jogadores[i]) cura = true;
    }
    for (int i = 0; i < MAX_INIMIGOS; i++) {
        if (depois.inimigos[i] < antes.inimigos[i]) dano = true;
        if (depois.inimigos[i] > antes.inimigos[i]) cura = true;
    }
    if (dano) audio_tocar(SOM_DANO);
    if (cura) audio_tocar(SOM_CURA);
}

static const Personagem *alvo_do_lado(const Jogo *j, Carta c, int i) {
    return c.tipo == 'C' ? &j->batalha.jogadores[i] : &j->batalha.inimigos[i];
}

static int total_do_lado(const Jogo *j, Carta c) {
    return c.tipo == 'C' ? MAX_JOGADORES : j->batalha.quantidade_inimigos;
}

/* Próximo alvo válido a partir de 'de', andando 'passo' (+1 ou -1). Pula derrotados. */
static int proximo_alvo(const Jogo *j, Carta c, const Personagem *atual, int de, int passo) {
    int total = total_do_lado(j, c);
    if (total <= 0) return -1;
    int i = de;
    for (int k = 0; k < total; k++) {
        i = ((i + passo) % total + total) % total;
        if (alvo_valido_carta(c, atual, alvo_do_lado(j, c, i))) return i;
    }
    return -1;
}

static bool carta_selecionada(Jogo *j, const Painel *ui, Carta *c) {
    int ids[CARTAS_MAO];
    int n = jogo_obter_mao_atual(j, ids);
    Personagem *atual = jogo_personagem_atual(j);
    if (!atual || ui->selecionada < 1 || ui->selecionada > n) return false;
    *c = carta_do_heroi(j, atual, ids[ui->selecionada - 1]);
    return true;
}

/* Mesmo efeito do clique na carta: seleciona ou desmarca. */
static void alternar_carta(Jogo *j, Painel *ui, int pos) {
    ui->selecionada = ui->selecionada == pos ? 0 : pos;
    Carta c;
    if (!carta_selecionada(j, ui, &c)) { ui->alvo = -1; return; }
    Personagem *atual = jogo_personagem_atual(j);
    if (ui->alvo < 0 || ui->alvo >= total_do_lado(j, c) ||
        !alvo_valido_carta(c, atual, alvo_do_lado(j, c, ui->alvo)))
        ui->alvo = proximo_alvo(j, c, atual, -1, 1);
}

/* Mesmo efeito do clique no alvo: usa a carta selecionada no alvo i. */
static bool confirmar_alvo(Jogo *j, Painel *ui, int i) {
    Carta c;
    if (!carta_selecionada(j, ui, &c)) return false;
    if (!alvo_valido_carta(c, jogo_personagem_atual(j), alvo_do_lado(j, c, i))) return false;
    Vidas antes = guardar_vidas(j);
    if (!jogo_usar_no_alvo(j, ui->selecionada, i)) return false;
    audio_tocar(SOM_CARTA);
    sons_da_jogada(j, antes);
    ui->selecionada = 0;
    ui->restante = DURACAO;
    return true;
}

/* 1, 2, 3 escolhem a carta; repetir o número, Enter ou Espaço confirmam. Tab e setas trocam o alvo. */
static void entrada_teclado(Jogo *j, Painel *ui, int n) {
    const int numeros[CARTAS_MAO] = {KEY_ONE, KEY_TWO, KEY_THREE};
    for (int i = 0; i < n && i < CARTAS_MAO; i++) {
        if (!IsKeyPressed(numeros[i]) && !IsKeyPressed(KEY_KP_1 + i)) continue;
        ui->teclado = true;
        if (ui->selecionada == i + 1 && ui->alvo >= 0) confirmar_alvo(j, ui, ui->alvo);
        else alternar_carta(j, ui, i + 1);
        return;
    }
    Carta c;
    if (!carta_selecionada(j, ui, &c)) return;
    bool voltar = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_UP) ||
        (IsKeyPressed(KEY_TAB) && (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)));
    bool avancar = !voltar && (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_TAB));
    if (voltar || avancar) {
        ui->teclado = true;
        int novo = proximo_alvo(j, c, jogo_personagem_atual(j), ui->alvo, voltar ? -1 : 1);
        if (novo >= 0) ui->alvo = novo;
    } else if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE)) && ui->alvo >= 0) {
        confirmar_alvo(j, ui, ui->alvo);
    }
}

static void entrada(Jogo *j, Painel *ui) {
    int ids[CARTAS_MAO];
    int n=jogo_obter_mao_atual(j,ids);
    entrada_teclado(j, ui, n);
    if (ui->restante > 0) return;
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) { ui->selecionada=0; ui->alvo=-1; }
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
    Vector2 m=GetMousePosition();
    for (int i=0;i<n;i++) {
        if (!CheckCollisionPointRec(m,area_carta(i))) continue;
        ui->teclado = false;
        alternar_carta(j, ui, i + 1);
        return;
    }
    Carta c;
    if (!carta_selecionada(j, ui, &c)) return;
    for (int i = 0; i < total_do_lado(j, c); i++) {
        if (!mouse_sobre_personagem(j, alvo_do_lado(j, c, i))) continue;
        if (confirmar_alvo(j, ui, i)) return;
    }
}

static int variante(const Personagem *p,int id) {
    if (!p->caminho) return -1;
    int base=(p->caminho-1)*2;
    if (id==ESPADADA || id==FLECHADA || id==PRISAO) return base;
    if (id==INVESTIDA || id==VENENOSA || id==BOLA_FOGO) return base+1;
    return -1;
}

static void desenhar_cartas(Jogo *j,const Painel *ui) {
    int ids[CARTAS_MAO],n=jogo_obter_mao_atual(j,ids);
    if (!n) return;
    int detalhe=ui->selecionada;
    for(int i=0;i<n;i++) {
        int id=ids[i];
        Personagem *autor=jogo_personagem_atual(j);
        Carta c=carta_do_heroi(j,autor,id);
        int arte=variante(autor,id);
        Rectangle r=area_carta(i);
        bool emCima=!interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(),r);
        if (emCima) detalhe=i+1;
        bool ativa=ui->selecionada==i+1;
        if (ativa || emCima) r.y-=8;
        int x=r.x+74;
        moldura(r,noite,ativa || emCima ? ouro : bronze);
        desenhar_textura_em(arte>=0?sprites.especiais[arte]:sprites.cartas[id],(Rectangle){x-56,r.y+9,112,112},WHITE);
        int tam=18;
        while (tam>9 && medir_texto(c.nome,tam)>134) tam--;
        centro(c.nome,x,r.y+129,tam,ouro);
        const char *tipo=c.tipo=='C' ? "Cura +" : c.area ? "Área " : "Dano ";
        centro(TextFormat("%s%d",tipo,c.efeito),x,r.y+154,16,c.tipo=='C'?cores[ARQUEIRO]:WHITE);
        if (!interacao_bloqueada && ui->selecionada > 0 && !ativa && !emCima)
            DrawRectangleRec(r, (Color){6, 9, 18, 110});
    }
    if (detalhe) {
        int offset=jogo_eh_chefe(j)?-238:0;
        Carta c=carta_do_heroi(j,jogo_personagem_atual(j),ids[detalhe-1]);
        moldura((Rectangle){395,385+offset,490,110},noite,bronze);
        centro(c.nome,640,396+offset,20,ouro);
        paragrafo_centro(c.descricao,640,420+offset,16,462,18,WHITE);
        const char *alvo=c.area?"Todos os inimigos":c.habilidade==LUZ?"Um aliado":c.tipo=='C'?"Próprio herói":"Um inimigo";
        texto_curto(TextFormat("%s  /  %s",alvo,ui->selecionada==detalhe ? "Tab troca o alvo, Enter confirma, Esc cancela" : "Clique na carta ou tecle 1, 2, 3"),640,464+offset,15,466,ouro);
    } else {
        DrawRectangle(455,468,370,34,noite);
        centro("Passe o mouse para ver o efeito",640,476,17,WHITE);
    }
}

static void desenhar_arena(Jogo *j,Painel *ui) {
    bool animando=ui->restante>0;
    Personagem *atual=animando ? j->acao.ator : jogo_personagem_atual(j);
    float t=progresso(ui);
    int tremor=animando && j->acao.habilidade==TERREMOTO ? (int)(6*sinf(t*64)*(1-t)) : 0;

    int ids[CARTAS_MAO];
    int n=jogo_obter_mao_atual(j,ids);
    bool escolher=ui->selecionada>0 && ui->selecionada<=n;
    Carta carta_sel = escolher ? carta_do_heroi(j, atual, ids[ui->selecionada - 1]) : (Carta){0};
    bool foco_alvo = !interacao_bloqueada && escolher && !animando;
    bool grupo_hover = false;
    if (foco_alvo) {
        for (int lado = 0; lado < 2; lado++) {
            int total = lado ? MAX_JOGADORES : j->batalha.quantidade_inimigos;
            for (int i = 0; i < total; i++) {
                const Personagem *p = lado ? &j->batalha.jogadores[i] : &j->batalha.inimigos[i];
                if (alvo_valido_carta(carta_sel, atual, p) && mouse_sobre_personagem(j, p))
                    grupo_hover = true;
            }
        }
    }
    // Sem o mouse sobre um alvo, o destaque segue o alvo do teclado.
    const Personagem *alvo_tecla = (foco_alvo && ui->teclado && !grupo_hover && ui->alvo >= 0 &&
        ui->alvo < total_do_lado(j, carta_sel)) ? alvo_do_lado(j, carta_sel, ui->alvo) : NULL;
    // Primeira passagem em 320x180. Segunda passagem para as legendas e a HUD.
    for (int mundo=1;mundo>=0;mundo--) {
        if (mundo) {
            BeginTextureMode(sprites.mundo);
            ClearBackground(BLACK);
            BeginMode2D((Camera2D){.zoom=0.25f});
            desenhar_textura_em(j->campanha?sprites.fases[j->nivel]:sprites.clareira,(Rectangle){-6+tremor,-6,1292,732},WHITE);
            DrawRectangle(0,0,1280,720,(Color){11,15,27,38});
        }
        int etapas = (mundo && foco_alvo) ? 2 : 1;
        for (int etapa = 0; etapa < etapas; etapa++) {
            if (mundo && foco_alvo && etapa == 1)
                DrawRectangle(0, 0, 1280, 720, (Color){6, 9, 18, 128});
            for(int lado=0;lado<2;lado++) {
                int total=lado?MAX_JOGADORES:j->batalha.quantidade_inimigos;
                for(int i=0;i<total;i++) {
                    Personagem *p=lado?&j->batalha.jogadores[i]:&j->batalha.inimigos[i];
                    bool valido = foco_alvo && alvo_valido_carta(carta_sel, atual, p);
                    if (mundo && foco_alvo && valido != (etapa == 1)) continue;
                    bool sobre = valido && (carta_sel.area ? (grupo_hover || alvo_tecla) :
                        (mouse_sobre_personagem(j, p) || p == alvo_tecla));
                    Texture2D tex=lado?(p->caminho?sprites.formas[p->caminho]:sprites.herois[p->classe]):p->especie==OGRO?sprites.chefe:
                        p->especie==XAMA?sprites.xama:p->especie==LANCEIRO?sprites.lanceiro:sprites.inimigo;
                    desenhar_personagem(j,p,tex,p==atual,ui,sobre,foco_alvo && !valido,mundo);
                }
            }
        }
        if (mundo) {
            if (animando) animar(j,t,true);
            EndMode2D();
            EndTextureMode();
            DrawTexturePro(sprites.mundo.texture,(Rectangle){0,0,320,-180},
                (Rectangle){0,0,1280,720},(Vector2){0,0},0,WHITE);
        }
    }
    moldura((Rectangle){430,16,420,76},noite,bronze);
    centro(j->campanha ? TextFormat("%s   %d / 5",niveis[j->nivel].nome,j->combate_atual) :
        TextFormat("COMBATE   %d / %d",j->combate_atual,NUM_COMBATES),640,28,17,ouro);
    if (animando) {
        Carta usada={0};
        if(j->acao.habilidade!=SOCO) usada=carta_do_heroi(j,j->acao.ator,j->acao.habilidade);
        const char *nome=j->acao.habilidade==SOCO ? (j->acao.nome_inimigo ? j->acao.nome_inimigo : "Turno inimigo") : usada.nome;
        centro(nome,640,54,20,WHITE);
    } else if (escolher) {
        const char *aviso = carta_sel.tipo == 'C' ?
            (carta_sel.habilidade == LUZ ? "Escolha um aliado" : "Confirme no herói") :
            (carta_sel.area ? "Confirme nos inimigos" : "Escolha um inimigo");
        centro(aviso, 640, 54, 20, ouro);
    }
    else if (atual) centro(TextFormat("Vez de %s",atual->nome),640,54,20,WHITE);
    if (animando) animar(j,t,false);
    else desenhar_cartas(j,ui);
}

// A navegação existe antes da partida. EstadoJogo só vale dentro da arena.
typedef enum { MENU, INSTRUCOES, EQUIPE, MAPA, POUSO, PARTIDA, SAIR } Tela;

static void linha_resumo(const char *rotulo, const char *valor, int y) {
    desenhar_texto(rotulo,430,y,24,LIGHTGRAY);
    desenhar_texto(valor,850-medir_texto(valor,24),y,24,ouro);
    DrawRectangle(430,y+34,420,1,(Color){153,119,78,120});
}

/* Fim da campanha: só mostra a contagem que a lógica guardou. */
static void tela_final(const Jogo *j, bool derrota) {
    const Estatisticas *s = jogo_obter_estatisticas(j);
    moldura((Rectangle){370,110,540,500},noite,ouro);
    centro(derrota ? "Derrota" : "Vitória!",640,134,46,ouro);
    centro("Resumo da campanha",640,196,18,LIGHTGRAY);
    linha_resumo("Fases vencidas",TextFormat("%d / %d",s->fases,RECORDE_MAX_FASES),236);
    linha_resumo("Turnos jogados",TextFormat("%d",s->turnos),284);
    linha_resumo("Dano causado",TextFormat("%d",s->dano_total),332);
    linha_resumo("Cura total",TextFormat("%d",s->cura_total),380);
    int m = estatisticas_melhor_heroi(s);
    linha_resumo("Mais dano",m < 0 ? "-" : j->batalha.jogadores[m].nome,428);
    if (m >= 0) {
        const char *det = TextFormat("%d de dano", s->dano_heroi[m]);
        desenhar_texto(det,850-medir_texto(det,18),466,18,LIGHTGRAY);
    }
    if (bateu_recorde) centro("Novo recorde!",640,506,26,ouro);
    centro("Clique para voltar ao menu",640,556,23,WHITE);
}

static void titulo(void) {
    const char *nome = "MANJUBA";
    int tam = 74;
    float esp = 6.0f;
    int x = 285 - medir_texto_espacado(nome, tam, esp) / 2;
    int y = 176;
    desenhar_texto_espacado(nome, x + 6, y + 8, tam, esp, (Color){20, 15, 22, 255});
    desenhar_texto_espacado(nome, x + 3, y + 4, tam, esp, (Color){127, 74, 41, 255});
    desenhar_texto_espacado(nome, x, y, tam, esp, ouro);
    for (int d = -1; d <= 1; d += 2) {
        DrawRectangle(d < 0 ? 104 : 339, 276, 127, 2, bronze);
        DrawRectangle(d < 0 ? 231 : 303, 276, 36, 2, ouro);
    }
    DrawRectanglePro((Rectangle){285, 277, 14, 14}, (Vector2){7, 7}, 45, ouro);
}

static bool botao_menu(Rectangle r,const char *texto,bool destaque) {
    bool sobre=!interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(),r);
    Color fundo=destaque ? (sobre?RAYWHITE:ouro) : (sobre?(Color){59,54,54,255}:noite);
    moldura(r,fundo,sobre?ouro:bronze);
    centro(texto,r.x+r.width/2,r.y+r.height/2-12,24,destaque?noite:ouro);
    if(sobre) {
        int x=r.x-24,y=r.y+r.height/2;
        for(int i=0;i<4;i++) DrawRectangle(x+i*4,y-14+4*i,4,28-8*i,ouro);
    }
    return clique(r);
}

static Tela menu_inicial(Tela tela) {
    BeginTextureMode(sprites.mundo);
    ClearBackground(BLACK);
    desenhar_textura_em(sprites.background,(Rectangle){0,0,320,180},WHITE);
    DrawRectangle(0,0,320,180,(Color){13,17,28,56});
    const int ordem[]={MAGO,ARQUEIRO,GUERREIRO};
    for(int i=0;i<3;i++) {
        int x=160+43*i, y=i==1 ? 91 : 85;
        DrawEllipse(x+23,y+46,21,3,(Color){8,14,15,170});
        desenhar_textura_em(sprites.herois[ordem[i]],(Rectangle){x,y,47,47},WHITE);
    }
    for(int x=0;x<180;x++) {
        int alpha=x<104 ? 196 : (180-x)*196/76;
        DrawRectangle(x,0,1,180,(Color){9,12,22,alpha});
    }
    EndTextureMode();
    DrawTexturePro(sprites.mundo.texture,(Rectangle){0,0,320,-180},
        (Rectangle){0,0,1280,720},(Vector2){0,0},0,WHITE);
    if (tela==INSTRUCOES) {
        moldura((Rectangle){54,78,616,568},noite,bronze);
        centro("Como jogar",362,118,36,ouro);
        const char *passos[]={
            "Monte seu trio","Escolha as classes e dê um nome a cada herói.",
            "Use suas cartas","Passe o mouse para consultar o efeito.",
            "Confirme o alvo","Clique na carta e confirme no alvo iluminado.",
            "Observe o inimigo","Veja golpe, dano e alvo acima da barra de vida."
        };
        for(int i=0;i<4;i++) {
            desenhar_texto(passos[2*i],86,191+83*i,21,ouro);
            desenhar_texto(passos[2*i+1],86,222+83*i,18,WHITE);
        }
        texto_curto("Botão direito ou Esc cancela a seleção da carta.",362,516,16,560,ouro);
        if(botao_menu((Rectangle){201,551,322,58},"Voltar",true)) return MENU;
    } else {
        titulo();
        if(botao_menu((Rectangle){104,331,362,72},"Jogar",true)) return EQUIPE;
        if(botao_menu((Rectangle){104,422,362,60},"Como jogar",false)) return INSTRUCOES;
        if(botao_menu((Rectangle){104,501,362,60},"Sair",false)) return SAIR;
        const char *txt = recorde.fases == 0 ? "Sem recorde ainda" :
            recorde.fases == RECORDE_MAX_FASES ?
                TextFormat("Recorde: campanha completa em %d turnos", recorde.turnos) :
                TextFormat("Recorde: %d de %d fases em %d turnos", recorde.fases, RECORDE_MAX_FASES, recorde.turnos);
        texto_curto(txt,285,598,20,420,recorde.fases ? ouro : LIGHTGRAY);
    }
    return tela;
}

static void fundo_mapa(Texture2D fundo) {
    desenhar_textura_em(fundo,(Rectangle){0,0,1280,720},WHITE);
    DrawRectangle(0,0,1280,720,(Color){9,13,23,175});
}

static bool desenhar_mapa(const Jogo *j, NivelId *escolhido) {
    static const Vector2 pontos[TOTAL_NIVEIS]={
        [CLAREIRA]={119,237},[FLORESTA]={325,177},[RUINAS]={325,297},
        [ACAMPAMENTO]={539,237},[PANTANO]={755,177},[TORRE]={755,297},
        [NIVEL_FORTALEZA]={965,237},[TRONO]={1161,237}
    };
    fundo_mapa(sprites.background);
    centro("A estrada até a fortaleza",640,36,38,ouro);
    centro("Escolha o próximo destino",640,91,19,WHITE);
    for(int a=0;a<TOTAL_NIVEIS;a++) for(int b=0;b<TOTAL_NIVEIS;b++) {
        if(!nivel_disponivel(a,b)) continue;
        for (int k=0;k<24;k++) {
            int x=pontos[a].x+(pontos[b].x-pontos[a].x)*k/24;
            int y=pontos[a].y+(pontos[b].y-pontos[a].y)*k/24;
            DrawRectangle(x,y,4,4,bronze);
        }
    }
    int qtd=0;
    for(int n=0;n<TOTAL_NIVEIS;n++) qtd+=!!nivel_disponivel(j->nivel,n);
    int ordem=0;
    bool clicou = false;
    for(int n=0;n<TOTAL_NIVEIS;n++) {
        const Nivel *fase=&niveis[n];
        bool livre=nivel_disponivel(j->nivel,n);
        int x=pontos[n].x,y=pontos[n].y;
        Rectangle no={x-89,y-24,178,48};
        bool aqui=j->nivel==(NivelId)n;
        moldura(no,livre?ouro:noite,aqui?ouro:bronze);
        int fonte=17;
        while(fonte>10 && medir_texto(fase->nome,fonte)>158) fonte--;
        centro(fase->nome,x,y-8,fonte,livre?noite:aqui?ouro:LIGHTGRAY);
        if(aqui) centro("VOCÊ",x,y-48,15,ouro);
        if(!livre) continue;
        int cx=qtd==1?640:365+550*ordem++;
        Rectangle painel={cx-244,368,488,297};
        bool sobre=!interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(),painel);
        moldura(painel,noite,sobre?ouro:bronze);
        desenhar_textura_em(sprites.fases[n],(Rectangle){cx-232,380,464,140},WHITE);
        centro(fase->nome,cx,531,23,ouro);
        if(n==ACAMPAMENTO) centro("Descanso da equipe",cx,565,17,WHITE);
        else {
            const char *nomes[]={"Errante","Lanceiro","Xamã","Ogro"};
            char lista[160]={0};
            for(int k=0;k<fase->quantidade;k++) {
                int pos=strlen(lista);
                snprintf(lista+pos,sizeof lista-pos,"%s%s (%d)",k?"  /  ":"",nomes[fase->tipos[k]],fase->vida[k]);
            }
            texto_curto(lista,cx,565,16,460,WHITE);
        }
        bool entrar=botao_menu((Rectangle){cx-130,598,260,52},"Entrar",true);
        if(!clicou && (entrar || clique(painel) || clique(no))) {
            *escolhido = (NivelId)n;
            clicou = true;
        }
    }
    return clicou;
}

static Tela mapa(Jogo *j) {
    NivelId destino = TOTAL_NIVEIS;
    if (desenhar_mapa(j, &destino) && jogo_entrar_nivel(j, destino))
        return destino == ACAMPAMENTO ? POUSO : PARTIDA;
    return MAPA;
}

typedef struct { int heroi; Caminho opcao; } EscolhaPouso;
typedef enum { POUSO_NADA, POUSO_ABRIR_HEROI, POUSO_VOLTAR, POUSO_CONFIRMAR } EventoPouso;

static EventoPouso desenhar_acampamento(const Jogo *j, EscolhaPouso *escolha, int *heroi_clicado) {
    desenhar_textura_em(sprites.fases[ACAMPAMENTO],(Rectangle){0,0,1280,720},WHITE);
    if (escolha->heroi<0) {
        moldura((Rectangle){280,26,720,108},noite,bronze);
        centro("Acampamento",640,42,32,ouro);
        centro("Escolha um herói para se especializar nesta viagem.",640,91,19,WHITE);
        EventoPouso ev = POUSO_NADA;
        for(int i=0;i<3;i++) {
            const Personagem *p=&j->batalha.jogadores[i];
            int x=250+i*390;
            Rectangle slot={x-180,416,360,166};
            bool livre=p->vivo && !p->caminho;
            moldura(slot,noite,!interacao_bloqueada && livre && CheckCollisionPointRec(GetMousePosition(),slot)?ouro:bronze);
            desenhar_textura_em(sprites.herois[p->classe],(Rectangle){x-162,440,118,118},livre?WHITE:GRAY);
            texto_curto(p->nome,x+58,438,20,195,ouro);
            centro(classes[p->classe],x+58,472,18,WHITE);
            centro(TextFormat("%d / %d PV",p->vida,p->vida_max),x+58,504,16,WHITE);
            centro(livre?"Ver caminhos":"Indisponível",x+58,541,17,livre?ouro:GRAY);
            if(ev == POUSO_NADA && livre && clique(slot)) {
                *heroi_clicado = i;
                ev = POUSO_ABRIR_HEROI;
            }
        }
        moldura((Rectangle){265,617,750,58},noite,bronze);
        centro("Descanso: até 18 PV para cada sobrevivente após a escolha.",640,637,18,WHITE);
        return ev;
    }
    const Personagem *p=&j->batalha.jogadores[escolha->heroi];
    moldura((Rectangle){290,19,700,75},noite,bronze);
    centro(TextFormat("Caminho de %s",p->nome),640,39,29,ouro);
    for(int k=0;k<2;k++) {
        Caminho c=(Caminho)(1+p->classe*2+k);
        Personagem previa=*p;
        previa.caminho=c;
        int x=335+610*k;
        Rectangle painel={x-288,112,576,454};
        bool hover=!interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(),painel);
        if(clique(painel)) escolha->opcao=c;
        moldura(painel,noite,escolha->opcao==c || hover ? ouro:bronze);
        centro(nome_caminho(c),x,130,27,ouro);
        desenhar_textura_em(sprites.formas[c],(Rectangle){x-74,164,148,148},WHITE);
        texto_curto(resumo_caminho(c),x,318,17,540,WHITE);
        for(int a=0;a<2;a++) {
            int id=p->classe*5+(a?(p->classe==GUERREIRO?3:1):0);
            Carta carta=carta_do_heroi(j,&previa,id);
            int y=352+a*78;
            desenhar_textura_em(sprites.especiais[variante(&previa,id)],(Rectangle){x-260,y,64,64},WHITE);
            centro(TextFormat("%s  /  %d de dano",carta.nome,carta.efeito),x+34,y+4,17,ouro);
            paragrafo_centro(carta.descricao,x+34,y+28,15,440,17,WHITE);
        }
        centro(escolha->opcao==c?"Selecionado":"Clique para selecionar",x,522,18,escolha->opcao==c?ouro:LIGHTGRAY);
    }
    if(botao_menu((Rectangle){78,602,202,65},"Voltar",false)) return POUSO_VOLTAR;
    if(escolha->opcao!=BASE) {
        if(botao_menu((Rectangle){411,602,458,65},"Confirmar e descansar",true)) return POUSO_CONFIRMAR;
    } else {
        moldura((Rectangle){411,602,458,65},noite,bronze);
        centro("Selecione um caminho",640,624,20,LIGHTGRAY);
    }
    return POUSO_NADA;
}

static Tela acampamento(Jogo *j,EscolhaPouso *escolha) {
    int h = -1;
    EventoPouso ev = desenhar_acampamento(j, escolha, &h);
    if (ev == POUSO_ABRIR_HEROI) {
        escolha->heroi = h;
        escolha->opcao = BASE;
    } else if (ev == POUSO_VOLTAR) {
        *escolha = (EscolhaPouso){-1, BASE};
    } else if (ev == POUSO_CONFIRMAR &&
               jogo_especializar(j, escolha->heroi, escolha->opcao) && jogo_descansar(j)) {
        return MAPA;
    }
    return POUSO;
}

typedef enum { PAUSA_NENHUMA, PAUSA_CONTINUAR, PAUSA_MENU, PAUSA_SAIR } AcaoPausa;

static void controle_volume(int y) {
    int nivel = (int)roundf(audio_volume() * 10.0f);
    if (botao_menu((Rectangle){459,y,64,58},"-",false) && nivel > 0) nivel--;
    if (botao_menu((Rectangle){757,y,64,58},"+",false) && nivel < 10) nivel++;
    audio_definir_volume(nivel / 10.0f);
    centro("Volume",640,y+4,18,bronze);
    for (int i = 0; i < 10; i++)
        DrawRectangle(546 + i * 19, y + 32, 13, 14, i < nivel ? ouro : (Color){59,54,54,255});
}

static AcaoPausa menu_pausa(void) {
    DrawRectangle(0,0,WINDOW_WIDTH,WINDOW_HEIGHT,(Color){9,12,22,184});
    moldura((Rectangle){405,132,470,486},noite,ouro);
    centro("M A N J U B A",640,156,16,bronze);
    centro("Jogo pausado",640,180,36,ouro);
    for(int d=-1;d<=1;d+=2) {
        DrawRectangle(d<0?478:692,230,110,2,bronze);
        DrawRectangle(d<0?588:658,230,34,2,ouro);
    }
    DrawRectanglePro((Rectangle){640,231,12,12},(Vector2){6,6},45,ouro);
    if(botao_menu((Rectangle){459,258,362,64},"Continuar",true)) return PAUSA_CONTINUAR;
    if(botao_menu((Rectangle){459,336,362,58},"Voltar ao menu",false)) return PAUSA_MENU;
    if(botao_menu((Rectangle){459,408,362,58},"Sair",false)) return PAUSA_SAIR;
    controle_volume(486);
    centro("Pressione Esc para continuar",640,578,16,LIGHTGRAY);
    return PAUSA_NENHUMA;
}

static void aplicar_acao_pausa(AcaoPausa acao, Jogo *jogo, Tela *tela, bool *pausado,
                               Painel *ui, EscolhaPouso *escolha, float *timer) {
    if (acao == PAUSA_CONTINUAR) {
        *pausado = false;
    } else if (acao == PAUSA_MENU) {
        jogo_finalizar(jogo);
        *ui = (Painel){0};
        *escolha = (EscolhaPouso){-1, BASE};
        *timer = 0;
        *pausado = false;
        *tela = MENU;
    } else if (acao == PAUSA_SAIR) {
        *pausado = false;
        *tela = SAIR;
    }
}

static void tratar_escape(const Jogo *jogo, Tela *tela, bool *pausado, bool *erro,
                          Painel *ui, EscolhaPouso *escolha) {
    if (*pausado) {
        *pausado = false;
    } else if (*tela == INSTRUCOES) {
        *tela = MENU;
    } else if (*tela == EQUIPE) {
        *tela = MENU;
        *erro = false;
    } else if (*tela == POUSO && escolha->heroi >= 0) {
        *escolha = (EscolhaPouso){-1, BASE};
    } else if (*tela == PARTIDA && jogo_obter_estado(jogo) == JOGO_EM_ANDAMENTO &&
               ui->restante <= 0 && ui->selecionada != 0) {
        ui->selecionada = 0;
    } else if (*tela == MAPA || *tela == POUSO || *tela == PARTIDA) {
        *pausado = true;
    }
}

#define MEIA_TRANSICAO 0.20f

typedef enum {
    TRANSICAO_NENHUMA = 0,
    TRANSICAO_TELA,
    TRANSICAO_INICIAR_CAMPANHA,
    TRANSICAO_ENTRAR_NIVEL,
    TRANSICAO_HEROI_POUSO,
    TRANSICAO_CONFIRMAR_POUSO,
    TRANSICAO_RESULTADO,
    TRANSICAO_FIM_PARTIDA
} TipoTransicao;

typedef struct {
    TipoTransicao tipo;
    int fase; // 0 = inativa, 1 = escurecendo, 2 = clareando
    float progresso;
    Tela destino;
    NivelId nivel;
    int heroi;
} Transicao;

static void iniciar_transicao(Transicao *tr, TipoTransicao tipo, Tela destino, NivelId nivel, int heroi) {
    if (tr->fase == 1) return;
    tr->tipo = tipo;
    tr->destino = destino;
    tr->nivel = nivel;
    tr->heroi = heroi;
    tr->fase = 1;
    tr->progresso = 0.0f;
}

void loop_jogo(Jogo *jogo,bool teste){
    Equipe equipe = {{{GUERREIRO,""},{ARQUEIRO,""},{MAGO,""}}};
    int foco = 0;
    EscolhaPouso escolha={-1,BASE};
    Tela tela = MENU;
    bool erro = false;
    bool pausado = false;
    bool mostrando_resultado = false;
    Transicao transicao = {.fase = 2, .progresso = 0.0f};
    Painel ui={0};
    float timer = 0;
    Color background = (Color){18, 20, 26, 255};
    // Ensaio independente: trio pronto e vida parcial, sem alterar a campanha normal.
    if (teste) {
        Equipe exemplo={{{GUERREIRO,"Bia"},{ARQUEIRO,"João"},{MAGO,"Luna"}}};
        if(!jogo_inicializar_campanha(jogo,&exemplo)) return;
        jogo->nivel=FLORESTA;
        if(!jogo_entrar_nivel(jogo,ACAMPAMENTO)) return;
        for(int i=0;i<3;i++) jogo->batalha.jogadores[i].vida-=23;
        tela=POUSO;
    }
    (void)mapa;
    (void)acampamento;
    while (tela!=SAIR && !WindowShouldClose()){
        audio_atualizar();
        bool em_fade = transicao.fase != 0;
        if (!em_fade && IsKeyPressed(KEY_ESCAPE)) {
            if (!pausado && (tela == INSTRUCOES || tela == EQUIPE)) {
                iniciar_transicao(&transicao, TRANSICAO_TELA, MENU, TOTAL_NIVEIS, -1);
            } else if (!pausado && tela == POUSO && escolha.heroi >= 0) {
                iniciar_transicao(&transicao, TRANSICAO_HEROI_POUSO, POUSO, TOTAL_NIVEIS, -1);
            } else {
                tratar_escape(jogo, &tela, &pausado, &erro, &ui, &escolha);
            }
        }

        BeginDrawing();

        ClearBackground(background);

        if (tela==MENU || tela==INSTRUCOES) {
            interacao_bloqueada = em_fade;
            Tela proxima = menu_inicial(tela);
            interacao_bloqueada = false;
            if (proxima != tela)
                iniciar_transicao(&transicao, TRANSICAO_TELA, proxima, TOTAL_NIVEIS, -1);
        } else if (tela==EQUIPE) {
            interacao_bloqueada = em_fade;
            if (selecionar(&equipe,&foco,erro))
                iniciar_transicao(&transicao, TRANSICAO_INICIAR_CAMPANHA, MAPA, TOTAL_NIVEIS, -1);
            if (botao_menu((Rectangle){65,614,190,56},"Voltar",false))
                iniciar_transicao(&transicao, TRANSICAO_TELA, MENU, TOTAL_NIVEIS, -1);
            interacao_bloqueada = false;
        } else if (tela==MAPA) {
            interacao_bloqueada = pausado || em_fade;
            NivelId destino = TOTAL_NIVEIS;
            if (desenhar_mapa(jogo, &destino))
                iniciar_transicao(&transicao, TRANSICAO_ENTRAR_NIVEL, PARTIDA, destino, -1);
            interacao_bloqueada = false;
        } else if (tela==POUSO) {
            interacao_bloqueada = pausado || em_fade;
            int heroi_clicado = -1;
            EventoPouso ev = desenhar_acampamento(jogo, &escolha, &heroi_clicado);
            interacao_bloqueada = false;
            if (ev == POUSO_ABRIR_HEROI)
                iniciar_transicao(&transicao, TRANSICAO_HEROI_POUSO, POUSO, TOTAL_NIVEIS, heroi_clicado);
            else if (ev == POUSO_VOLTAR)
                iniciar_transicao(&transicao, TRANSICAO_HEROI_POUSO, POUSO, TOTAL_NIVEIS, -1);
            else if (ev == POUSO_CONFIRMAR)
                iniciar_transicao(&transicao, TRANSICAO_CONFIRMAR_POUSO, MAPA, TOTAL_NIVEIS, -1);
        } else {
            EstadoJogo estado = jogo_obter_estado(jogo);
            if (!mostrando_resultado) {
                if (!pausado && !em_fade && estado == JOGO_EM_ANDAMENTO && ui.restante <= 0) {
                    if (jogo_eh_turno_jogador(jogo)) entrada(jogo,&ui);
                    else {
                        timer+=GetFrameTime();
                        if (timer>=0.40f) {
                            Vidas antes = guardar_vidas(jogo);
                            if (jogo_executar_turno_inimigo(jogo)) {
                                sons_da_jogada(jogo, antes);
                                ui.restante=DURACAO;
                                timer=0;
                            }
                        }
                    }
                }
                interacao_bloqueada = pausado || em_fade;
                desenhar_arena(jogo,&ui);
                interacao_bloqueada = false;
                if (!pausado) ui.restante=fmaxf(0,ui.restante-GetFrameTime());
                if (estado != JOGO_EM_ANDAMENTO && ui.restante <= 0 && !em_fade)
                    iniciar_transicao(&transicao, TRANSICAO_RESULTADO, PARTIDA, TOTAL_NIVEIS, -1);
            } else {
                bool proximo = estado == JOGO_VITORIA_COMBATE;
                desenhar_textura_em(sprites.background,(Rectangle){0,0,1280,720},WHITE);
                DrawRectangle(0,0,1280,720,(Color){10,13,22,148});
                if (proximo) {
                    moldura((Rectangle){310,245,660,215},noite,ouro);
                    centro("Combate vencido!",640,289,46,ouro);
                    centro("Clique para avançar",640,380,23,WHITE);
                } else {
                    tela_final(jogo, estado == JOGO_DERROTA);
                }
                if (!pausado && !em_fade && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    if (proximo) iniciar_transicao(&transicao, TRANSICAO_TELA, MAPA, TOTAL_NIVEIS, -1);
                    else iniciar_transicao(&transicao, TRANSICAO_FIM_PARTIDA, MENU, TOTAL_NIVEIS, -1);
                }
            }
        }

        if (pausado && (tela == MAPA || tela == POUSO || tela == PARTIDA)) {
            interacao_bloqueada = em_fade;
            AcaoPausa acao = menu_pausa();
            interacao_bloqueada = false;
            if (acao == PAUSA_CONTINUAR) pausado = false;
            else if (acao == PAUSA_MENU) iniciar_transicao(&transicao, TRANSICAO_FIM_PARTIDA, MENU, TOTAL_NIVEIS, -1);
            else if (acao == PAUSA_SAIR) iniciar_transicao(&transicao, TRANSICAO_TELA, SAIR, TOTAL_NIVEIS, -1);
        }

        if (transicao.fase != 0) {
            float dt = GetFrameTime();
            if (dt <= 0.0f) dt = 1.0f / 60.0f;
            transicao.progresso = fminf(1.0f, transicao.progresso + dt / MEIA_TRANSICAO);
            float p = transicao.progresso;
            float s = p * p * (3.0f - 2.0f * p);
            float opacidade = transicao.fase == 1 ? s : (1.0f - s);
            DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, (Color){6, 8, 14, (unsigned char)roundf(255.0f * opacidade)});
            if (transicao.progresso >= 1.0f) {
                if (transicao.fase == 1) {
                    switch (transicao.tipo) {
                        case TRANSICAO_TELA:
                            tela = transicao.destino;
                            if (tela == MENU) { erro = false; pausado = false; }
                            if (tela == MAPA) mostrando_resultado = false;
                            break;
                        case TRANSICAO_INICIAR_CAMPANHA:
                            erro = !jogo_inicializar_campanha(jogo, &equipe);
                            if (!erro) {
                                tela = MAPA;
                                escolha = (EscolhaPouso){-1, BASE};
                                mostrando_resultado = false;
                            }
                            ui = (Painel){0};
                            timer = 0;
                            break;
                        case TRANSICAO_ENTRAR_NIVEL:
                            if (jogo_entrar_nivel(jogo, transicao.nivel)) {
                                tela = transicao.nivel == ACAMPAMENTO ? POUSO : PARTIDA;
                                mostrando_resultado = false;
                                ui = (Painel){0};
                                timer = 0;
                            }
                            break;
                        case TRANSICAO_HEROI_POUSO:
                            escolha.heroi = transicao.heroi;
                            escolha.opcao = BASE;
                            break;
                        case TRANSICAO_CONFIRMAR_POUSO:
                            if (jogo_especializar(jogo, escolha.heroi, escolha.opcao) && jogo_descansar(jogo))
                                tela = MAPA;
                            break;
                        case TRANSICAO_RESULTADO:
                            mostrando_resultado = true;
                            if (jogo_obter_estado(jogo) != JOGO_VITORIA_COMBATE) {
                                const Estatisticas *s = jogo_obter_estatisticas(jogo);
                                bateu_recorde = recorde_registrar(RECORDE_ARQUIVO, (Recorde){s->fases, s->turnos});
                                recorde_carregar(RECORDE_ARQUIVO, &recorde);
                            }
                            if (jogo_obter_estado(jogo) != JOGO_DERROTA) audio_tocar(SOM_VITORIA);
                            break;
                        case TRANSICAO_FIM_PARTIDA:
                            aplicar_acao_pausa(PAUSA_MENU, jogo, &tela, &pausado, &ui, &escolha, &timer);
                            mostrando_resultado = false;
                            break;
                        default:
                            break;
                    }
                    if (tela == SAIR) {
                        transicao.fase = 0;
                    } else {
                        transicao.fase = 2;
                        transicao.progresso = 0.0f;
                    }
                } else {
                    transicao.fase = 0;
                    transicao.tipo = TRANSICAO_NENHUMA;
                }
            }
        }
        EndDrawing();
    }
    interacao_bloqueada = false;
}


