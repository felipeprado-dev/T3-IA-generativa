#include "animacao.h"
#include <math.h>

#define ESCALA_FONTE 0.78f

static Font fonte_ui = {0};
static int texto_minimo = 0;        // texto maior: nenhum texto abaixo deste tamanho
static bool movimento_reduzido = false;

void definir_fonte_interface(Font fonte) {
    fonte_ui = fonte;
}

void definir_texto_minimo(int tamanho) {
    texto_minimo = tamanho > 0 ? tamanho : 0;
}

void definir_movimento_reduzido(bool reduzir) {
    movimento_reduzido = reduzir;
}


typedef enum {
    SEM_ACENTO = 0,
    ACENTO_AGUDO,
    ACENTO_GRAVE,
    ACENTO_CIRCUNFLEXO,
    ACENTO_TIL,
    ACENTO_TREMA,
    ACENTO_CEDILHA
} TipoAcento;

static int decompor_latim1(int cp, TipoAcento *acento) {
    *acento = SEM_ACENTO;
    switch (cp) {
        case 0xC0: *acento = ACENTO_GRAVE; return 'A';
        case 0xC1: *acento = ACENTO_AGUDO; return 'A';
        case 0xC2: *acento = ACENTO_CIRCUNFLEXO; return 'A';
        case 0xC3: *acento = ACENTO_TIL; return 'A';
        case 0xC4: *acento = ACENTO_TREMA; return 'A';
        case 0xC7: *acento = ACENTO_CEDILHA; return 'C';
        case 0xC8: *acento = ACENTO_GRAVE; return 'E';
        case 0xC9: *acento = ACENTO_AGUDO; return 'E';
        case 0xCA: *acento = ACENTO_CIRCUNFLEXO; return 'E';
        case 0xCB: *acento = ACENTO_TREMA; return 'E';
        case 0xCC: *acento = ACENTO_GRAVE; return 'I';
        case 0xCD: *acento = ACENTO_AGUDO; return 'I';
        case 0xCE: *acento = ACENTO_CIRCUNFLEXO; return 'I';
        case 0xCF: *acento = ACENTO_TREMA; return 'I';
        case 0xD1: *acento = ACENTO_TIL; return 'N';
        case 0xD2: *acento = ACENTO_GRAVE; return 'O';
        case 0xD3: *acento = ACENTO_AGUDO; return 'O';
        case 0xD4: *acento = ACENTO_CIRCUNFLEXO; return 'O';
        case 0xD5: *acento = ACENTO_TIL; return 'O';
        case 0xD6: *acento = ACENTO_TREMA; return 'O';
        case 0xD9: *acento = ACENTO_GRAVE; return 'U';
        case 0xDA: *acento = ACENTO_AGUDO; return 'U';
        case 0xDB: *acento = ACENTO_CIRCUNFLEXO; return 'U';
        case 0xDC: *acento = ACENTO_TREMA; return 'U';
        case 0xDD: *acento = ACENTO_AGUDO; return 'Y';
        case 0xE0: *acento = ACENTO_GRAVE; return 'a';
        case 0xE1: *acento = ACENTO_AGUDO; return 'a';
        case 0xE2: *acento = ACENTO_CIRCUNFLEXO; return 'a';
        case 0xE3: *acento = ACENTO_TIL; return 'a';
        case 0xE4: *acento = ACENTO_TREMA; return 'a';
        case 0xE7: *acento = ACENTO_CEDILHA; return 'c';
        case 0xE8: *acento = ACENTO_GRAVE; return 'e';
        case 0xE9: *acento = ACENTO_AGUDO; return 'e';
        case 0xEA: *acento = ACENTO_CIRCUNFLEXO; return 'e';
        case 0xEB: *acento = ACENTO_TREMA; return 'e';
        case 0xEC: *acento = ACENTO_GRAVE; return 'i';
        case 0xED: *acento = ACENTO_AGUDO; return 'i';
        case 0xEE: *acento = ACENTO_CIRCUNFLEXO; return 'i';
        case 0xEF: *acento = ACENTO_TREMA; return 'i';
        case 0xF1: *acento = ACENTO_TIL; return 'n';
        case 0xF2: *acento = ACENTO_GRAVE; return 'o';
        case 0xF3: *acento = ACENTO_AGUDO; return 'o';
        case 0xF4: *acento = ACENTO_CIRCUNFLEXO; return 'o';
        case 0xF5: *acento = ACENTO_TIL; return 'o';
        case 0xF6: *acento = ACENTO_TREMA; return 'o';
        case 0xF9: *acento = ACENTO_GRAVE; return 'u';
        case 0xFA: *acento = ACENTO_AGUDO; return 'u';
        case 0xFB: *acento = ACENTO_CIRCUNFLEXO; return 'u';
        case 0xFC: *acento = ACENTO_TREMA; return 'u';
        case 0xFD: *acento = ACENTO_AGUDO; return 'y';
        case 0xFF: *acento = ACENTO_TREMA; return 'y';
        default: return cp;
    }
}

