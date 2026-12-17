#include "../src/jogo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Jogo j;
static Personagem *g,*a,*m,*p,*q;

static void usar(Personagem *ator, int id, Personagem *alvo) {
    j.acao=(Acao){.ator=ator};
    aplicar_habilidade(&j.batalha,&j.acao,j.cartas[id],alvo);
}
static void agir(int chefe) {
    j.acao=(Acao){.ator=p,.habilidade=SOCO};
    agir_inimigo(&j.acao,g,chefe?18:10,chefe);
}
static void reiniciar(void) {
    assert(jogo_iniciar_combate(&j,1));
    p->vida=p->vida_max=160;
    g->vida=g->vida_max;
}
int main(void) {
    Equipe e={{{GUERREIRO,"G"},{ARQUEIRO,"A"},{MAGO,"M"}}};
    assert(jogo_inicializar(&j,&e));
    g=j.batalha.jogadores; a=g+1; m=g+2;
    p=j.batalha.inimigos; q=p+1;
    assert(g->vida==75 && a->vida==60 && m->vida==50 && p->vida==40);
    assert(jogo_iniciar_combate(&j,2) && p->vida==65 && j.carta_inimigo.efeito==14);
    assert(jogo_iniciar_combate(&j,3) && p->vida==160 && j.carta_inimigo.efeito==18);
    reiniciar();
    usar(g,QUEBRA,p); usar(a,MARCAR,p); usar(g,INVESTIDA,p);
    assert(p->vida==110 && !p->status[VULNERAVEL] && !p->status[MARCA]);
    usar(m,RELAMPAGO,p); usar(a,FLECHADA,p);
    assert(q->vida==35 && p->vida==87 && !p->status[CARGA]);
    reiniciar();
    usar(a,VENENOSA,p); usar(a,VENENOSA,p); usar(a,CHUVA,p);
    assert(p->vida==137 && p->status[VENENO]==3 && q->vida==34);
    usar(m,BOLA_FOGO,p); usar(a,MARCAR,p); usar(g,QUEBRA,p);
    int vida=p->vida;
    agir(0); agir(0); agir(0);
    assert(p->vida==vida-17 && !p->status[FOGO] && !p->status[VENENO]);
    assert(p->status[VULNERAVEL]==2);
    reiniciar();
    usar(g,ESPADADA,p); usar(m,PRISAO,p); usar(m,NEVASCA,p);
    assert(p->vida==130 && q->vida==34);
    agir(0);
    assert(g->vida==75 && p->status[IMUNE]==2 && p->status[SANGUE]==2);
    usar(m,PRISAO,p); assert(!p->status[GELO]);
    agir(0); agir(0);
    assert(p->vida==116 && g->vida==55 && !p->status[IMUNE]);
    usar(m,PRISAO,p); agir(1); assert(p->status[IMUNE]==3);
    for(int i=0;i<3;i++) { usar(m,PRISAO,p); assert(!p->status[GELO]); agir(1); }
    assert(!p->status[IMUNE]);
    reiniciar();
    usar(g,FORTALEZA,g); usar(g,FORTALEZA,g); usar(g,TERREMOTO,p);
    agir(0); assert(g->vida==75 && g->status[ESCUDO]==3);
    agir(0); assert(g->vida==68 && !g->status[ESCUDO]);
    a->vida=40;
    usar(a,INSTINTO_SELVAGEM,a); usar(a,CHUVA,p); usar(a,FLECHADA,p);
    assert(a->vida==48 && p->vida==131 && !a->status[INSTINTO]);
    usar(m,LUZ,g); assert(g->vida==75);
    reiniciar();
    Baralho *b=j.baralhos[0];
    b->cartas[b->inicio]=ESPADADA;
    int proximo=j.batalha.turno.proximo;
    q->vivo=0; q->vida=0;
    assert(!jogo_usar_no_alvo(&j,1,1) && !jogo_usar_no_alvo(&j,1,3));
    assert(b->cartas[b->inicio]==ESPADADA && j.batalha.turno.proximo==proximo);
    assert(jogo_usar_no_alvo(&j,1,2) && (q+1)->vida==28);
    assert(jogo_iniciar_combate(&j,3));
    p->vida=3; p->status[VENENO]=1;
    j.batalha.turno.proximo=2;
    assert(jogo_personagem_atual(&j)==p);
    int soma=g->vida+a->vida+m->vida;
    assert(jogo_executar_turno_inimigo(&j));
    assert(j.estado==JOGO_VITORIA && soma==g->vida+a->vida+m->vida);
    g->status[ESCUDO]=8;
    assert(jogo_iniciar_combate(&j,1) && !g->status[ESCUDO]);
    assert(p->especie==ERRANTE && q->especie==LANCEIRO && (q+1)->especie==XAMA);
    g->vida=75; a->vida=60; m->vida=50;
    j.acao=(Acao){.ator=q};
    executar_plano(&j.acao,&j.batalha,g,10);
    assert(g->vida==69 && !strcmp(q->intencao,"Estocada"));
    q->status[GELO]=1;
    executar_plano(&j.acao,&j.batalha,g,10);
    assert(g->vida==69 && !j.acao.nome_inimigo && q->passo==1);
    executar_plano(&j.acao,&j.batalha,g,10);
    assert(g->vida==55 && q->passo==0);
    j.acao=(Acao){.ator=q+1};
    (q+1)->status[SANGUE]=2;
    executar_plano(&j.acao,&j.batalha,g,10);
    assert(g->vida==52 && a->vida==57 && m->vida==47);
    assert((q+1)->status[SANGUE]==1 && !strcmp((q+1)->intencao,"Orbe"));
    assert(jogo_iniciar_combate(&j,3) && p->especie==OGRO);
    j.acao=(Acao){.ator=p};
    executar_plano(&j.acao,&j.batalha,g,18);
    assert(g->vida==40 && !strcmp(p->intencao,"Esmagar"));
    executar_plano(&j.acao,&j.batalha,g,18);
    assert(g->vida==16 && !strcmp(p->intencao,"Abalo"));
    g->status[ESCUDO]=8;
    p->status[FRAQUEZA]=1;
    executar_plano(&j.acao,&j.batalha,g,18);
    assert(g->vida==16 && g->status[ESCUDO]==5 && a->vida==54 && m->vida==44);
    assert(p->passo==0 && !p->status[FRAQUEZA]);
    jogo_finalizar(&j);
    puts("Inimigos: ciclos, gelo, ataque de area e escudos OK");
    puts("15 cartas, combos, imunidade, alvos e turnos: OK");
}
