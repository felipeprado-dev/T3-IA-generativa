#include "interface.h"
#include "animacao.h"
#include "audio.h"
#include "recorde.h"
#include "placar.h"
#include "acessibilidade.h"
#include "narracao.h"
#include <math.h>
#include <stdarg.h>
#include <raylib.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

static Sprites sprites;
static Recorde recorde;
static bool bateu_recorde = false;
static Placar placar;
static bool bateu_placar = false;
static RegistroModo ultimo_registro = {0};
static bool perfil_sereno_ativo = false;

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

static Acessibilidade acess;
static void aplicar_tema(void);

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
    placar_carregar(PLACAR_ARQUIVO, &placar);
    acessibilidade_carregar(ACESSIBILIDADE_ARQUIVO, &acess);
    perfil_sereno_ativo = false;
    narracao_inicializar();
    aplicar_tema();
    return 1;
}

void interface_finalizar(Jogo *jogo){
    narracao_finalizar();
    definir_texto_minimo(0);
    definir_movimento_reduzido(false);
    descarregar_sprites();
    audio_finalizar();
    jogo_finalizar(jogo);
    CloseWindow();
    return;
}

static const char *classes[] = {"Guerreiro", "Caçador", "Mago"};
static const Color cores[] = {{222,161,111,255},{141,195,151,255},{194,160,216,255}};
/* Cores da interface. O alto contraste troca estas variáveis em aplicar_tema(). */
static Color noite = {24,27,38,244}, ouro = {238,204,144,255};
static Color cinza = {200,200,200,255};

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

static Color bronze = {153,119,78,255};

/* ---------------------------------------------------------------- Acessibilidade */

/* Combina preferências salvas com o conforto automático do Modo Sereno durante a partida. */
static Acessibilidade acess_atual(void) {
    Acessibilidade a = acess;
    if (perfil_sereno_ativo) {
        a.texto_grande = true;
        a.legendas = true;
        a.reduzir_movimento = true;
        if (a.ritmo < RITMO_LENTO) a.ritmo = RITMO_LENTO;
    }
    return a;
}

static void aplicar_tema(void) {
    Acessibilidade a = acess_atual();
    if (a.alto_contraste) {
        noite = (Color){0,0,0,255};
        ouro = (Color){255,221,0,255};
        bronze = (Color){235,235,235,255};
        cinza = WHITE;
    } else {
        noite = (Color){24,27,38,244};
        ouro = (Color){238,204,144,255};
        bronze = (Color){153,119,78,255};
        cinza = (Color){200,200,200,255};
    }
    definir_texto_minimo(acessibilidade_tamanho_texto(&a, 0));
    definir_movimento_reduzido(a.reduzir_movimento);
    narracao_definir_voz(a.narracao);
}

/* Véu escuro sobre as artes de fundo: mais forte no alto contraste. */
static unsigned char veu(int alfa) {
    return acess.alto_contraste ? (alfa > 225 ? alfa : 225) : alfa;
}

/* Verde/vermelho por padrão; azul/laranja para daltonismo. tom: 0 principal, 1 claro, 2 escuro. */
static Color cor_lado(bool aliado, int tom) {
    static const Color normal[2][3] = {
        {{218,58,64,255},{255,118,118,255},{150,32,38,225}},
        {{126,214,152,255},{194,245,206,255},{82,158,108,225}}};
    static const Color dalton[2][3] = {
        {{255,150,30,255},{255,200,120,255},{190,95,10,225}},
        {{70,160,255,255},{170,215,255,255},{30,100,190,225}}};
    return (acess.daltonismo ? dalton : normal)[aliado ? 1 : 0][tom];
}

static char narr_buf[NARRACAO_TAM];
static double legenda_inicio = -100.0, legenda_forcada = -100.0;
static unsigned legenda_versao = 0;

/* Fala (se a voz estiver ligada) e guarda a mensagem para as legendas. */
static void narrar(bool interromper, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(narr_buf, sizeof narr_buf, fmt, args);
    va_end(args);
    narracao_falar(narr_buf, interromper);
}

/* Mostra a última mensagem mesmo com as legendas desligadas (ajuda, F2, F3, F4). */
static void forcar_legenda(void) {
    legenda_forcada = GetTime();
}

static void moldura(Rectangle r, Color fundo, Color borda) {
    DrawRectangleRec(r,fundo);
    DrawRectangleLinesEx(r,3,(Color){15,14,21,255});
    DrawRectangleLinesEx((Rectangle){r.x+3,r.y+3,r.width-6,r.height-6},acess.alto_contraste?3:2,borda);
}

/* Contorno do item escolhido pelo teclado, visível sobre qualquer fundo. */
static void anel_foco(Rectangle r) {
    DrawRectangleLinesEx((Rectangle){r.x-7,r.y-7,r.width+14,r.height+14},3,(Color){0,0,0,255});
    DrawRectangleLinesEx((Rectangle){r.x-5,r.y-5,r.width+10,r.height+10},3,acess.alto_contraste?(Color){255,221,0,255}:WHITE);
}

/* Foco do teclado em modo imediato: cada item focável se registra ao ser desenhado.
   Setas e Tab trocam o item; Enter ou Espaço ativam. */
typedef struct {
    int atual, total, total_anterior;
    bool ativo, teclado, falar, interromper;
} Foco;
static Foco foco = {0};

static bool interacao_bloqueada = false;

static void foco_reiniciar(void) {
    foco.atual = 0;
    foco.falar = true;
    foco.interromper = false;
}

static void foco_quadro(bool ativo) {
    foco.total_anterior = foco.total;
    foco.total = 0;
    foco.ativo = ativo;
    if (acess.narracao) foco.teclado = true;
    Vector2 d = GetMouseDelta();
    if (!acess.narracao && (d.x || d.y)) foco.teclado = false;
    int n = foco.total_anterior;
    if (!ativo || n <= 0) return;
    if (foco.atual >= n) foco.atual = 0;
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    bool prox = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_RIGHT) || (IsKeyPressed(KEY_TAB) && !shift);
    bool ant = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_LEFT) || (IsKeyPressed(KEY_TAB) && shift);
    if (!prox && !ant) return;
    if (foco.teclado) foco.atual = (foco.atual + (prox ? 1 : -1) + n) % n;
    foco.teclado = true;
    foco.falar = true;
    foco.interromper = true;
}

/* Registra um item focável. Retorna o índice ou -1 quando a tela está bloqueada (pausa ou transição). */
static int foco_registrar(const char *rotulo) {
    if (!foco.ativo || interacao_bloqueada) return -1;
    int k = foco.total++;
    if (k == foco.atual && foco.falar && rotulo && *rotulo) {
        narrar(foco.interromper, "%s", rotulo);
        foco.falar = false;
    }
    return k;
}

static bool foco_em(int k) {
    return k >= 0 && foco.ativo && foco.teclado && k == foco.atual && !interacao_bloqueada;
}

static bool tecla_confirmar(void) {
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE);
}