static void desenhar_diacritico(TipoAcento acento, bool maiuscula, float gx, float larg,
                                float y_draw, float tam_efetivo, Color cor) {
    if (acento == SEM_ACENTO) return;
    int u = (int)fmaxf(1.0f, roundf(tam_efetivo / 8.0f));
    int cx = (int)roundf(gx + larg * 0.46f);
    if (acento == ACENTO_CEDILHA) {
        int by = (int)roundf(y_draw + 7.0f * u);
        DrawRectangle(cx - u / 2, by, u, u, cor);
        DrawRectangle(cx - u - u / 2, by + u, 2 * u, u, cor);
        return;
    }
    int ay = (int)roundf(y_draw - (maiuscula ? 2.5f : 1.6f) * u);
    switch (acento) {
        case ACENTO_AGUDO:
            DrawRectangle(cx - u, ay + u, u, u, cor);
            DrawRectangle(cx, ay, u, u, cor);
            break;
        case ACENTO_GRAVE:
            DrawRectangle(cx - u, ay, u, u, cor);
            DrawRectangle(cx, ay + u, u, u, cor);
            break;
        case ACENTO_CIRCUNFLEXO:
            DrawRectangle(cx - 2 * u + u / 2, ay + u, u, u, cor);
            DrawRectangle(cx - u / 2, ay, u, u, cor);
            DrawRectangle(cx + u / 2, ay + u, u, u, cor);
            break;
        case ACENTO_TIL:
            DrawRectangle(cx - 2 * u, ay + u, u, u, cor);
            DrawRectangle(cx - u, ay, u, u, cor);
            DrawRectangle(cx, ay + u, u, u, cor);
            DrawRectangle(cx + u, ay, u, u, cor);
            break;
        case ACENTO_TREMA:
            DrawRectangle(cx - u - u / 2, ay + u / 2, u, u, cor);
            DrawRectangle(cx + u / 2, ay + u / 2, u, u, cor);
            break;
        default:
            break;
    }
}

static int ajustar_tamanho(int tamanho) {
    if (!texto_minimo || tamanho <= 0 || tamanho >= 26) return tamanho;
    if (tamanho < 12) return tamanho + 2;
    int bonus = (26 - tamanho) / 3;
    if (bonus < 1) bonus = 1;
    int t = tamanho + bonus;
    return t > 26 ? 26 : t;
}

static bool glifo_nativo(int cp, int idx) {
    if (idx < 0 || idx >= fonte_ui.glyphCount || fonte_ui.glyphs[idx].value != cp) return false;
    if (cp == ' ') return true;
    return fonte_ui.recs[idx].width > 0.0f && fonte_ui.recs[idx].height > 0.0f;
}

