#include "animacao.h"
#include <math.h>

static const Color paleta[] = {
    {138,229,255,255},{192,210,234,255},{255,145,56,255},{166,222,78,255},
    {255,85,86,255},{249,182,93,255},{201,155,255,255},{255,197,119,255},
    {116,211,255,255},{104,181,255,255},{105,244,183,255},{255,251,243,255},
    {255,218,106,255},{156,206,255,255},{166,219,255,255}
};
static const char *nomes[]={"Gelo","Imune ao gelo","Fogo","Veneno","Sangue","Vulnerável",
    "Fraqueza","Marca","Carga","Escudo","Instinto"};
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
            DrawCircleLines(cx,cy,r.width/2,paleta[ESCUDO]);
            DrawRectangle(x+36,y-20,s[ESCUDO]*16,4,paleta[ESCUDO]);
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
        DrawText(TextFormat("%d",s[k]),ax+20,ay+4,15,WHITE);
        if(CheckCollisionPointRec(GetMousePosition(),(Rectangle){ax,ay,35,23})) {
            DrawRectangle(x, y+49,180,22,BLACK);
            DrawText(nomes[k],x+6,y+51,16,paleta[k]);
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
        int x=q.x-MeasureText(texto,23)/2,y=q.y-43-45*v+linha*27;
        DrawText(texto,x+2,y+2,23,BLACK);
        DrawText(texto,x,y,23,cor);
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
        DrawRectangle(0,0,1280,720,Fade(SKYBLUE,0.18f*sinf(t*3.14f)));
        for(int i=0;i<140;i++) DrawRectangle((i*97+(int)(t*210))%1280,(i*73+(int)(t*390))%720,4,4,WHITE);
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