static bool foco_ativou(int k) {
    return foco_em(k) && tecla_confirmar();
}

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
    Acessibilidade ac = acess_atual();
    if (ui->restante>0) {

        for (int k=0;k<a->quantidade;k++) {
            Evento e=a->eventos[k];
            if (e.alvo!=p) continue;
            if (e.cor!=BLOQUEADO && e.cor!=QUEBROU && !(e.cor==ESCUDO && a->habilidade!=FORTALEZA))
                vidaExibida-=e.valor*(1-fminf(1,fmaxf(0,(t-0.28f)*2.5f)));
            if (e.valor<0 && t>0.3f && t<0.53f && !ac.reduzir_movimento) r.x+=(p->jogavel?-1:1)*9;
        }
        if (a->ator==p && (a->habilidade==INVESTIDA || a->habilidade==ESPADADA)) {
            float d=sinf(3.14159f*fminf(1,t*1.6f));
            r.x+=d*(a->habilidade==INVESTIDA ? 358 : 77);
            if (mundo && a->habilidade==INVESTIDA && !ac.reduzir_movimento)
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
            Color principal = cor_lado(p->jogavel, 0);
            Color nucleo = cor_lado(p->jogavel, 1);
            Color ponta = cor_lado(p->jogavel, 2);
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
    Color borda = sobre ? cor_lado(p->jogavel, 0) : (vez ? ouro : bronze);
    moldura(barra,noite,borda);
    int size=18;
    while(size>10 && medir_texto(p->nome,size)>158) size--;
    centro(p->nome,px+92,py+11,size,vez ? ouro : RAYWHITE);
    DrawRectangle(px+14,py+36,156,22,bronze);
    DrawRectangle(px+16,py+38,152,18,ac.alto_contraste ? BLACK : (Color){50,31,38,255});
    int vida = p->vida_max>0 && vidaExibida>0 ? 152*vidaExibida/p->vida_max : 0;
    Color barra_cor = ac.daltonismo ?
        (p->jogavel ? (Color){34,116,184,255} : (Color){196,86,20,255}) :
        (Color){154,52,56,255};
    Color barra_brilho = ac.daltonismo ?
        (p->jogavel ? (Color){106,186,245,255} : (Color){245,152,78,255}) :
        (Color){217,98,82,255};
    DrawRectangle(px+16,py+38,vida,18,barra_cor);
    DrawRectangle(px+16,py+38,vida,3,barra_brilho);
    centro(TextFormat("%d / %d",(int)roundf(vidaExibida),p->vida_max),px+92,py+40,14,WHITE);
    mostrar_condicoes(p,r,px,py+74,vidaExibida,0,false);
    int topo_hud = py;
    if (p->jogavel && p->caminho!=BASE) {
        DrawRectangle(px,py-24,184,24,noite);
        centro(nome_caminho(p->caminho),px+92,py-20,16,ouro);
        topo_hud = py - 24;
    }
    if (!p->jogavel && p->vivo && p->intencao) {
        int alt_int = ac.texto_grande ? 44 : 38;
        Rectangle caixa_int = {px, py - alt_int - 2, 184, alt_int};
        DrawRectangleRec(caixa_int, noite);
        DrawRectangleLinesEx(caixa_int, ac.alto_contraste ? 2 : 1, bronze);
        Color cor_golpe = p->status[FRAQUEZA] ? (Color){201, 155, 255, 255} : ouro;
        texto_curto(TextFormat("%s  (%d)", p->intencao, p->dano_previsto), px + 92, (int)caixa_int.y + 4, 15, 174, cor_golpe);
        int y_alvo = (int)caixa_int.y + (ac.texto_grande ? 23 : 20);
        if (p->area_prevista) {
            texto_curto("Alvo: Todos", px + 92, y_alvo, 14, 174, ac.alto_contraste ? WHITE : (Color){236, 142, 118, 255});
        } else if (p->alvo_previsto >= 0 && p->alvo_previsto < j->batalha.quantidade_jogadores) {
            const Personagem *alvo_h = &j->batalha.jogadores[p->alvo_previsto];
            texto_curto(TextFormat("Alvo: %s", alvo_h->nome), px + 92, y_alvo, 14, 174, ac.alto_contraste ? WHITE : cores[alvo_h->classe]);
        }
        topo_hud = (int)caixa_int.y;
    }
    if (vez) {
        if (p->jogavel && !p->caminho) {
            DrawRectangle(px,py-24,184,24,noite);
            centro("V E Z",px+92,py-20,16,ouro);
            topo_hud = py - 24;
        }
        DrawRectangle(px+56,py+69,72,4,ouro);
    }
    if (sobre && (ac.daltonismo || ac.alto_contraste || perfil_sereno_ativo)) {
        // Marca escrita acima do painel de vida: o alvo não depende só da cor.
        Rectangle marca = {px + 54, topo_hud - 28, 76, 24};
        DrawRectangleRec(marca, noite);
        DrawRectangleLinesEx(marca, 2, cor_lado(p->jogavel, 0));
        centro("ALVO", px + 92, (int)marca.y + 4, 15, WHITE);
    }
    if (esmaecido) {
        Color sombra = {6, 9, 18, 128};
        DrawRectangleRec(barra, sombra);
        if (p->jogavel && (p->caminho != BASE || vez)) DrawRectangle(px, py - 24, 184, 24, sombra);
        if (!p->jogavel && p->vivo && p->intencao) DrawRectangle(px, py - 40, 184, 38, sombra);
        for (int k = 0, nb = 0; k < TOTAL_EFEITOS; k++) {
            if (p->status[k]) {
                DrawRectangle(px + 36 * (nb % 5), py + 74 + 24 * (nb / 5), 35, 23, sombra);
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

static void narrar_heroi_equipe(const Equipe *e, int i, ModoJogo modo) {
    const Escolha *h = &e->heroi[i];
    int pv = jogo_vida_inicial(h->classe, modo == MODO_SERENO);
    if (*h->nome)
        narrar(true, "Herói %d: %s, %d de vida. Nome: %s.", i + 1, classes[h->classe], pv, h->nome);
    else
        narrar(true, "Herói %d: %s, %d de vida. Digite o nome.", i + 1, classes[h->classe], pv);
}

static bool selecionar(Equipe *e, int *foco_heroi, ModoJogo *modo, bool erro) {
    Acessibilidade ac = acess_atual();
    desenhar_textura_em(sprites.background,(Rectangle){0,0,1280,720},WHITE);
    DrawRectangle(0,0,1280,720,(Color){7,11,26,veu(152)});
    centro("M A N J U B A",640,16,17,ouro);
    centro("Monte sua equipe",640,40,38,WHITE);

    // Seletor de modo: Clássico vs. Sereno (clique ou F5, sem conflitar com a digitação de nomes).
    Rectangle btn_classico = {330, 88, 290, 42};
    Rectangle btn_sereno = {660, 88, 290, 42};
    ModoJogo modo_antes = *modo;
    if (!interacao_bloqueada && IsKeyPressed(KEY_F5))
        *modo = (*modo == MODO_SERENO) ? MODO_CLASSICO : MODO_SERENO;
    if (clique(btn_classico)) *modo = MODO_CLASSICO;
    if (clique(btn_sereno)) *modo = MODO_SERENO;
    if (*modo != modo_antes) {
        perfil_sereno_ativo = (*modo == MODO_SERENO);
        aplicar_tema();
        ac = acess_atual();
        if (*modo == MODO_SERENO)
            narrar(true, "Modo Sereno selecionado: texto maior, legendas, ritmo calmo e 25 por cento mais vida. Pontua progresso e cuidado, sem pressa.");
        else
            narrar(true, "Modo Clássico selecionado: desafio padrão. Pontua rapidez e precisão.");
        forcar_legenda();
    }
    bool eh_sereno = (*modo == MODO_SERENO);
    bool hov_c = !interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(), btn_classico);
    bool hov_s = !interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(), btn_sereno);
    moldura(btn_classico, !eh_sereno ? ouro : (hov_c ? (Color){59,54,54,255} : noite), !eh_sereno || hov_c ? ouro : bronze);
    centro("Modo Clássico", (int)(btn_classico.x + btn_classico.width/2), (int)btn_classico.y + 11, 20, !eh_sereno ? noite : WHITE);
    moldura(btn_sereno, eh_sereno ? ouro : (hov_s ? (Color){59,54,54,255} : noite), eh_sereno || hov_s ? ouro : bronze);
    centro("Modo Sereno", (int)(btn_sereno.x + btn_sereno.width/2), (int)btn_sereno.y + 11, 20, eh_sereno ? noite : WHITE);
    texto_curto(eh_sereno
        ? "Texto maior, legendas, ritmo calmo e +25% PV  /  Pontua cuidado, sem pressa (F5 troca)"
        : "Desafio padrão  /  Pontua rapidez e precisão  /  F5 troca para Modo Sereno",
        640, 140, 15, 1120, eh_sereno ? ouro : cinza);

    if (!interacao_bloqueada && IsKeyPressed(KEY_TAB)) {
        bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        *foco_heroi = (*foco_heroi + (shift ? MAX_JOGADORES - 1 : 1)) % MAX_JOGADORES;
        narrar_heroi_equipe(e, *foco_heroi, *modo);
    }
    if (!interacao_bloqueada) editar_nome(e->heroi[*foco_heroi].nome);
    for (int i=0; i<MAX_JOGADORES; i++) {
        Escolha *h = &e->heroi[i];
        int x = 248+i*392;
        Rectangle painel = {x-182,174,364,296}, campo = {x-182,485,364,62};
        if (clique(campo)) { *foco_heroi = i; narrar_heroi_equipe(e, i, *modo); }
        int delta = 0;
        if (!interacao_bloqueada && *foco_heroi == i) delta = IsKeyPressed(KEY_RIGHT)-IsKeyPressed(KEY_LEFT);
        if (clique((Rectangle){x-169,266,50,66})) delta = -1;
        if (clique((Rectangle){x+119,266,50,66})) delta = 1;
        if (delta) {
            h->classe = (h->classe+NUM_CLASSES+delta)%NUM_CLASSES;
            *foco_heroi = i;
            narrar_heroi_equipe(e, i, *modo);
        }
        Color cor = cores[h->classe];
        moldura(painel,noite,*foco_heroi==i ? ouro : bronze);
        DrawRectangle(x-58,174,116,4,cor);
        centro(TextFormat("HERÓI  0%d",i+1),x,195,17,ac.alto_contraste ? ouro : cor);
        DrawCircleV((Vector2){x,313},96,(Color){cor.r,cor.g,cor.b,30});
        DrawEllipse(x,391,75,9,(Color){0,0,0,120});
        desenhar_textura_em(sprites.herois[h->classe],(Rectangle){x-84,228,168,168},WHITE);
        seta(x-144,299,-1);
        seta(x+144,299,1);
        centro(classes[h->classe],x,403,25,WHITE);
        centro(TextFormat("%d PV",jogo_vida_inicial(h->classe, eh_sereno)),x,435,17,ouro);
        moldura(campo,noite,*foco_heroi==i ? ouro : bronze);
        if (*foco_heroi == i) anel_foco(campo);
        int tam = 23;
        while (tam>12 && medir_texto(h->nome,tam)>320) tam--;
        if (*h->nome) centro(h->nome,x,516-tam/2,tam,WHITE);
        else centro("Digite o nome",x,506,20,ac.alto_contraste ? cinza : (Color){160,169,190,255});
        if (*foco_heroi==i && (ac.reduzir_movimento || GetTime()-(int)GetTime()<0.55)) {
            int desloc = *h->nome ? medir_texto(h->nome,tam)/2+4 : -medir_texto("Digite o nome",20)/2-6;
            DrawRectangle(x+desloc,504,2,24,ouro);
        }
    }
    bool ok = equipe_valida(e);
    texto_curto(erro ? "Falha ao iniciar. Tente novamente." : "Tab / Shift+Tab muda o herói   /   Setas trocam a classe   /   F5 troca o modo   /   Enter inicia",640,562,16,1180,erro ? RED : cinza);
    Rectangle iniciar = {460,596,360,60};
    moldura(iniciar,!ok ? noite : (!interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(),iniciar)) ? RAYWHITE : ouro,bronze);
    centro(ok ? (eh_sereno ? "Iniciar Modo Sereno" : "Iniciar Modo Clássico") : "Preencha os três nomes",640,616,21,ok ? noite : cinza);
    bool confirmar_equipe = !interacao_bloqueada && (clique(iniciar) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER));
    if (confirmar_equipe && !ok) {
        for (int i = 0; i < MAX_JOGADORES; i++) {
            const char *s = e->heroi[i].nome;
            while (*s == ' ') s++;
            if (!*s) { *foco_heroi = i; break; }
        }
        narrar(true, "Preencha o nome dos três heróis antes de iniciar. Herói %d está vazio.", *foco_heroi + 1);
        forcar_legenda();
    }
    if (confirmar_equipe && ok) {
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

static void acrescentar(char *buf, size_t tam, const char *fmt, ...) {
    size_t usado = strlen(buf);
    if (usado + 1 >= tam) return;
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf + usado, tam - usado, fmt, args);
    va_end(args);
}

static void descrever_condicoes(const Personagem *p, char *buf, size_t tam) {
    if (!p) return;
    for (int k = 0; k < TOTAL_EFEITOS; k++) {
        if (p->status[k]) acrescentar(buf, tam, ", %s %d", nome_condicao(k), p->status[k]);
    }
}

static void narrar_alvo(const Jogo *j, const Personagem *p) {
    if (!p) return;
    char msg[NARRACAO_TAM] = {0};
    acrescentar(msg, sizeof msg, "Alvo: %s, %d de %d de vida", p->nome, p->vida, p->vida_max);
    descrever_condicoes(p, msg, sizeof msg);
    if (!p->jogavel && p->vivo && p->intencao) {
        if (p->area_prevista)
            acrescentar(msg, sizeof msg, ". Próximo golpe: %s, %d em todos", p->intencao, p->dano_previsto);
        else if (p->alvo_previsto >= 0 && p->alvo_previsto < j->batalha.quantidade_jogadores)
            acrescentar(msg, sizeof msg, ". Próximo golpe: %s, %d em %s",
                        p->intencao, p->dano_previsto, j->batalha.jogadores[p->alvo_previsto].nome);
    }
    acrescentar(msg, sizeof msg, ".");
    narrar(true, "%s", msg);
}

static void narrar_mao(Jogo *j, bool interromper) {
    Personagem *atual = jogo_personagem_atual(j);
    int ids[CARTAS_MAO];
    int n = jogo_obter_mao_atual(j, ids);
    if (!atual || !n) return;
    char msg[NARRACAO_TAM] = {0};
    acrescentar(msg, sizeof msg, "Cartas de %s: ", atual->nome);
    for (int i = 0; i < n; i++) {
        Carta c = carta_do_heroi(j, atual, ids[i]);
        const char *tipo = c.tipo == 'C' ? "cura" : c.area ? "área" : "dano";
        acrescentar(msg, sizeof msg, "%s%d %s, %s %d", i ? "; " : "", i + 1, c.nome, tipo, c.efeito);
    }
    acrescentar(msg, sizeof msg, ".");
    narrar(interromper, "%s", msg);
}

static void narrar_inimigos(const Jogo *j) {
    char msg[NARRACAO_TAM] = {0};
    acrescentar(msg, sizeof msg, "Inimigos: ");
    int vivos = 0;
    for (int i = 0; i < j->batalha.quantidade_inimigos; i++) {
        const Personagem *p = &j->batalha.inimigos[i];
        if (!p->vivo) continue;
        if (vivos++) acrescentar(msg, sizeof msg, "; ");
        acrescentar(msg, sizeof msg, "%s %d de %d", p->nome, p->vida, p->vida_max);
        descrever_condicoes(p, msg, sizeof msg);
        if (p->intencao) {
            if (p->area_prevista)
                acrescentar(msg, sizeof msg, ", prepara %s %d em todos", p->intencao, p->dano_previsto);
            else if (p->alvo_previsto >= 0 && p->alvo_previsto < j->batalha.quantidade_jogadores)
                acrescentar(msg, sizeof msg, ", prepara %s %d em %s",
                            p->intencao, p->dano_previsto, j->batalha.jogadores[p->alvo_previsto].nome);
        }
    }
    if (!vivos) acrescentar(msg, sizeof msg, "nenhum restante");
    acrescentar(msg, sizeof msg, ".");
    narrar(true, "%s", msg);
    forcar_legenda();
}

static void narrar_resumo_combate(Jogo *j) {
    char msg[NARRACAO_TAM] = {0};
    Personagem *atual = jogo_personagem_atual(j);
    if (atual) acrescentar(msg, sizeof msg, "Vez de %s. ", atual->nome);
    acrescentar(msg, sizeof msg, "Heróis: ");
    for (int i = 0; i < MAX_JOGADORES; i++) {
        const Personagem *p = &j->batalha.jogadores[i];
        if (i) acrescentar(msg, sizeof msg, ", ");
        if (!p->vivo) acrescentar(msg, sizeof msg, "%s derrotado", p->nome);
        else {
            acrescentar(msg, sizeof msg, "%s %d de %d", p->nome, p->vida, p->vida_max);
            descrever_condicoes(p, msg, sizeof msg);
        }
    }
    acrescentar(msg, sizeof msg, ". Inimigos: ");
    int vivos = 0;
    for (int i = 0; i < j->batalha.quantidade_inimigos; i++) {
        const Personagem *p = &j->batalha.inimigos[i];
        if (!p->vivo) continue;
        if (vivos++) acrescentar(msg, sizeof msg, ", ");
        acrescentar(msg, sizeof msg, "%s %d de %d", p->nome, p->vida, p->vida_max);
        if (p->intencao) acrescentar(msg, sizeof msg, " (%s %d)", p->intencao, p->dano_previsto);
    }
    acrescentar(msg, sizeof msg, ".");
    narrar(true, "%s", msg);
    forcar_legenda();
}

static void narrar_acao(const Jogo *j) {
    const Acao *a = &j->acao;
    if (!a->ator) return;
    const char *hab = "ataque";
    Carta usada = {0};
    if (a->habilidade != SOCO) {
        usada = carta_do_heroi(j, a->ator, a->habilidade);
        hab = usada.nome;
    } else if (a->nome_inimigo) {
        hab = a->nome_inimigo;
    }
    char msg[NARRACAO_TAM] = {0};
    acrescentar(msg, sizeof msg, "%s usou %s", a->ator->nome, hab);
    const Personagem *derrotados[12];
    int qtd_derrotados = 0;
    for (int i = 0; i < a->quantidade; i++) {
        Evento e = a->eventos[i];
        if (!e.alvo) continue;
        acrescentar(msg, sizeof msg, "%s", i == 0 ? ": " : "; ");
        if (e.cor == GELO) {
            acrescentar(msg, sizeof msg, "%s congelado", e.alvo->nome);
        } else if (e.cor == IMUNE) {
            acrescentar(msg, sizeof msg, "%s imune ao gelo", e.alvo->nome);
        } else if (e.cor == QUEBROU || e.cor == BLOQUEADO) {
            acrescentar(msg, sizeof msg, "%s bloqueou %d", e.alvo->nome, e.valor);
        } else if (e.cor == ESCUDO && a->habilidade != FORTALEZA) {
            acrescentar(msg, sizeof msg, "%s ganhou %d de escudo", e.alvo->nome, e.valor);
        } else if (e.valor > 0) {
            acrescentar(msg, sizeof msg, "%s recuperou %d de vida", e.alvo->nome, e.valor);
        } else if (e.valor < 0) {
            acrescentar(msg, sizeof msg, "%s sofreu %d de dano", e.alvo->nome, -e.valor);
        }
        if (!e.alvo->vivo) {
            bool ja = false;
            for (int k = 0; k < qtd_derrotados; k++) if (derrotados[k] == e.alvo) ja = true;
            if (!ja && qtd_derrotados < 12) {
                derrotados[qtd_derrotados++] = e.alvo;
                acrescentar(msg, sizeof msg, ", derrotado");
            }
        }
    }
    acrescentar(msg, sizeof msg, ".");
    narrar(false, "%s", msg);
}

/* Mesmo efeito do clique na carta: seleciona ou desmarca. */
static void alternar_carta(Jogo *j, Painel *ui, int pos) {
    ui->selecionada = ui->selecionada == pos ? 0 : pos;
    Carta c;
    if (!carta_selecionada(j, ui, &c)) {
        ui->alvo = -1;
        narrar(true, "Seleção cancelada.");
        return;
    }
    Personagem *atual = jogo_personagem_atual(j);
    if (ui->alvo < 0 || ui->alvo >= total_do_lado(j, c) ||
        !alvo_valido_carta(c, atual, alvo_do_lado(j, c, ui->alvo)))
        ui->alvo = proximo_alvo(j, c, atual, -1, 1);
    const char *tipo = c.tipo == 'C' ? "cura" : c.area ? "área" : "dano";
    char msg[NARRACAO_TAM] = {0};
    acrescentar(msg, sizeof msg, "Carta %d: %s, %s %d. %s", pos, c.nome, tipo, c.efeito, c.descricao);
    if (c.area) {
        acrescentar(msg, sizeof msg, " Alvo: todos os inimigos.");
    } else if (ui->alvo >= 0) {
        const Personagem *al = alvo_do_lado(j, c, ui->alvo);
        acrescentar(msg, sizeof msg, " Alvo: %s, %d de %d de vida.", al->nome, al->vida, al->vida_max);
    }
    narrar(true, "%s", msg);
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
    narrar_acao(j);
    ui->selecionada = 0;
    ui->restante = DURACAO;
    return true;
}

/* 1, 2, 3 escolhem a carta; repetir o número, Enter ou Espaço confirmam. Tab e setas trocam o alvo.
   R lê o resumo do combate, H lê as cartas da mão e I lê os inimigos. */
static void entrada_teclado(Jogo *j, Painel *ui, int n) {
    if (IsKeyPressed(KEY_R)) { narrar_resumo_combate(j); return; }
    if (IsKeyPressed(KEY_H)) { narrar_mao(j, true); forcar_legenda(); return; }
    if (IsKeyPressed(KEY_I)) { narrar_inimigos(j); return; }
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
        if (novo >= 0) {
            ui->alvo = novo;
            if (c.area) narrar(true, "Alvo: todos os inimigos.");
            else narrar_alvo(j, alvo_do_lado(j, c, ui->alvo));
        }
    } else if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE)) && ui->alvo >= 0) {
        confirmar_alvo(j, ui, ui->alvo);
    }
}

