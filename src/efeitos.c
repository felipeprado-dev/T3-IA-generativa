#include "efeitos.h"
#include <stddef.h>

static void evento(Acao *a, Personagem *p, int valor, int cor) {
    if (a->quantidade < (int)(sizeof a->eventos / sizeof a->eventos[0]))
        a->eventos[a->quantidade++] = (Evento){p,valor,cor};
}

static void ferir(Acao *a, Personagem *p, int pontos, int cor) {
    int antes = p->vida;
    tomar_dano(p,pontos,p->vivo);
    evento(a,p,p->vida-antes,cor);
}

// Empate favorece o próprio ator e depois a ordem do trio. Derrotados nunca recebem cura ou escudo.
static Personagem *mais_ferido(Batalha *b, Personagem *ator) {
    Personagem *escolhido=ator;
    for(int i=0;i<b->quantidade_jogadores;i++) {
        Personagem *p=&b->jogadores[i];
        if (p->vivo && p->vida_max-p->vida > escolhido->vida_max-escolhido->vida)
            escolhido=p;
    }
    return escolhido;
}

static void recuperar(Acao *a,Personagem *p,int quantidade) {
    int antes=p->vida;
    curar(p,quantidade,p->vivo,p->vida_max);
    if (p->vida>antes) evento(a,p,p->vida-antes,INSTINTO);
}

// Bônus de suporte são resolvidos mesmo quando o golpe elimina o inimigo.
static void suporte(Batalha *b,Acao *a,Habilidade h,int dano) {
    Caminho c=a->ator->caminho;
    if (c==TEMPLARIO && (h==ESPADADA || h==INVESTIDA)) {
        Personagem *p=mais_ferido(b,a->ator);
        int valor=h==ESPADADA?4:6;
        if (p->status[ESCUDO]<valor) {
            evento(a,p,valor-p->status[ESCUDO],ESCUDO);
            p->status[ESCUDO]=valor;
        }
    }
    if (h!=PRISAO && h!=BOLA_FOGO) return;
    if (c==VAMPIRA) recuperar(a,a->ator,dano>16?8:dano/2);
    if (c==AJUDANTE) {
        if (h==PRISAO) recuperar(a,mais_ferido(b,a->ator),8);
        else for(int i=0;i<b->quantidade_jogadores;i++)
            recuperar(a,&b->jogadores[i],3);
    }
}

// Dano secundário não consome marcas nem dispara outras correntes.
static void ataque(Batalha *b, Acao *a, Carta c, Personagem *p) {
    int *s = p->status;
    int extra = 0;
    const Personagem *ator=a->ator;
    if (ator->caminho==BERSERKER && (c.habilidade==ESPADADA || c.habilidade==INVESTIDA)
        && 2*ator->vida<=ator->vida_max) extra+=6;
    if (c.habilidade==VENENOSA) {
        if (ator->caminho==ASSASSINO && 2*p->vida<=p->vida_max) extra+=10;
        if (ator->caminho==SNIPER && s[MARCA]) extra+=6;
    }
    if (c.habilidade == INVESTIDA && s[VULNERAVEL]) extra += 5;
    if (c.habilidade == CHUVA && s[VENENO]) extra += 3;
    if (c.habilidade == NEVASCA && s[GELO]) extra += 6;
    if (s[VULNERAVEL]) { extra += 4; s[VULNERAVEL]--; }
    if (!c.area) {
        if (s[MARCA]) { extra += 8; s[MARCA] = 0; }
        extra += a->ator->status[INSTINTO];
        a->ator->status[INSTINTO] = 0;
    }
    int antes=p->vida;
    ferir(a,p,c.efeito+extra,extra ? BONUS : NORMAL);
    suporte(b,a,c.habilidade,antes-p->vida);
    if (s[CARGA]) {
        s[CARGA] = 0;
        for (int i=0; i<b->quantidade_inimigos; i++) {
            Personagem *outro = &b->inimigos[i];
            if (outro != p && outro->vivo) ferir(a,outro,5,CARGA);
        }
    }
    if (!p->vivo) return;
    // Renovar só depois de consumir os efeitos do golpe anterior.
    switch (c.habilidade) {
        case ESPADADA: s[SANGUE]=2; break;
        case QUEBRA: s[VULNERAVEL]=2; break;
        case TERREMOTO: s[FRAQUEZA]=1; break;
        case FLECHADA:
            if (ator->caminho==ASSASSINO && s[VENENO]<2) s[VENENO]=2;
            if (ator->caminho==SNIPER) s[MARCA]=1;
            break;
        case VENENOSA: s[VENENO]=3; break;
        case MARCAR: s[MARCA]=1; break;
        case PRISAO:
            if (s[IMUNE]) evento(a,p,0,IMUNE);
            else s[GELO]=1;
            break;
        case BOLA_FOGO: s[FOGO]=2; break;
        case RELAMPAGO: s[CARGA]=1; break;
        default: break;
    }
}