int medir_texto_espacado(const char *texto, int tamanho, float espacamento) {
    if (!texto || !*texto) return 0;
    tamanho = ajustar_tamanho(tamanho);
    if (!fonte_ui.texture.id || fonte_ui.baseSize <= 0) return MeasureText(texto, tamanho);
    float tam_efetivo = tamanho * ESCALA_FONTE;
    float escala = tam_efetivo / (float)fonte_ui.baseSize;
    float largura = 0.0f;
    int qtd = 0;
    const char *p = texto;
    while (*p) {
        int bytes = 0;
        int cp = GetCodepointNext(p, &bytes);
        if (bytes <= 0) break;
        p += bytes;
        int idx = GetGlyphIndex(fonte_ui, cp);
        if (!glifo_nativo(cp, idx)) {
            TipoAcento acento;
            int base = decompor_latim1(cp, &acento);
            idx = GetGlyphIndex(fonte_ui, base);
        }
        float adv = fonte_ui.glyphs[idx].advanceX == 0 ?
            fonte_ui.recs[idx].width : (float)fonte_ui.glyphs[idx].advanceX;
        largura += adv * escala;
        qtd++;
    }
    if (qtd > 1) largura += (qtd - 1) * espacamento;
    return (int)ceilf(largura);
}

int medir_texto(const char *texto, int tamanho) {
    return medir_texto_espacado(texto, tamanho, 0.0f);
}

void desenhar_texto_espacado(const char *texto, int x, int y, int tamanho, float espacamento, Color cor) {
    if (!texto || !*texto) return;
    tamanho = ajustar_tamanho(tamanho);
    if (!fonte_ui.texture.id || fonte_ui.baseSize <= 0) {
        DrawText(texto, x, y, tamanho, cor);
        return;
    }
    float tam_efetivo = tamanho * ESCALA_FONTE;
    float escala = tam_efetivo / (float)fonte_ui.baseSize;
    float cx = (float)x;
    float cy = (float)y + roundf(tamanho * 0.13f);
    const char *p = texto;
    while (*p) {
        int bytes = 0;
        int cp = GetCodepointNext(p, &bytes);
        if (bytes <= 0) break;
        p += bytes;
        int idx = GetGlyphIndex(fonte_ui, cp);
        bool nativo = glifo_nativo(cp, idx);
        TipoAcento acento = SEM_ACENTO;
        int base = cp;
        if (!nativo) {
            base = decompor_latim1(cp, &acento);
            idx = GetGlyphIndex(fonte_ui, base);
        }
        float adv = (fonte_ui.glyphs[idx].advanceX == 0 ?
            fonte_ui.recs[idx].width : (float)fonte_ui.glyphs[idx].advanceX) * escala;
        if (!nativo && base == 'i' && acento != SEM_ACENTO) {
            float pad = (float)fonte_ui.glyphPadding;
            float corte = fonte_ui.recs[idx].height * 0.26f + pad;
            Rectangle src = {
                fonte_ui.recs[idx].x - pad,
                fonte_ui.recs[idx].y - pad + corte,
                fonte_ui.recs[idx].width + 2.0f * pad,
                fonte_ui.recs[idx].height + 2.0f * pad - corte
            };
            Rectangle dst = {
                cx + (fonte_ui.glyphs[idx].offsetX - pad) * escala,
                cy + (fonte_ui.glyphs[idx].offsetY - pad + corte) * escala,
                src.width * escala,
                src.height * escala
            };
            DrawTexturePro(fonte_ui.texture, src, dst, (Vector2){0, 0}, 0.0f, cor);
        } else {
            DrawTextCodepoint(fonte_ui, nativo ? cp : base, (Vector2){cx, cy}, tam_efetivo, cor);
        }
        if (!nativo && acento != SEM_ACENTO) {
            bool maiuscula = (base >= 'A' && base <= 'Z');
            desenhar_diacritico(acento, maiuscula, cx, adv, cy, tam_efetivo, cor);
        }
        cx += adv + espacamento;
    }
}

void desenhar_texto(const char *texto, int x, int y, int tamanho, Color cor) {
    desenhar_texto_espacado(texto, x, y, tamanho, 0.0f, cor);
}

static const Color paleta[] = {
    {138,229,255,255},{192,210,234,255},{255,145,56,255},{166,222,78,255},
    {255,85,86,255},{249,182,93,255},{201,155,255,255},{255,197,119,255},
    {116,211,255,255},{104,181,255,255},{105,244,183,255},{255,251,243,255},
    {255,218,106,255},{156,206,255,255},{166,219,255,255}
};
static const char *nomes[]={"Gelo","Imune ao gelo","Fogo","Veneno","Sangue","Vulnerável",
    "Fraqueza","Marca","Carga","Escudo","Instinto"};