static void entrada(Jogo *j, Painel *ui) {
    int ids[CARTAS_MAO];
    int n=jogo_obter_mao_atual(j,ids);
    entrada_teclado(j, ui, n);
    if (ui->restante > 0) return;
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        if (ui->selecionada) narrar(true, "Seleção cancelada.");
        ui->selecionada=0; ui->alvo=-1;
    }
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
        if (ativa && ui->teclado) anel_foco(r);
        desenhar_textura_em(arte>=0?sprites.especiais[arte]:sprites.cartas[id],(Rectangle){x-56,r.y+9,112,112},WHITE);
        // Número do atalho no canto da carta
        Rectangle tecla = {r.x + 8, r.y + 8, 24, 24};
        DrawRectangleRec(tecla, ativa ? ouro : noite);
        DrawRectangleLinesEx(tecla, 2, ouro);
        centro(TextFormat("%d", i + 1), r.x + 20, r.y + 11, 15, ativa ? noite : WHITE);
        int tam=18;
        while (tam>9 && medir_texto(c.nome,tam)>134) tam--;
        centro(c.nome,x,r.y+129,tam,ouro);
        const char *tipo=c.tipo=='C' ? "Cura +" : c.area ? "Área " : "Dano ";
        Color cor_efeito = c.tipo=='C' ? (acess.daltonismo ? cor_lado(true, 1) : cores[ARQUEIRO]) : WHITE;
        centro(TextFormat("%s%d",tipo,c.efeito),x,r.y+154,16,cor_efeito);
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
        DrawRectangle(430,468,420,34,noite);
        DrawRectangleLinesEx((Rectangle){430,468,420,34},1,bronze);
        texto_curto("Clique ou tecle 1, 2, 3  /  R: resumo  /  F1: ajuda",640,476,16,404,WHITE);
    }
}