void aplicar_habilidade(Batalha *b, Acao *a, Carta c, Personagem *p) {
    a->habilidade = c.habilidade;
    if (c.tipo == 'C') {
        int antes = p->vida;
        curar(p,c.efeito,p->vivo,p->vida_max);
        if (c.habilidade == FORTALEZA) p->status[ESCUDO] = 8;
        if (c.habilidade == INSTINTO_SELVAGEM) p->status[INSTINTO] = 5;
        evento(a,p,p->vida-antes,c.habilidade==FORTALEZA ? ESCUDO : INSTINTO);
    } else if (c.area) {
        for (int i=0;i<b->quantidade_inimigos;i++)
            if (b->inimigos[i].vivo) ataque(b,a,c,&b->inimigos[i]);
    } else ataque(b,a,c,p);
}

static int pode_atacar(Acao *a, int chefe) {
    Personagem *p = a->ator;
    int *s = p->status;
    if (s[FOGO]) { s[FOGO]--; ferir(a,p,4,FOGO); }
    if (p->vivo && s[VENENO]) { s[VENENO]--; ferir(a,p,3,VENENO); }
    if (!p->vivo) return 0;
    if (s[GELO]) {
        s[GELO]=0;
        s[IMUNE]=chefe ? 3 : 2;
        evento(a,p,0,GELO);
        return 0;
    }
    if (s[IMUNE]) s[IMUNE]--;
    return 1;
}

static void atingir(Acao *a, Personagem *vitima, int dano) {
    int *defesa = &vitima->status[ESCUDO];
    if (*defesa) {
        int absorvido = *defesa < dano ? *defesa : dano;
        *defesa -= absorvido;
        dano -= absorvido;
        evento(a,vitima,absorvido,*defesa ? BLOQUEADO : QUEBROU);
    }
    if (dano) ferir(a,vitima,dano,NORMAL);
}

// A área divide a potência entre três posições, mesmo com heróis derrotados.
// Fraqueza e sangramento são consumidos uma única vez por ação.
static void atacar(Acao *a, Batalha *area, Personagem *vitima, int dano) {
    int *s = a->ator->status;
    if (s[FRAQUEZA]) { dano/=2; s[FRAQUEZA]--; }
    if (area) {
        for (int i=0;i<area->quantidade_jogadores;i++)
            if (area->jogadores[i].vivo) atingir(a,&area->jogadores[i],dano);
    } else atingir(a,vitima,dano);
    if (s[SANGUE]) { s[SANGUE]--; ferir(a,a->ator,4,SANGUE); }
}

void agir_inimigo(Acao *a, Personagem *vitima, int dano, int chefe) {
    if (pode_atacar(a,chefe) && vitima) atacar(a,NULL,vitima,dano);
}

typedef struct {
    const char *nome;
    int ajuste;
    int area;
} Golpe;

static const Golpe planos[][3] = {
    [ERRANTE]  = {{"Soco",0,0}},
    [LANCEIRO] = {{"Finta",-4,0},{"Estocada",4,0}},
    [XAMA]     = {{"Névoa",0,1},{"Orbe",0,0}},
    [OGRO]     = {{"Punho",-6,0},{"Esmagar",6,0},{"Abalo",0,1}}
};

void preparar_inimigo(Personagem *p, TipoInimigo especie) {
    p->especie=especie;
    p->passo=0;
    p->intencao=planos[especie][0].nome;
}

void executar_plano(Acao *a, Batalha *b, Personagem *vitima, int dano_base) {
    Personagem *p=a->ator;
    a->nome_inimigo=NULL;
    if (!pode_atacar(a,p->especie==OGRO) || !vitima) return;
    const Golpe *plano=planos[p->especie];
    Golpe golpe=plano[p->passo];
    int dano=dano_base+golpe.ajuste;
    if (golpe.area) dano/=MAX_JOGADORES;
    a->nome_inimigo=golpe.nome;
    atacar(a,golpe.area?b:NULL,vitima,dano);
    if (++p->passo==3 || !plano[p->passo].nome) p->passo=0;
    p->intencao=plano[p->passo].nome;
}