const char *nome_condicao(int tipo) {
    return tipo >= 0 && tipo < TOTAL_EFEITOS ? nomes[tipo] : "";
}
static const unsigned char glifos[][7]={
    {42,28,42,127,42,28,42},{62,65,73,93,42,20,8},{8,12,30,62,119,54,28},
    {62,127,73,127,54,62,42},{8,8,28,62,127,62,28},{119,99,54,76,22,18,8},
    {8,8,8,107,62,28,8},{8,62,34,107,34,62,8},{14,28,56,126,14,28,16},
    {62,127,127,127,62,28,8},{3,15,63,59,54,24,32}
};
void icone_efeito(int tipo,int x,int y,int escala) {
    for (int i=0;i<7;i++) for (int k=0;k<7;k++)
        if (glifos[tipo][i] & (64>>k))
            DrawRectangle(x+k*escala,y+i*escala,escala,escala,paleta[tipo]);
}

Rectangle retrato(const Jogo *j,const Personagem *p) {
    if (p->jogavel) return (Rectangle){233,113+p->numero_baralho*163,154,154};
    if (jogo_eh_chefe(j)) return (Rectangle){827,255,224,224};
    return (Rectangle){895,(j->batalha.quantidade_inimigos==2?193:113)+(p-j->batalha.inimigos)*163,154,154};
}

static Vector2 meio(const Jogo *j,const Personagem *p) {
    Rectangle r=retrato(j,p);
    return (Vector2){r.x+r.width/2,r.y+r.height/2};
}

static void mira(int x,int y,int d) {
    DrawCircleLines(x,y,d,paleta[MARCA]);
    for(int i=-1;i<=1;i+=2) {
        DrawRectangle(x+i*d-7,y-2,14,4,paleta[MARCA]);
        DrawRectangle(x-2,y+i*d-7,4,14,paleta[MARCA]);
    }
}

void mostrar_condicoes(const Personagem *p,Rectangle r,int x,int y,float vida,float gelo, bool mundo) {
    if (!p->vivo && vida<=0) return;
    int cx=r.x+r.width/2, cy=r.y+r.height/2, base=r.y+r.height-5;
    const int *s=p->status;
    if (mundo) {
        if (s[GELO] && gelo>0) {
            // Cristais em degraus de um pixel da textura 320x180.
            int w=(int)(r.width/4)*4, h=(int)((r.height-12)*gelo/4)*4;
            for (int z=0;z<h;z+=4) {
                int corte=z<12 ? 12-z : z>h-24 ? z-h+24 : 0;
                int l=cx-w/2+corte, d=cx+w/2-corte;
                DrawRectangle(l,base-z,d-l,4,(Color){69,160,219,128});
                DrawRectangle(l,base-z,8,4,(Color){94,194,233,250});
                DrawRectangle(d-8,base-z,8,4,(Color){41,121,193,250});
                if(z<8 || z>=h-8) DrawRectangle(l,base-z,d-l,4,paleta[GELO]);
                if(z>h/2 && z<h-8) {
                    int a=l+12+(z-h/2)/4*4;
                    DrawRectangle(a,base-z,8,4,(Color){220,255,255,192});
                }
            }
            for (int i=-2;i<=2;i++) {
                int a=cx+i*(w/6), altura=i%2==0?20:12;
                for(int z=0;z<altura;z+=4)
                    DrawRectangle(a-(altura-z)/2,base-h-z,altura-z,4,paleta[GELO]);
            }
            if(h>32) icone_efeito(GELO,cx-14,base-h/2-14,4);
        }
        if (s[ESCUDO]) {
            int esc_w = 152 * s[ESCUDO] / TETO_ESCUDO;
            if (esc_w > 152) esc_w = 152;
            DrawCircleLines(cx,cy,r.width/2,paleta[ESCUDO]);
            DrawRectangle(x+16,y-20,esc_w,4,paleta[ESCUDO]);
        }
        if (s[MARCA]) mira(cx,cy,39);
        if (s[INSTINTO]) DrawCircleV((Vector2){cx+62,cy},18,Fade(paleta[INSTINTO],0.4f));
        for(int i=0;i<8;i++) {
            int f=((int)(GetTime()*40)+i*19)%54;
            if(s[FOGO]) DrawRectangle(cx-40+i*11,base-f/2,7,10,paleta[FOGO]);
            if(s[VENENO]) DrawCircleLines(cx-42+i*12,base-f,4,paleta[VENENO]);
            if(s[CARGA]) DrawRectangle(cx-54+i*15,cy+f-30,4,5,paleta[CARGA]);
        }
        return;
    }
    int n=0;
    for (int k=0;k<TOTAL_EFEITOS;k++) if(s[k]) {
        int ax=x+36*(n%5), ay=y+24*(n/5);
        DrawRectangle(ax,ay,35,23,(Color){14,18,27,245});
        icone_efeito(k,ax+3,ay+4,2);
        const char *num=TextFormat("%d",s[k]);
        desenhar_texto(num,ax+26-medir_texto(num,14)/2,ay+4,14,WHITE);
        if(CheckCollisionPointRec(GetMousePosition(),(Rectangle){ax,ay,35,23})) {
            DrawRectangle(x, y+49,180,24,BLACK);
            desenhar_texto(nomes[k],x+8,y+52,16,paleta[k]);
        }
        n++;
    }
}