static void desenhar_arena(Jogo *j,Painel *ui) {
    bool animando=ui->restante>0;
    Personagem *atual=animando ? j->acao.ator : jogo_personagem_atual(j);
    float t=progresso(ui);
    int tremor=animando && j->acao.habilidade==TERREMOTO && !acess_atual().reduzir_movimento ? (int)(6*sinf(t*64)*(1-t)) : 0;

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
    const char *cab = j->campanha
        ? (j->modo_sereno ? TextFormat("SERENO  /  %s  %d / 5",niveis[j->nivel].nome,j->combate_atual)
                          : TextFormat("%s   %d / 5",niveis[j->nivel].nome,j->combate_atual))
        : TextFormat("COMBATE   %d / %d",j->combate_atual,NUM_COMBATES);
    texto_curto(cab,640,28,17,396,ouro);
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
typedef enum { MENU, INSTRUCOES, PLACAR, ACESSIBILIDADE, EQUIPE, MAPA, POUSO, PARTIDA, SAIR } Tela;

static void linha_resumo(const char *rotulo, const char *valor, int y) {
    desenhar_texto(rotulo,368,y,21,cinza);
    desenhar_texto(valor,912-medir_texto(valor,21),y,21,ouro);
    DrawRectangle(368,y+29,544,1,(Color){153,119,78,120});
}

/* Fim da campanha: mostra o resumo, a pontuação adaptada ao modo e o duelo Clássico × Sereno. */
static void tela_final(const Jogo *j, bool derrota) {
    const Estatisticas *s = jogo_obter_estatisticas(j);
    ModoJogo modo = j->modo_sereno ? MODO_SERENO : MODO_CLASSICO;
    int vivos = jogo_contar_sobreviventes(j);
    DetalhePontos det_pts = placar_detalhar_pontos(modo, s->fases, s->turnos, vivos, s->cura_total);
    moldura((Rectangle){310,64,660,578},noite,ouro);
    centro(derrota ? "Derrota" : "Vitória!",640,84,42,ouro);
    texto_curto(TextFormat("%s  /  Resumo da campanha", placar_nome_modo(modo)),640,136,18,600,WHITE);
    linha_resumo("Fases vencidas",TextFormat("%d / %d",s->fases,RECORDE_MAX_FASES),170);
    linha_resumo("Turnos jogados",TextFormat("%d",s->turnos),208);
    linha_resumo("Dano causado",TextFormat("%d",s->dano_total),246);
    linha_resumo("Cura total",TextFormat("%d",s->cura_total),284);
    int m = estatisticas_melhor_heroi(s);
    linha_resumo("Mais dano",m < 0 ? "-" : TextFormat("%s (%d)", j->batalha.jogadores[m].nome, s->dano_heroi[m]),322);
    linha_resumo("Pontuação do desafio",TextFormat("%d pts",det_pts.total),360);
    const char *comp_pts = modo == MODO_SERENO
        ? TextFormat("Progresso +%d  /  Sobreviventes +%d  /  Cuidado +%d (sem pressa)",
                     det_pts.progresso, det_pts.sobreviventes, det_pts.estilo)
        : TextFormat("Progresso +%d  /  Rapidez +%d  /  Sobreviventes +%d",
                     det_pts.progresso, det_pts.estilo, det_pts.sobreviventes);
    texto_curto(comp_pts,640,400,15,612,cinza);

    // Comparação direta com o outro modo no Desafio Clássico × Sereno
    Rectangle caixa_duelo = {354, 434, 572, 96};
    moldura(caixa_duelo, noite, bronze);
    centro("Desafio Clássico × Sereno", 640, 444, 18, ouro);
    char duelo[192];
    placar_comparar_partida(&placar, modo, det_pts.total, duelo, sizeof duelo);
    paragrafo_centro(duelo, 640, 470, 16, 540, 20, WHITE);

    if (bateu_placar || bateu_recorde)
        centro(bateu_placar ? TextFormat("Novo recorde no %s!", placar_nome_modo(modo)) : "Novo recorde!", 640, 544, 22, ouro);
    texto_curto("Clique ou tecle Enter para voltar ao menu",640,590,20,600,WHITE);
}

static void titulo(void) {
    const char *nome = "MANJUBA";
    int tam = 74;
    float esp = 6.0f;
    int x = 285 - medir_texto_espacado(nome, tam, esp) / 2;
    int y = 148;
    desenhar_texto_espacado(nome, x + 6, y + 8, tam, esp, (Color){20, 15, 22, 255});
    desenhar_texto_espacado(nome, x + 3, y + 4, tam, esp, (Color){127, 74, 41, 255});
    desenhar_texto_espacado(nome, x, y, tam, esp, ouro);
    for (int d = -1; d <= 1; d += 2) {
        DrawRectangle(d < 0 ? 104 : 339, 248, 127, 2, bronze);
        DrawRectangle(d < 0 ? 231 : 303, 248, 36, 2, ouro);
    }
    DrawRectanglePro((Rectangle){285, 249, 14, 14}, (Vector2){7, 7}, 45, ouro);
}

/* k: índice de foco do botão (-1 = sem foco próprio). */
static bool botao_base(Rectangle r,const char *texto,bool destaque,int k) {
    bool teclado=foco_em(k);
    bool sobre=teclado || (!interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(),r));
    Color fundo=destaque ? (sobre?RAYWHITE:ouro) : (sobre?(Color){59,54,54,255}:noite);
    moldura(r,fundo,sobre?ouro:bronze);
    int tam = 24;
    while (tam > 14 && medir_texto(texto, tam) > (int)r.width - 24) tam--;
    centro(texto,r.x+r.width/2,r.y+r.height/2-tam/2,tam,destaque?noite:ouro);
    if(sobre) {
        int x=r.x-24,y=r.y+r.height/2;
        for(int i=0;i<4;i++) DrawRectangle(x+i*4,y-14+4*i,4,28-8*i,ouro);
    }
    if(teclado) anel_foco(r);
    return clique(r) || foco_ativou(k);
}

static bool botao_rotulado(Rectangle r,const char *texto,bool destaque,const char *rotulo) {
    return botao_base(r,texto,destaque,foco_registrar(TextFormat("%s, botão",rotulo)));
}

static bool botao_menu(Rectangle r,const char *texto,bool destaque) {
    return botao_rotulado(r,texto,destaque,texto);
}

static void fundo_menu_cena(void) {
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
        int alpha=x<104 ? veu(196) : (180-x)*veu(196)/76;
        DrawRectangle(x,0,1,180,(Color){9,12,22,alpha});
    }
    EndTextureMode();
    DrawTexturePro(sprites.mundo.texture,(Rectangle){0,0,320,-180},
        (Rectangle){0,0,1280,720},(Vector2){0,0},0,WHITE);
}

static void linha_cartao_placar(int x, int larg, int y, const char *rotulo, const char *valor) {
    desenhar_texto(rotulo, x + 22, y, 17, cinza);
    desenhar_texto(valor, x + larg - 22 - medir_texto(valor, 17), y, 17, WHITE);
    DrawRectangle(x + 22, y + 25, larg - 44, 1, (Color){153,119,78,100});
}

