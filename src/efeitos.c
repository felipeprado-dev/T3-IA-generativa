#include "efeitos.h"
#include <stddef.h>
#include <stdlib.h>

static int acumular(int *estado, int ganho, int teto) {
    int antes = *estado;
    int novo = antes + ganho;
    if (novo > teto) novo = teto;
    *estado = novo;
    return novo - antes;
}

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
        int ganho = acumular(&p->status[ESCUDO], h==ESPADADA?4:6, TETO_ESCUDO);
        if (ganho > 0) evento(a,p,ganho,ESCUDO);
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
        if (c.habilidade != MARCAR && s[MARCA]) { extra += 8; s[MARCA]--; }
        extra += a->ator->status[INSTINTO];
        a->ator->status[INSTINTO] = 0;
    }
    int antes=p->vida;
    ferir(a,p,c.efeito+extra,extra ? BONUS : NORMAL);
    suporte(b,a,c.habilidade,antes-p->vida);
    if (s[CARGA]) {
        s[CARGA]--;
        for (int i=0; i<b->quantidade_inimigos; i++) {
            Personagem *outro = &b->inimigos[i];
            if (outro != p && outro->vivo) ferir(a,outro,5,CARGA);
        }
    }
    if (!p->vivo) return;
    // Acumular até o teto só depois de consumir os efeitos do golpe anterior.
    switch (c.habilidade) {
        case ESPADADA: acumular(&s[SANGUE], 2, TETO_SANGUE); break;
        case QUEBRA: acumular(&s[VULNERAVEL], 2, TETO_VULNERAVEL); break;
        case TERREMOTO:
            acumular(&s[FRAQUEZA], 1, TETO_FRAQUEZA);
            atualizar_intencao(p, b, p->dano_base);
            break;
        case FLECHADA:
            if (ator->caminho==ASSASSINO) acumular(&s[VENENO], 2, TETO_VENENO);
            if (ator->caminho==SNIPER) acumular(&s[MARCA], 1, TETO_MARCA);
            break;
        case VENENOSA: acumular(&s[VENENO], 3, TETO_VENENO); break;
        case MARCAR: acumular(&s[MARCA], 1, TETO_MARCA); break;
        case PRISAO:
            if (s[IMUNE]) evento(a,p,0,IMUNE);
            else s[GELO]=1;
            break;
        case BOLA_FOGO: acumular(&s[FOGO], 2, TETO_FOGO); break;
        case RELAMPAGO: acumular(&s[CARGA], 1, TETO_CARGA); break;
        default: break;
    }
}

void aplicar_habilidade(Batalha *b, Acao *a, Carta c, Personagem *p) {
    a->habilidade = c.habilidade;
    if (c.tipo == 'C') {
        int antes = p->vida;
        curar(p,c.efeito,p->vivo,p->vida_max);
        if (c.habilidade == FORTALEZA) acumular(&p->status[ESCUDO], 8, TETO_ESCUDO);
        if (c.habilidade == INSTINTO_SELVAGEM) acumular(&p->status[INSTINTO], 5, TETO_INSTINTO);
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

static int sortear_alvo_jogador(const Batalha *b) {
    if (!b) return -1;
    int vivos[MAX_JOGADORES];
    int qtd = 0;
    for (int i = 0; i < b->quantidade_jogadores; i++) {
        if (b->jogadores[i].vivo) vivos[qtd++] = i;
    }
    if (qtd == 0) return -1;
    return vivos[rand() % qtd];
}

void atualizar_intencao(Personagem *p, const Batalha *b, int dano_base) {
    if (!p) return;
    p->dano_base = dano_base;
    Golpe golpe = planos[p->especie][p->passo];
    p->intencao = golpe.nome;
    p->area_prevista = golpe.area;
    int dano = dano_base + golpe.ajuste;
    if (golpe.area) dano /= MAX_JOGADORES;
    if (p->status[FRAQUEZA]) dano /= 2;
    if (dano < 0) dano = 0;
    p->dano_previsto = dano;
    if (golpe.area) {
        p->alvo_previsto = -1;
    } else if (b) {
        if (p->alvo_previsto < 0 || p->alvo_previsto >= b->quantidade_jogadores ||
            !b->jogadores[p->alvo_previsto].vivo) {
            p->alvo_previsto = sortear_alvo_jogador(b);
        }
    }
}

void preparar_inimigo(Personagem *p, TipoInimigo especie) {
    p->especie = especie;
    p->passo = 0;
    p->alvo_previsto = -1;
    p->dano_previsto = 0;
    p->area_prevista = planos[especie][0].area;
    p->intencao = planos[especie][0].nome;
}

void executar_plano(Acao *a, Batalha *b, Personagem *vitima, int dano_base) {
    Personagem *p = a->ator;
    a->nome_inimigo = NULL;
    atualizar_intencao(p, b, dano_base);
    Personagem *alvo = vitima;
    if (!alvo && b)
        alvo = p->area_prevista ? encontrar_alvo(b, 0) : alvo_vivo(b, 1, p->alvo_previsto);
    if (!pode_atacar(a, p->especie == OGRO) || !alvo) {
        if (p->vivo) atualizar_intencao(p, b, dano_base);
        return;
    }
    const Golpe *plano = planos[p->especie];
    Golpe golpe = plano[p->passo];
    int dano = dano_base + golpe.ajuste;
    if (golpe.area) dano /= MAX_JOGADORES;
    if (dano < 0) dano = 0;
    a->nome_inimigo = golpe.nome;
    atacar(a, golpe.area ? b : NULL, alvo, dano);
    if (++p->passo == 3 || !plano[p->passo].nome) p->passo = 0;
    p->alvo_previsto = -1;
    atualizar_intencao(p, b, dano_base);
    if (b) {
        for (int i = 0; i < b->quantidade_inimigos; i++) {
            Personagem *outro = &b->inimigos[i];
            if (outro != p && outro->vivo)
                atualizar_intencao(outro, b, outro->dano_base);
        }
    }
}