static void raio(Vector2 de,Vector2 ate) {
    Vector2 anterior=de;
    for(int i=1;i<=12;i++){
        Vector2 p={de.x+(ate.x-de.x)*i/12+(i%2)*11,de.y+(ate.y-de.y)*i/12};
        DrawLineEx(anterior,p,7,BLUE);
        DrawLineEx(anterior,p,3,WHITE);
        anterior=p;
    }
}

static void particulas(Vector2 v,Color cor,float u) {
    for(int i=0;i<22;i++) {
        float a=i*2.4f,d=(55+17*(i%5))*u;
        DrawRectangle(v.x+cosf(a)*d,v.y+sinf(a)*d+40*u*u,6,7,Fade(cor,1-u));
    }
}

// O tempo normalizado vai de 0 a 1. A animação nunca avança o turno.
void animar(const Jogo *j,float t, bool mundo) {
    const Acao *a=&j->acao;
    if (!a->ator || !a->quantidade) return;
    Vector2 origem=meio(j,a->ator), alvo=meio(j,a->eventos[0].alvo);
    Habilidade h=a->habilidade;
    float u=fminf(t*3,1),v=fmaxf(0,(t-1.0f/3)*1.5f);
    Vector2 ponto={origem.x+(alvo.x-origem.x)*u,origem.y+(alvo.y-origem.y)*u};
    if (!mundo) {
        if (t<0.25f) return;
        for(int i=0;i<a->quantidade;i++) {
            Evento e=a->eventos[i];
            Vector2 q=meio(j,e.alvo);
            Color cor=paleta[e.cor];
            if (e.cor==INSTINTO || e.cor==ESCUDO) cor=paleta[INSTINTO];
        int linha=0;
        for(int k=0;k<i;k++) if(a->eventos[k].alvo==e.alvo) linha++;
        if (e.cor==ESCUDO && h!=FORTALEZA) cor=SKYBLUE;
        const char *texto=e.cor==ESCUDO && h!=FORTALEZA ? TextFormat("+%d ESCUDO",e.valor) :
            e.cor==GELO ? "CONGELADO!" : e.cor==IMUNE ? "IMUNE" :
            e.cor==QUEBROU || e.cor==BLOQUEADO ? TextFormat("BLOQUEIO %d",e.valor) :
            h==INVESTIDA && e.cor==BONUS ? TextFormat("IMPACTO! %d",e.valor) : TextFormat("%+d",e.valor);
        int x=q.x-medir_texto(texto,23)/2,y=q.y-43-45*v+linha*27;
        desenhar_texto(texto,x+2,y+2,23,BLACK);
        desenhar_texto(texto,x,y,23,cor);
        }
        return;
    }
    // A segunda camada usa a mesma grade de pixels das animações básicas.
    Caminho c=a->ator->caminho;
    if ((h==ESPADADA || h==INVESTIDA) && c==BERSERKER) {
        for(int k=-1;k<=1;k++)
            DrawLineEx((Vector2){alvo.x-58+k*20,alvo.y-64},
                (Vector2){alvo.x-58+k*20+112*u,alvo.y-64+128*u},9,Fade(RED,1-t));
        particulas(alvo,ORANGE,t);
    }
    if ((h==ESPADADA || h==INVESTIDA) && c==TEMPLARIO) {
        DrawRectangle(alvo.x-9,alvo.y-98,18,174,Fade(GOLD,1-t));
        DrawRectangle(alvo.x-50,alvo.y-37,100,12,Fade(WHITE,1-t));
    }
    if ((h==FLECHADA || h==VENENOSA) && c==ASSASSINO) {
        for(int k=-1;k<=1;k+=2)
            DrawLineEx((Vector2){alvo.x-60,alvo.y+k*55},(Vector2){alvo.x+60,alvo.y-k*55},8,Fade(LIME,1-t));
        particulas(alvo,VIOLET,t);
    }
    if ((h==FLECHADA || h==VENENOSA) && c==SNIPER) {
        mira(alvo.x,alvo.y,91-74*u);
        DrawLineEx(origem,ponto,7,Fade(GOLD,1-t));
    }
    if ((h==PRISAO || h==BOLA_FOGO) && c==VAMPIRA) {
        for(int k=0;k<12;k++) {
            float f=fmodf(t+k/12.0f,1);
            DrawRectangle(alvo.x+(origem.x-alvo.x)*f,alvo.y+(origem.y-alvo.y)*f+24*sinf(f*11+k),9,9,MAROON);
        }
        particulas(origem,RED,t);
    }
    if ((h==PRISAO || h==BOLA_FOGO) && c==AJUDANTE) {
        DrawEllipseLines(origem.x,origem.y-65,45,12,GOLD);
        particulas(origem,paleta[INSTINTO],t);
    }
    if (h==INSTINTO_SELVAGEM || h==LUZ) {
        for (int k=0;k<15;k++) {
            float ang=6.28f*t+2.4f*k;
            int x=alvo.x+cosf(ang)*66, y=alvo.y+54-fmodf(t*155+k*23,146);
            DrawRectangle(x,y,8,4,h==LUZ?GOLD:LIME);
            DrawRectangle(x+4,y-4,6,4,h==LUZ?RAYWHITE:GREEN);
        }
    }
    if (h==PRISAO && t<0.33f) {
        DrawCircleLines(origem.x+53,origem.y-60,12+18*u,SKYBLUE);
        icone_efeito(GELO,origem.x+46,origem.y-67,2);
    }
    if (h==NEVASCA) {
        // Sem o clarão na tela inteira quando o movimento está reduzido.
        if (!movimento_reduzido) DrawRectangle(0,0,1280,720,Fade(SKYBLUE,0.18f*sinf(t*3.14f)));
        for(int i=0;i<(movimento_reduzido?40:140);i++) DrawRectangle((i*97+(int)(t*210))%1280,(i*73+(int)(t*390))%720,4,4,WHITE);
    }
    if (t<0.46f) {
        switch(h) {
        case PRISAO: case BOLA_FOGO:
            DrawCircleV(ponto,20,h==PRISAO ? SKYBLUE : ORANGE);
            DrawCircleV(ponto,11,WHITE); break;
        case VENENOSA: case FLECHADA:
            DrawLineEx(origem,ponto,4,h==VENENOSA ? LIME : LIGHTGRAY);
            DrawTriangle((Vector2){ponto.x+9,ponto.y},(Vector2){ponto.x-9,ponto.y-7},
                         (Vector2){ponto.x-9,ponto.y+7},WHITE); break;
        case RELAMPAGO: raio((Vector2){alvo.x,0},alvo); break;
        case MARCAR: mira(alvo.x,alvo.y,95-56*u); break;
        case ESPADADA: case INVESTIDA:
            DrawLineEx((Vector2){alvo.x-64,alvo.y+64},(Vector2){alvo.x-64+128*u,alvo.y+64-128*u},8,h==ESPADADA?WHITE:GOLD);break;
        case QUEBRA: icone_efeito(VULNERAVEL,alvo.x-35,alvo.y-35,10);break;
        case FORTALEZA: icone_efeito(ESCUDO,alvo.x-35,alvo.y-35,10);break;
        case LUZ: DrawEllipseLines(alvo.x,alvo.y+59,76,21,GOLD);break;
        default: break;
        }
    }
    for(int i=0;i<a->quantidade;i++) {
        Evento e=a->eventos[i];
        Vector2 q=meio(j,e.alvo);
        if (e.cor==ESCUDO && h!=FORTALEZA) icone_efeito(ESCUDO,q.x-28,q.y-28,8);
        if (e.cor==INSTINTO && c==AJUDANTE) {
            DrawRectangle(q.x-6,q.y-22,12,44,LIME);
            DrawRectangle(q.x-22,q.y-6,44,12,LIME);
        }
        if(h==CHUVA && t<0.55f)
            for(int k=-2;k<=2;k++) {
                int x=q.x+k*27, y=q.y-(1-u)*180+k*12;
                DrawLine(x-18,y-46,x,y,WHITE);
                DrawRectangle(x-3,y-3,7,7,ORANGE);
            }
        if(h==TERREMOTO && t<0.65f)
            for(int k=0;k<7;k++) DrawLineEx((Vector2){q.x-64+k*18,q.y+56+(k%2)*12},
                (Vector2){q.x-46+k*18,q.y+68-(k%2)*12},5,DARKBROWN);
        if (e.cor==GELO && t<0.25f) {
            Rectangle r=retrato(j,e.alvo);
            DrawRectangleRec(r,(Color){97,198,242,115});
            DrawRectangleLinesEx(r,4,paleta[GELO]);
        }
        if (t<0.25f && h!=SOCO) continue;
        if(e.cor==CARGA && t<0.65f) raio(alvo,q);
        Color cor=paleta[e.cor];
        if(e.cor==GELO || e.cor==QUEBROU) cor=SKYBLUE;
        if (e.cor==INSTINTO || e.cor==ESCUDO) cor=paleta[INSTINTO];
        Color faisca=cor;
        if(h==BOLA_FOGO) faisca=ORANGE;
        if(h==PRISAO || h==NEVASCA) faisca=SKYBLUE;
        if(h==ESPADADA) faisca=RED;
        if(h==LUZ || h==INVESTIDA || h==QUEBRA) faisca=GOLD;
        if (e.cor==GELO || e.cor==QUEBROU || h==QUEBRA) {
            for (int k=0;k<16;k++) {
                float ang=2.4f*k;
                float x=q.x+cosf(ang)*(30+v*80),y=q.y+sinf(ang)*65+v*v*85;
                DrawTriangle((Vector2){x,y},(Vector2){x+6,y+18},(Vector2){x+14,y+7},Fade(faisca,1-v));
            }
        }
        particulas(q,faisca,v);
        if(h==SOCO && e.alvo->jogavel && e.cor==NORMAL) {
            Vector2 ponta={origem.x+(q.x-origem.x)*u,origem.y+(q.y-origem.y)*u};
            if(a->ator->especie==XAMA) {
                DrawCircleV(ponta,19,VIOLET);
                DrawCircleV(ponta,10,LIME);
                particulas(q,VIOLET,v);
            } else if(a->ator->especie==LANCEIRO) {
                DrawLineEx(ponta,(Vector2){ponta.x+98,ponta.y-36},8,BROWN);
                DrawTriangle(ponta,(Vector2){ponta.x+36,ponta.y},(Vector2){ponta.x+24,ponta.y-24},LIGHTGRAY);
            } else particulas(q,ORANGE,v);
        }
    }
}