static bool desenhar_placar(void) {
    fundo_menu_cena();
    DrawRectangle(0,0,WINDOW_WIDTH,WINDOW_HEIGHT,(Color){9,12,22,veu(148)});
    moldura((Rectangle){96,34,1088,618},noite,ouro);
    centro("Desafio Clássico × Sereno",640,52,34,ouro);
    texto_curto("Cada modo pontua no seu ritmo  /  Compare resultados com amigos e família!",640,94,16,1020,WHITE);

    char resumo[200];
    placar_resumo_duelo(&placar, resumo, sizeof resumo);
    Rectangle faixa = {138, 126, 1004, 46};
    moldura(faixa, noite, ouro);
    texto_curto(resumo, 640, 139, 18, 970, ouro);

    int diff = 0;
    int lider = placar_lider(&placar, &diff);
    (void)diff;

    for (int m = 0; m < TOTAL_MODOS; m++) {
        ModoJogo modo = (ModoJogo)m;
        const RegistroModo *r = &placar.melhor[m];
        bool tem = r->fases > 0 && r->pontos > 0;
        bool eh_lider = (lider == m);
        int cx = 138 + m * 524;
        Rectangle card = {(float)cx, 188, 480, 376};
        char fala[NARRACAO_TAM];
        if (tem) {
            snprintf(fala, sizeof fala, "%s%s: melhor pontuação %d pontos, equipe %s, %d de %d fases, %d turnos, %d sobreviventes, %d de cura. Foco: %s.",
                     placar_nome_modo(modo), eh_lider ? " (líder)" : "", r->pontos, r->equipe,
                     r->fases, RECORDE_MAX_FASES, r->turnos, r->sobreviventes, r->cura_total, placar_foco_modo(modo));
        } else {
            snprintf(fala, sizeof fala, "%s: ainda sem registro. Foco: %s.", placar_nome_modo(modo), placar_foco_modo(modo));
        }
        int kf = foco_registrar(fala);
        bool teclado = foco_em(kf);
        moldura(card, noite, eh_lider || teclado ? ouro : bronze);
        if (teclado) anel_foco(card);

        centro(placar_nome_modo(modo), cx + 240, 204, 24, ouro);
        if (eh_lider) {
            Rectangle selo = {(float)(cx + 380), 202, 82, 26};
            DrawRectangleRec(selo, ouro);
            centro("LÍDER", cx + 421, 206, 15, noite);
        }
        if (tem) {
            centro(TextFormat("%d pts", r->pontos), cx + 240, 244, 34, WHITE);
            texto_curto(TextFormat("Equipe: %s", r->equipe), cx + 240, 290, 17, 436, ouro);
            linha_cartao_placar(cx, 480, 328, "Fases vencidas", TextFormat("%d / %d", r->fases, RECORDE_MAX_FASES));
            if (modo == MODO_SERENO) {
                linha_cartao_placar(cx, 480, 362, "Sobreviventes", TextFormat("%d / 3", r->sobreviventes));
                linha_cartao_placar(cx, 480, 396, "Cuidado (cura)", TextFormat("%d PV", r->cura_total));
                linha_cartao_placar(cx, 480, 430, "Turnos (sem penalidade)", TextFormat("%d", r->turnos));
            } else {
                linha_cartao_placar(cx, 480, 362, "Turnos (rapidez)", TextFormat("%d", r->turnos));
                linha_cartao_placar(cx, 480, 396, "Sobreviventes", TextFormat("%d / 3", r->sobreviventes));
                linha_cartao_placar(cx, 480, 430, "Dano causado", TextFormat("%d", r->dano_total));
            }
            texto_curto(TextFormat("Campanhas registradas: %d", placar.partidas[m]), cx + 240, 474, 15, 436, cinza);
        } else {
            centro("Sem pontuação ainda", cx + 240, 304, 22, cinza);
            paragrafo_centro(modo == MODO_SERENO
                ? "Jogue no Modo Sereno (texto maior, ritmo calmo e +25% PV) para registrar sua marca!"
                : "Jogue no Modo Clássico para registrar sua marca de rapidez e precisão!",
                cx + 240, 350, 16, 420, 22, WHITE);
        }
        DrawRectangle(cx + 22, 506, 436, 1, bronze);
        texto_curto(placar_foco_modo(modo), cx + 240, 520, 15, 444, ouro);
    }

    return botao_menu((Rectangle){479, 580, 322, 54}, "Voltar", true);
}

static bool painel_acessibilidade(bool sobreposto) {
    if (sobreposto) {
        DrawRectangle(0,0,WINDOW_WIDTH,WINDOW_HEIGHT,(Color){9,12,22,veu(196)});
    } else {
        fundo_menu_cena();
        DrawRectangle(0,0,WINDOW_WIDTH,WINDOW_HEIGHT,(Color){9,12,22,veu(140)});
    }
    moldura((Rectangle){150,40,980,618},noite,ouro);
    centro("Acessibilidade",640,56,36,ouro);
    texto_curto("F1: Ajuda   /   F2: Voz   /   F3: Contraste   /   F4: Legendas",640,100,16,920,cinza);
    int destaque = -1;
    for (int i = 0; i < TOTAL_OPCOES; i++) {
        OpcaoAcessibilidade op = (OpcaoAcessibilidade)i;
        Rectangle linha = {190, 134 + i * 52, 900, 44};
        const char *rotulo = acessibilidade_rotulo(op);
        const char *valor = acessibilidade_valor(&acess, op);
        const char *desc = acessibilidade_descricao(op);
        int k = foco_registrar(TextFormat("%s: %s. %s", rotulo, valor, desc));
        bool teclado = foco_em(k);
        bool hover = !interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(), linha);
        if (teclado || hover) destaque = i;
        bool ativo = (op == OPCAO_RITMO) ? (acess.ritmo != RITMO_NORMAL) : (strcmp(valor, "Ligado") == 0);
        moldura(linha, hover || teclado ? (Color){40,42,56,255} : noite, hover || teclado ? ouro : bronze);
        if (teclado) anel_foco(linha);
        desenhar_texto(rotulo, 214, (int)linha.y + 11, 20, WHITE);
        Rectangle selo = {892, linha.y + 6, 178, 32};
        DrawRectangleRec(selo, ativo ? ouro : (Color){36,38,48,255});
        DrawRectangleLinesEx(selo, 2, ativo ? ouro : bronze);
        centro(valor, (int)(selo.x + selo.width / 2), (int)selo.y + 7, 17, ativo ? noite : cinza);
        if (clique(linha) || foco_ativou(k)) {
            acessibilidade_alternar(&acess, op);
            acessibilidade_salvar(ACESSIBILIDADE_ARQUIVO, acess);
            aplicar_tema();
            const char *novo = acessibilidade_valor(&acess, op);
            if (op == OPCAO_NARRACAO && acess.narracao && !narracao_disponivel()) {
                narrar(true, "%s: %s. Nenhum sintetizador encontrado no sistema; use Legendas.", rotulo, novo);
            } else {
                narrar(true, "%s: %s.", rotulo, novo);
            }
            forcar_legenda();
        }
    }
    Rectangle caixa_desc = {190, 506, 900, 62};
    moldura(caixa_desc, noite, bronze);
    if (destaque >= 0) {
        OpcaoAcessibilidade op = (OpcaoAcessibilidade)destaque;
        if (op == OPCAO_NARRACAO && !narracao_disponivel())
            paragrafo_centro("Sem sintetizador de voz no sistema (ex.: espeak-ng no Linux). Ative Legendas para ler tudo na tela.", 640, 514, 16, 868, 22, ouro);
        else
            paragrafo_centro(acessibilidade_descricao(op), 640, 514, 17, 868, 22, WHITE);
    } else {
        centro("Dica: o Modo Sereno (ao clicar em Jogar) ativa conforto visual e ritmo calmo automaticamente.", 640, 528, 16, cinza);
    }
    return botao_menu((Rectangle){479, 584, 322, 54}, "Voltar", true);
}

static Tela menu_inicial(Tela tela) {
    if (tela == ACESSIBILIDADE) {
        return painel_acessibilidade(false) ? MENU : ACESSIBILIDADE;
    }
    if (tela == PLACAR) {
        return desenhar_placar() ? MENU : PLACAR;
    }
    fundo_menu_cena();
    if (tela==INSTRUCOES) {
        moldura((Rectangle){54,66,668,584},noite,bronze);
        centro("Como jogar",388,98,36,ouro);
        const char *passos[]={
            "Monte seu trio","Escolha Modo Clássico ou Sereno (F5), classes e nomes.",
            "Use suas cartas","Clique ou tecle 1, 2 ou 3. Tab e setas trocam o alvo.",
            "Confirme ou consulte","Enter confirma, Esc pausa. R: resumo, H: mão, I: inimigos.",
            "Acessibilidade","F1: ajuda  /  F2: voz  /  F3: contraste  /  F4: legendas."
        };
        for(int i=0;i<4;i++) {
            desenhar_texto(passos[2*i],86,166+86*i,21,ouro);
            int tam = 17;
            while (tam > 11 && medir_texto(passos[2*i+1], tam) > 604) tam--;
            desenhar_texto(passos[2*i+1],86,198+86*i,tam,WHITE);
        }
        texto_curto("Botão direito ou Esc cancela a seleção da carta ou volta.",388,522,16,604,ouro);
        if(botao_menu((Rectangle){227,562,322,58},"Voltar",true)) return MENU;
    } else {
        titulo();
        if(botao_menu((Rectangle){104,288,362,62},"Jogar",true)) return EQUIPE;
        if(botao_menu((Rectangle){104,362,362,52},"Placar Clássico × Sereno",false)) return PLACAR;
        if(botao_menu((Rectangle){104,426,362,52},"Como jogar",false)) return INSTRUCOES;
        if(botao_menu((Rectangle){104,490,362,52},"Acessibilidade",false)) return ACESSIBILIDADE;
        if(botao_menu((Rectangle){104,554,362,52},"Sair",false)) return SAIR;
        char resumo[160];
        bool tem_duelo = placar.melhor[MODO_CLASSICO].fases > 0 || placar.melhor[MODO_SERENO].fases > 0;
        if (tem_duelo) {
            placar_resumo_duelo(&placar, resumo, sizeof resumo);
            texto_curto(resumo,285,618,17,450,ouro);
        } else {
            const char *txt = recorde.fases == 0 ? "Sem recorde ainda" :
                recorde.fases == RECORDE_MAX_FASES ?
                    TextFormat("Recorde: campanha completa em %d turnos", recorde.turnos) :
                    TextFormat("Recorde: %d de %d fases em %d turnos", recorde.fases, RECORDE_MAX_FASES, recorde.turnos);
            texto_curto(txt,285,618,18,440,recorde.fases ? ouro : cinza);
        }
        texto_curto("Setas/Tab + Enter  /  F2: Voz  /  F3: Contraste",285,646,15,460,cinza);
    }
    return tela;
}

static void fundo_mapa(Texture2D fundo) {
    desenhar_textura_em(fundo,(Rectangle){0,0,1280,720},WHITE);
    DrawRectangle(0,0,1280,720,(Color){9,13,23,veu(175)});
}

static bool desenhar_mapa(const Jogo *j, NivelId *escolhido) {
    static const Vector2 pontos[TOTAL_NIVEIS]={
        [CLAREIRA]={119,237},[FLORESTA]={325,177},[RUINAS]={325,297},
        [ACAMPAMENTO]={539,237},[PANTANO]={755,177},[TORRE]={755,297},
        [NIVEL_FORTALEZA]={965,237},[TRONO]={1161,237}
    };
    fundo_mapa(sprites.background);
    centro("A estrada até a fortaleza",640,36,38,ouro);
    centro("Escolha o próximo destino (setas ou clique, Enter confirma)",640,91,18,WHITE);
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
        centro(fase->nome,x,y-8,fonte,livre?noite:aqui?ouro:cinza);
        if(aqui) centro("VOCÊ",x,y-48,15,ouro);
        if(!livre) continue;
        char lista[160]={0};
        if (n == ACAMPAMENTO) {
            snprintf(lista, sizeof lista, "Descanso da equipe e especialização");
        } else {
            const char *nomes[]={"Errante","Lanceiro","Xamã","Ogro"};
            for(int k=0;k<fase->quantidade;k++) {
                int pos=strlen(lista);
                snprintf(lista+pos,sizeof lista-pos,"%s%s (%d)",k?"  /  ":"",nomes[fase->tipos[k]],fase->vida[k]);
            }
        }
        int kf = foco_registrar(TextFormat("%s: %s. Entrar, botão", fase->nome, lista));
        bool teclado = foco_em(kf);
        int cx=qtd==1?640:365+550*ordem++;
        Rectangle painel={cx-244,364,488,294};
        bool sobre=teclado || (!interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(),painel));
        moldura(painel,noite,sobre?ouro:bronze);
        if (teclado) anel_foco(painel);
        desenhar_textura_em(sprites.fases[n],(Rectangle){cx-232,376,464,140},WHITE);
        centro(fase->nome,cx,527,23,ouro);
        if(n==ACAMPAMENTO) centro("Descanso da equipe",cx,561,17,WHITE);
        else texto_curto(lista,cx,561,16,460,WHITE);
        bool entrar=botao_base((Rectangle){cx-130,594,260,52},"Entrar",true,-1);
        if(!clicou && (entrar || clique(painel) || clique(no) || foco_ativou(kf))) {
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
    if (acess.alto_contraste) DrawRectangle(0,0,1280,720,(Color){6,9,16,180});
    if (escolha->heroi<0) {
        moldura((Rectangle){280,26,720,108},noite,bronze);
        centro("Acampamento",640,42,32,ouro);
        centro("Escolha um herói para se especializar nesta viagem.",640,91,19,WHITE);
        EventoPouso ev = POUSO_NADA;
        for(int i=0;i<3;i++) {
            const Personagem *p=&j->batalha.jogadores[i];
            int x=250+i*390;
            Rectangle slot={x-180,408,360,166};
            bool livre=p->vivo && !p->caminho;
            int kf = livre ? foco_registrar(TextFormat("%s, %s, %d de %d de vida. Ver caminhos, botão",
                                                       p->nome, classes[p->classe], p->vida, p->vida_max)) : -1;
            bool teclado = foco_em(kf);
            bool hover = !interacao_bloqueada && livre && CheckCollisionPointRec(GetMousePosition(),slot);
            moldura(slot,noite,teclado || hover ? ouro : bronze);
            if (teclado) anel_foco(slot);
            desenhar_textura_em(sprites.herois[p->classe],(Rectangle){x-162,432,118,118},livre?WHITE:GRAY);
            texto_curto(p->nome,x+58,430,20,195,ouro);
            centro(classes[p->classe],x+58,464,18,WHITE);
            centro(TextFormat("%d / %d PV",p->vida,p->vida_max),x+58,496,16,WHITE);
            centro(livre?"Ver caminhos":"Indisponível",x+58,533,17,livre?ouro:cinza);
            if(ev == POUSO_NADA && livre && (clique(slot) || foco_ativou(kf))) {
                *heroi_clicado = i;
                ev = POUSO_ABRIR_HEROI;
            }
        }
        moldura((Rectangle){265,598,750,58},noite,bronze);
        centro(TextFormat("Descanso: até %d PV para cada sobrevivente após a escolha.", jogo_cura_acampamento(j)),640,618,18,WHITE);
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
        Rectangle painel={x-288,108,576,454};
        int id0 = p->classe*5;
        int id1 = p->classe*5 + (p->classe==GUERREIRO?3:1);
        Carta c0 = carta_do_heroi(j, &previa, id0);
        Carta c1 = carta_do_heroi(j, &previa, id1);
        int kf = foco_registrar(TextFormat("%s: %s. Cartas: %s (%d) e %s (%d). %s",
            nome_caminho(c), resumo_caminho(c), c0.nome, c0.efeito, c1.nome, c1.efeito,
            escolha->opcao==c ? "Selecionado" : "Enter para selecionar"));
        bool teclado = foco_em(kf);
        bool hover=!interacao_bloqueada && CheckCollisionPointRec(GetMousePosition(),painel);
        if(clique(painel) || foco_ativou(kf)) {
            escolha->opcao=c;
            narrar(true, "%s selecionado. Navegue até Confirmar e descansar para concluir.", nome_caminho(c));
        }
        moldura(painel,noite,escolha->opcao==c || hover || teclado ? ouro:bronze);
        if (teclado) anel_foco(painel);
        centro(nome_caminho(c),x,126,27,ouro);
        desenhar_textura_em(sprites.formas[c],(Rectangle){x-74,160,148,148},WHITE);
        texto_curto(resumo_caminho(c),x,314,17,540,WHITE);
        for(int a=0;a<2;a++) {
            int id=p->classe*5+(a?(p->classe==GUERREIRO?3:1):0);
            Carta carta=carta_do_heroi(j,&previa,id);
            int y=348+a*78;
            desenhar_textura_em(sprites.especiais[variante(&previa,id)],(Rectangle){x-260,y,64,64},WHITE);
            centro(TextFormat("%s  /  %d de dano",carta.nome,carta.efeito),x+34,y+4,17,ouro);
            paragrafo_centro(carta.descricao,x+34,y+28,15,440,17,WHITE);
        }
        centro(escolha->opcao==c?"Selecionado":"Clique ou Enter para selecionar",x,518,18,escolha->opcao==c?ouro:cinza);
    }
    if(botao_menu((Rectangle){78,592,202,62},"Voltar",false)) return POUSO_VOLTAR;
    if(escolha->opcao!=BASE) {
        if(botao_menu((Rectangle){411,592,458,62},"Confirmar e descansar",true)) return POUSO_CONFIRMAR;
    } else {
        moldura((Rectangle){411,592,458,62},noite,bronze);
        centro("Selecione um caminho",640,612,20,cinza);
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

typedef enum { PAUSA_NENHUMA, PAUSA_CONTINUAR, PAUSA_ACESSIBILIDADE, PAUSA_MENU, PAUSA_SAIR } AcaoPausa;

static void controle_volume(int y) {
    int nivel = (int)roundf(audio_volume() * 10.0f);
    int antes = nivel;
    if (botao_rotulado((Rectangle){459,y,64,54},"-",false,"Diminuir volume") && nivel > 0) nivel--;
    if (botao_rotulado((Rectangle){757,y,64,54},"+",false,"Aumentar volume") && nivel < 10) nivel++;
    if (nivel != antes) {
        audio_definir_volume(nivel / 10.0f);
        narrar(true, "Volume %d por cento.", nivel * 10);
        forcar_legenda();
    }
    centro(TextFormat("Volume: %d%%", nivel * 10),640,y+4,18,acess.alto_contraste ? WHITE : bronze);
    for (int i = 0; i < 10; i++)
        DrawRectangle(546 + i * 19, y + 30, 13, 14, i < nivel ? ouro : (Color){59,54,54,255});
}

static AcaoPausa menu_pausa(void) {
    DrawRectangle(0,0,WINDOW_WIDTH,WINDOW_HEIGHT,(Color){9,12,22,veu(184)});
    moldura((Rectangle){405,74,470,574},noite,ouro);
    centro("M A N J U B A",640,94,16,acess.alto_contraste ? WHITE : bronze);
    centro("Jogo pausado",640,116,36,ouro);
    for(int d=-1;d<=1;d+=2) {
        DrawRectangle(d<0?478:692,166,110,2,bronze);
        DrawRectangle(d<0?588:658,166,34,2,ouro);
    }
    DrawRectanglePro((Rectangle){640,167,12,12},(Vector2){6,6},45,ouro);
    if(botao_menu((Rectangle){459,192,362,60},"Continuar",true)) return PAUSA_CONTINUAR;
    if(botao_menu((Rectangle){459,264,362,54},"Acessibilidade",false)) return PAUSA_ACESSIBILIDADE;
    if(botao_menu((Rectangle){459,330,362,54},"Voltar ao menu",false)) return PAUSA_MENU;
    if(botao_menu((Rectangle){459,396,362,54},"Sair",false)) return PAUSA_SAIR;
    controle_volume(472);
    texto_curto("Setas/Tab navegam  /  Enter confirma  /  Esc continua",640,564,15,436,cinza);
    texto_curto("F1: Ajuda   /   F2: Voz   /   F3: Contraste",640,594,15,436,cinza);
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
    } else if (*tela == INSTRUCOES || *tela == PLACAR || *tela == ACESSIBILIDADE) {
        *tela = MENU;
    } else if (*tela == EQUIPE) {
        *tela = MENU;
        *erro = false;
    } else if (*tela == POUSO && escolha->heroi >= 0) {
        *escolha = (EscolhaPouso){-1, BASE};
    } else if (*tela == PARTIDA && jogo_obter_estado(jogo) == JOGO_EM_ANDAMENTO &&
               ui->restante <= 0 && ui->selecionada != 0) {
        ui->selecionada = 0;
        narrar(true, "Seleção cancelada.");
    } else if (*tela == MAPA || *tela == POUSO || *tela == PARTIDA) {
        *pausado = true;
    }
}

static void desenhar_legenda(Tela tela, bool pausado, bool mostrando_resultado) {
    unsigned v = narracao_versao();
    if (v != legenda_versao) {
        legenda_versao = v;
        legenda_inicio = GetTime();
    }
    const char *texto = narracao_ultima();
    if (!texto || !*texto) return;
    double agora = GetTime();
    bool visivel = acess_atual().legendas || (agora - legenda_forcada < 4.5 && legenda_forcada > -50.0);
    if (!visivel) return;
    (void)legenda_inicio;
    Rectangle caixa = (tela == PARTIDA && !mostrando_resultado && !pausado)
        ? (Rectangle){372, 95, 536, 52}
        : (Rectangle){140, 662, 1000, 52};
    moldura(caixa, noite, ouro);
    paragrafo_centro(texto, (int)(caixa.x + caixa.width / 2), (int)caixa.y + 6, 14, (int)caixa.width - 28, 20, WHITE);
}

static void narrar_ajuda_tela(Tela tela, bool pausado, bool pausa_acess, bool mostrando_resultado, const EscolhaPouso *escolha) {
    if (pausado && pausa_acess) {
        narrar(true, "Opções de acessibilidade. Setas escolhem, Enter altera, Esc volta para a pausa.");
    } else if (pausado) {
        narrar(true, "Jogo pausado. Use as setas e Enter para escolher ou Esc para continuar.");
    } else if (tela == MENU) {
        narrar(true, "Menu principal. Use setas ou Tab para navegar, Enter para escolher. F2 liga ou desliga a voz, F3 alto contraste, F4 legendas.");
    } else if (tela == INSTRUCOES) {
        narrar(true, "Como jogar. Em combate: 1, 2 ou 3 escolhem carta, Tab e setas trocam alvo, Enter confirma, Esc cancela ou pausa, R lê o resumo, H lê a mão, I lê inimigos.");
    } else if (tela == PLACAR) {
        narrar(true, "Desafio Clássico contra Sereno. Use setas ou Tab para ouvir os dois placares e Enter ou Esc para voltar.");
    } else if (tela == ACESSIBILIDADE) {
        narrar(true, "Opções de acessibilidade. Setas escolhem uma opção, Enter altera, Esc volta ao menu.");
    } else if (tela == EQUIPE) {
        narrar(true, "Monte sua equipe. F5 alterna entre Modo Clássico e Modo Sereno. Digite o nome do herói, esquerda e direita trocam a classe, Tab muda herói, Enter inicia ou Esc volta.");
    } else if (tela == MAPA) {
        narrar(true, "Mapa da campanha. Use setas ou Tab para escolher o próximo destino, Enter para entrar, Esc para pausar.");
    } else if (tela == POUSO) {
        if (escolha->heroi < 0)
            narrar(true, "Acampamento. Use setas ou Tab para escolher um herói e Enter para ver seus caminhos. Esc pausa.");
        else
            narrar(true, "Escolha o caminho do herói. Setas navegam, Enter seleciona o caminho ou confirma, Esc volta.");
    } else if (mostrando_resultado) {
        narrar(true, "Tela de resultado. Pressione Enter, Espaço ou clique para continuar.");
    } else {
        narrar(true, "Combate. Tecle 1, 2 ou 3 para escolher carta, Tab ou setas para trocar alvo, Enter para confirmar, Esc para cancelar ou pausar. R lê resumo, H lê mão, I lê inimigos.");
    }
    forcar_legenda();
}

static void narrar_entrada_tela(const Jogo *j, Tela tela, const Equipe *equipe, int foco_heroi, ModoJogo modo, const EscolhaPouso *escolha) {
    if (tela == MENU) {
        narrar(true, "Manjuba, menu principal. Use setas ou Tab para navegar, F2 liga a narração, F1 ajuda.");
    } else if (tela == INSTRUCOES) {
        narrar(true, "Como jogar. Use 1, 2 e 3 para cartas, Tab e setas para alvos, Enter confirma, Esc pausa, R lê o resumo. Enter em Voltar ou Esc retorna ao menu.");
    } else if (tela == PLACAR) {
        char resumo[200];
        placar_resumo_duelo(&placar, resumo, sizeof resumo);
        narrar(true, "Desafio Clássico contra Sereno. %s Use as setas para ouvir os detalhes de cada modo.", resumo);
    } else if (tela == ACESSIBILIDADE) {
        narrar(true, "Opções de acessibilidade. Use as setas para navegar e Enter para alterar.");
    } else if (tela == EQUIPE) {
        int pv = jogo_vida_inicial(equipe->heroi[foco_heroi].classe, modo == MODO_SERENO);
        narrar(true, "Monte sua equipe no %s. F5 troca o modo. Herói %d: %s, %d de vida. Digite o nome, esquerda e direita trocam classe, Tab muda herói.",
               placar_nome_modo(modo), foco_heroi + 1, classes[equipe->heroi[foco_heroi].classe], pv);
    } else if (tela == MAPA) {
        int qtd = 0;
        for (int n = 0; n < TOTAL_NIVEIS; n++) qtd += !!nivel_disponivel(j->nivel, n);
        narrar(true, "Mapa da campanha. %d destino%s disponível%s. Use setas ou Tab e Enter para escolher.",
               qtd, qtd == 1 ? "" : "s", qtd == 1 ? "" : "is");
    } else if (tela == POUSO) {
        if (escolha->heroi < 0)
            narrar(true, "Acampamento. Escolha um herói para se especializar. Após a escolha, cada sobrevivente recupera até %d de vida.", jogo_cura_acampamento(j));
        else
            narrar(true, "Caminho de %s. Escolha entre dois caminhos e confirme para descansar.",
                   j->batalha.jogadores[escolha->heroi].nome);
    } else if (tela == PARTIDA) {
        narrar(true, "Combate %d em %s%s.", j->combate_atual, j->campanha ? niveis[j->nivel].nome : "Arena",
               j->modo_sereno ? ", Modo Sereno" : "");
    }
}

static void tratar_atalhos_globais(Tela tela, bool pausado, bool pausa_acess, bool mostrando_resultado, const EscolhaPouso *escolha) {
    if (IsKeyPressed(KEY_F1)) {
        narrar_ajuda_tela(tela, pausado, pausa_acess, mostrando_resultado, escolha);
    } else if (IsKeyPressed(KEY_F2)) {
        acessibilidade_alternar(&acess, OPCAO_NARRACAO);
        acessibilidade_salvar(ACESSIBILIDADE_ARQUIVO, acess);
        aplicar_tema();
        if (acess.narracao && !narracao_disponivel())
            narrar(true, "Narração por voz ligada, mas nenhum sintetizador foi encontrado. Ative Legendas com F4.");
        else
            narrar(true, "Narração por voz %s.", acess.narracao ? "ligada" : "desligada");
        forcar_legenda();
    } else if (IsKeyPressed(KEY_F3)) {
        acessibilidade_alternar(&acess, OPCAO_CONTRASTE);
        acessibilidade_salvar(ACESSIBILIDADE_ARQUIVO, acess);
        aplicar_tema();
        narrar(true, "Alto contraste %s.", acess.alto_contraste ? "ligado" : "desligado");
        forcar_legenda();
    } else if (IsKeyPressed(KEY_F4)) {
        acessibilidade_alternar(&acess, OPCAO_LEGENDAS);
        acessibilidade_salvar(ACESSIBILIDADE_ARQUIVO, acess);
        aplicar_tema();
        narrar(true, "Legendas %s.", acess.legendas ? "ligadas" : "desligadas");
        forcar_legenda();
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
    tr->progresso = acess_atual().reduzir_movimento ? 1.0f : 0.0f;
}

void loop_jogo(Jogo *jogo,bool teste){
    Equipe equipe = {{{GUERREIRO,""},{ARQUEIRO,""},{MAGO,""}}};
    int foco_heroi = 0;
    ModoJogo modo_escolhido = MODO_CLASSICO;
    EscolhaPouso escolha={-1,BASE};
    Tela tela = MENU;
    bool erro = false;
    bool pausado = false;
    bool pausa_acess = false;
    bool mostrando_resultado = false;
    Transicao transicao = {.fase = acess_atual().reduzir_movimento ? 0 : 2, .progresso = 0.0f};
    Painel ui={0};
    float timer = 0;
    Personagem *ultimo_turno_narrado = NULL;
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
    foco_reiniciar();
    narrar_entrada_tela(jogo, tela, &equipe, foco_heroi, modo_escolhido, &escolha);
    (void)mapa;
    (void)acampamento;
    while (tela!=SAIR && !WindowShouldClose()){
        audio_atualizar();
        narracao_atualizar();
        bool em_fade = transicao.fase != 0;
        tratar_atalhos_globais(tela, pausado, pausa_acess, mostrando_resultado, &escolha);
        if (!em_fade && IsKeyPressed(KEY_ESCAPE)) {
            if (pausado && pausa_acess) {
                pausa_acess = false;
                foco_reiniciar();
                narrar(true, "Jogo pausado.");
            } else if (!pausado && (tela == INSTRUCOES || tela == PLACAR || tela == ACESSIBILIDADE || tela == EQUIPE)) {
                iniciar_transicao(&transicao, TRANSICAO_TELA, MENU, TOTAL_NIVEIS, -1);
            } else if (!pausado && tela == POUSO && escolha.heroi >= 0) {
                iniciar_transicao(&transicao, TRANSICAO_HEROI_POUSO, POUSO, TOTAL_NIVEIS, -1);
            } else {
                bool estava_pausado = pausado;
                tratar_escape(jogo, &tela, &pausado, &erro, &ui, &escolha);
                if (pausado != estava_pausado) {
                    pausa_acess = false;
                    foco_reiniciar();
                    narrar(true, pausado ? "Jogo pausado." : "Jogo retomado.");
                }
            }
        }

        bool foco_ativo = !em_fade && (pausado || tela == MENU || tela == INSTRUCOES || tela == PLACAR || tela == ACESSIBILIDADE || tela == MAPA || tela == POUSO);
        foco_quadro(foco_ativo);

        BeginDrawing();

        ClearBackground(background);

        if (tela==MENU || tela==INSTRUCOES || tela==PLACAR || tela==ACESSIBILIDADE) {
            interacao_bloqueada = em_fade;
            Tela proxima = menu_inicial(tela);
            interacao_bloqueada = false;
            if (proxima != tela)
                iniciar_transicao(&transicao, TRANSICAO_TELA, proxima, TOTAL_NIVEIS, -1);
        } else if (tela==EQUIPE) {
            interacao_bloqueada = em_fade;
            if (selecionar(&equipe,&foco_heroi,&modo_escolhido,erro))
                iniciar_transicao(&transicao, TRANSICAO_INICIAR_CAMPANHA, MAPA, TOTAL_NIVEIS, -1);
            if (botao_base((Rectangle){65,602,190,56},"Voltar",false,-1))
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
                    if (jogo_eh_turno_jogador(jogo)) {
                        Personagem *atual = jogo_personagem_atual(jogo);
                        if (atual && atual != ultimo_turno_narrado) {
                            ultimo_turno_narrado = atual;
                            int ids[CARTAS_MAO];
                            int n = jogo_obter_mao_atual(jogo, ids);
                            char msg[NARRACAO_TAM] = {0};
                            acrescentar(msg, sizeof msg, "Vez de %s, %d de %d de vida. ", atual->nome, atual->vida, atual->vida_max);
                            if (n > 0) {
                                acrescentar(msg, sizeof msg, "Cartas: ");
                                for (int i = 0; i < n; i++) {
                                    Carta c = carta_do_heroi(jogo, atual, ids[i]);
                                    acrescentar(msg, sizeof msg, "%s%d %s", i ? ", " : "", i + 1, c.nome);
                                }
                                acrescentar(msg, sizeof msg, ".");
                            }
                            narrar(false, "%s", msg);
                        }
                        entrada(jogo,&ui);
                        if (ui.restante > 0) ultimo_turno_narrado = NULL;
                    } else {
                        timer+=GetFrameTime();
                        Acessibilidade ac_turno = acess_atual();
                        if (timer>=0.40f * acessibilidade_fator_ritmo(&ac_turno)) {
                            Vidas antes = guardar_vidas(jogo);
                            if (jogo_executar_turno_inimigo(jogo)) {
                                sons_da_jogada(jogo, antes);
                                narrar_acao(jogo);
                                ultimo_turno_narrado = NULL;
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
                DrawRectangle(0,0,1280,720,(Color){10,13,22,veu(148)});
                if (proximo) {
                    moldura((Rectangle){290,245,700,215},noite,ouro);
                    centro("Combate vencido!",640,289,46,ouro);
                    texto_curto("Clique ou tecle Enter para avançar",640,380,22,640,WHITE);
                } else {
                    tela_final(jogo, estado == JOGO_DERROTA);
                }
                if (!pausado && !em_fade && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || tecla_confirmar())) {
                    if (proximo) iniciar_transicao(&transicao, TRANSICAO_TELA, MAPA, TOTAL_NIVEIS, -1);
                    else iniciar_transicao(&transicao, TRANSICAO_FIM_PARTIDA, MENU, TOTAL_NIVEIS, -1);
                }
            }
        }

        if (pausado && (tela == MAPA || tela == POUSO || tela == PARTIDA)) {
            interacao_bloqueada = em_fade;
            if (pausa_acess) {
                if (painel_acessibilidade(true)) {
                    pausa_acess = false;
                    foco_reiniciar();
                    narrar(true, "Jogo pausado.");
                }
            } else {
                AcaoPausa acao = menu_pausa();
                if (acao == PAUSA_CONTINUAR) {
                    pausado = false;
                    narrar(true, "Jogo retomado.");
                } else if (acao == PAUSA_ACESSIBILIDADE) {
                    pausa_acess = true;
                    foco_reiniciar();
                    narrar(true, "Opções de acessibilidade.");
                } else if (acao == PAUSA_MENU) {
                    iniciar_transicao(&transicao, TRANSICAO_FIM_PARTIDA, MENU, TOTAL_NIVEIS, -1);
                } else if (acao == PAUSA_SAIR) {
                    iniciar_transicao(&transicao, TRANSICAO_TELA, SAIR, TOTAL_NIVEIS, -1);
                }
            }
            interacao_bloqueada = false;
        }

        desenhar_legenda(tela, pausado, mostrando_resultado);

        if (transicao.fase != 0) {
            float dt = GetFrameTime();
            if (dt <= 0.0f) dt = 1.0f / 60.0f;
            if (acess_atual().reduzir_movimento) {
                transicao.progresso = 1.0f;
            } else {
                transicao.progresso = fminf(1.0f, transicao.progresso + dt / MEIA_TRANSICAO);
                float p = transicao.progresso;
                float s = p * p * (3.0f - 2.0f * p);
                float opacidade = transicao.fase == 1 ? s : (1.0f - s);
                DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, (Color){6, 8, 14, (unsigned char)roundf(255.0f * opacidade)});
            }
            if (transicao.progresso >= 1.0f) {
                if (transicao.fase == 1) {
                    switch (transicao.tipo) {
                        case TRANSICAO_TELA:
                            tela = transicao.destino;
                            if (tela == MENU) {
                                erro = false; pausado = false; pausa_acess = false;
                                perfil_sereno_ativo = false;
                                aplicar_tema();
                            } else if (tela == EQUIPE) {
                                perfil_sereno_ativo = (modo_escolhido == MODO_SERENO);
                                aplicar_tema();
                            }
                            if (tela == MAPA) mostrando_resultado = false;
                            foco_reiniciar();
                            if (tela != SAIR) narrar_entrada_tela(jogo, tela, &equipe, foco_heroi, modo_escolhido, &escolha);
                            break;
                        case TRANSICAO_INICIAR_CAMPANHA:
                            erro = !jogo_inicializar_campanha_modo(jogo, &equipe, modo_escolhido == MODO_SERENO);
                            if (!erro) {
                                perfil_sereno_ativo = (modo_escolhido == MODO_SERENO);
                                aplicar_tema();
                                tela = MAPA;
                                escolha = (EscolhaPouso){-1, BASE};
                                mostrando_resultado = false;
                                foco_reiniciar();
                                narrar_entrada_tela(jogo, tela, &equipe, foco_heroi, modo_escolhido, &escolha);
                            }
                            ui = (Painel){0};
                            timer = 0;
                            ultimo_turno_narrado = NULL;
                            break;
                        case TRANSICAO_ENTRAR_NIVEL:
                            if (jogo_entrar_nivel(jogo, transicao.nivel)) {
                                tela = transicao.nivel == ACAMPAMENTO ? POUSO : PARTIDA;
                                mostrando_resultado = false;
                                ui = (Painel){0};
                                timer = 0;
                                ultimo_turno_narrado = NULL;
                                foco_reiniciar();
                                narrar_entrada_tela(jogo, tela, &equipe, foco_heroi, modo_escolhido, &escolha);
                            }
                            break;
                        case TRANSICAO_HEROI_POUSO:
                            escolha.heroi = transicao.heroi;
                            escolha.opcao = BASE;
                            foco_reiniciar();
                            narrar_entrada_tela(jogo, tela, &equipe, foco_heroi, modo_escolhido, &escolha);
                            break;
                        case TRANSICAO_CONFIRMAR_POUSO:
                            if (jogo_especializar(jogo, escolha.heroi, escolha.opcao) && jogo_descansar(jogo)) {
                                tela = MAPA;
                                foco_reiniciar();
                                narrar_entrada_tela(jogo, tela, &equipe, foco_heroi, modo_escolhido, &escolha);
                            }
                            break;
                        case TRANSICAO_RESULTADO:
                            mostrando_resultado = true;
                            if (jogo_obter_estado(jogo) != JOGO_VITORIA_COMBATE) {
                                const Estatisticas *s = jogo_obter_estatisticas(jogo);
                                ModoJogo modo_jogado = jogo->modo_sereno ? MODO_SERENO : MODO_CLASSICO;
                                char nome_eq[PLACAR_TAM_EQUIPE];
                                snprintf(nome_eq, sizeof nome_eq, "%.18s, %.18s, %.18s",
                                         jogo->batalha.jogadores[0].nome,
                                         jogo->batalha.jogadores[1].nome,
                                         jogo->batalha.jogadores[2].nome);
                                ultimo_registro = placar_criar_registro(modo_jogado, s->fases, s->turnos,
                                                                        jogo_contar_sobreviventes(jogo),
                                                                        s->cura_total, s->dano_total, nome_eq);
                                bateu_placar = placar_registrar(PLACAR_ARQUIVO, modo_jogado, ultimo_registro, &placar) != 0;
                                bateu_recorde = recorde_registrar(RECORDE_ARQUIVO, (Recorde){s->fases, s->turnos});
                                recorde_carregar(RECORDE_ARQUIVO, &recorde);
                                char duelo[192];
                                placar_comparar_partida(&placar, modo_jogado, ultimo_registro.pontos, duelo, sizeof duelo);
                                narrar(false, "%s %s: %d pontos. Fases vencidas: %d de %d. %s%s Pressione Enter para voltar ao menu.",
                                       jogo_obter_estado(jogo) == JOGO_DERROTA ? "Derrota." : "Vitória!",
                                       placar_nome_modo(modo_jogado), ultimo_registro.pontos,
                                       s->fases, RECORDE_MAX_FASES, duelo,
                                       bateu_placar ? " Novo recorde no modo!" : "");
                            } else {
                                narrar(false, "Combate vencido! Pressione Enter ou clique para voltar ao mapa.");
                            }
                            if (jogo_obter_estado(jogo) != JOGO_DERROTA) audio_tocar(SOM_VITORIA);
                            break;
                        case TRANSICAO_FIM_PARTIDA:
                            aplicar_acao_pausa(PAUSA_MENU, jogo, &tela, &pausado, &ui, &escolha, &timer);
                            pausa_acess = false;
                            mostrando_resultado = false;
                            perfil_sereno_ativo = false;
                            aplicar_tema();
                            ultimo_turno_narrado = NULL;
                            foco_reiniciar();
                            narrar_entrada_tela(jogo, tela, &equipe, foco_heroi, modo_escolhido, &escolha);
                            break;
                        default:
                            break;
                    }
                    if (tela == SAIR || acess_atual().reduzir_movimento) {
                        transicao.fase = 0;
                        transicao.tipo = TRANSICAO_NENHUMA;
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



