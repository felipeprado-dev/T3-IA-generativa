#include "../src/jogo.h"
#include <stdio.h>
#include <stdlib.h>

// A mesma heurística é usada com e sem caminho. Nenhuma leitura de eventos futuros.
static int decidir(Jogo *j, int *curas) {
    Personagem *ator=jogo_personagem_atual(j);
    int mao[CARTAS_MAO],n=jogo_obter_mao_atual(j,mao),vivos=0;
    for(int i=0;i<j->batalha.quantidade_inimigos;i++) vivos+=j->batalha.inimigos[i].vivo;
    int melhor=-1,pos=0,alvo=0,cura=0;
    for (int k=0;k<n;k++) {
        Carta c=carta_do_heroi(j,ator,mao[k]);
        int quantidade=c.tipo=='C'?MAX_JOGADORES:j->batalha.quantidade_inimigos;
        for (int i=0;i<quantidade;i++) {
            Personagem *p=alvo_vivo(&j->batalha,c.tipo=='C',i);
            if (!p) continue;
            int valor=c.efeito;
            if (c.tipo=='C') {
                if (c.habilidade!=LUZ && p!=ator) continue;
                if (p->vida_max-p->vida<c.efeito || 2*p->vida>p->vida_max) continue;
                valor+=9+(p->vida<=j->carta_inimigo.efeito?8:0);
            } else {
                if (c.area) valor*=vivos;
                if (c.efeito>=p->vida) valor+=40;
                if (!c.area && p->vida<p->vida_max) valor+=3;
                if (c.habilidade==PRISAO && !p->status[IMUNE] && !p->status[GELO]) valor+=j->carta_inimigo.efeito;
                if (c.habilidade==TERREMOTO) valor+=vivos*4;
                if (c.habilidade==QUEBRA || c.habilidade==MARCAR) valor+=7;
                if (c.habilidade==VENENOSA || c.habilidade==BOLA_FOGO || c.habilidade==ESPADADA) valor+=5;
                if (c.habilidade==RELAMPAGO) valor+=5*(vivos-1);
            }
            if (valor>melhor) { melhor=valor; pos=k+1; alvo=i; cura=c.tipo=='C'; }
        }
    }
    *curas+=cura;
    return jogo_usar_no_alvo(j,pos,alvo);
}

typedef struct { int venceu, elegivel, curas, chefe, limite; } Resultado;

static void verificar(int ok) {
    if (!ok) { fputs("Acao ou transicao invalida.\n",stderr); exit(1); }
}

static Resultado campanha(Equipe *e, int rota, int semente, int escolhido, Caminho ramo) {
    srand(semente);
    Jogo j={0};
    Resultado r={0};
    verificar(jogo_inicializar_campanha(&j,e));
    NivelId passos[]={CLAREIRA,rota&1?RUINAS:FLORESTA,ACAMPAMENTO,
                      rota&2?TORRE:PANTANO,NIVEL_FORTALEZA,TRONO};
    for (int i=0;i<6 && j.estado==JOGO_VITORIA_COMBATE;i++) {
        verificar(jogo_entrar_nivel(&j,passos[i]));
        if(j.nivel==ACAMPAMENTO) {
            for(int k=0;k<3;k++) if(j.batalha.jogadores[k].vivo) r.elegivel|=1<<k;
            if (ramo!=BASE) verificar(jogo_especializar(&j,escolhido,ramo));
            verificar(jogo_descansar(&j));
            continue;
        }
        if (j.nivel==TRONO) r.chefe=1;
        for (int t=0;t<300 && j.estado==JOGO_EM_ANDAMENTO;t++) {
            if (jogo_eh_turno_jogador(&j)) verificar(decidir(&j,&r.curas));
            else verificar(jogo_executar_turno_inimigo(&j));
        }
        if (j.estado==JOGO_EM_ANDAMENTO) { r.limite=1; break; }
    }
    r.venceu=j.estado==JOGO_VITORIA;
    jogo_finalizar(&j);
    return r;
}

typedef struct { int n,base,ganhos,perdas; } Pares;

int main(void) {
    const char *nomes[]={"Base","Berserker","Templario","Assassino","Sniper","Ajudante","Vampira"};
    const char *rotas[]={"Floresta-Pantano","Ruinas-Pantano","Floresta-Torre","Ruinas-Torre"};
    Pares pares[TOTAL_CAMINHOS]={0};
    int puros[TOTAL_CAMINHOS]={0}, pares_puros[TOTAL_CAMINHOS]={0};
    int vitorias[4]={0}, chefe[4]={0}, total=0,curas=0,limites=0;
    puts("27 formacoes ordenadas x 4 rotas x sementes de 0 a 99. G = guerreiro, A = arqueiro, M = mago.");
    puts("Base: vitorias por formacao em 400 campanhas sem especializacao.");
    for (int c=0;c<27;c++) {
        Equipe e={{{c%3,"A"},{c/3%3,"B"},{c/9,"C"}}};
        int v=0;
        for(int rota=0;rota<4;rota++) for(int k=0;k<100;k++) {
            Resultado b=campanha(&e,rota,k,-1,BASE);
            v+=b.venceu; vitorias[rota]+=b.venceu; chefe[rota]+=b.chefe;
            limites+=b.limite; curas+=b.curas; total++;
            for (int i=0;i<3;i++) if (b.elegivel&(1<<i)) {
                for(int ramo=1+2*e.heroi[i].classe;ramo<=2+2*(int)e.heroi[i].classe;ramo++) {
                    Resultado r=campanha(&e,rota,k,i,ramo);
                    verificar(r.elegivel==b.elegivel);
                    if(c==0 || c==13 || c==26) { puros[ramo]+=r.venceu; pares_puros[ramo]++; }
                    Pares *p=&pares[ramo];
                    p->n++; p->base+=b.venceu;
                    p->ganhos+=!b.venceu && r.venceu;
                    p->perdas+=b.venceu && !r.venceu;
                    limites+=r.limite;
                }
            }
        }
        printf("%c%c%c %d\n","GAM"[c%3],"GAM"[c/3%3],"GAM"[c/9],v);
    }
    printf("Base: %d campanhas, %d cartas de cura usadas.\n",total,curas);
    for(int i=0;i<4;i++) printf("%-18s %d chegaram ao chefe, %d/2700 venceram.\n",rotas[i],chefe[i],vitorias[i]);
    puts("Cada par usa mesma semente, rota e trio. Especializa somente o heroi vivo selecionado no acampamento.");
    puts("Classes repetidas geram um par por posicao viva. As bases podem se repetir. Ganhos/perdas = reversoes.");
    for(int i=1;i<TOTAL_CAMINHOS;i++) {
        Pares p=pares[i];
        verificar(p.n>0);
        printf("%-10s %5d pares | base %5d | ramo %5d | ganhos %4d | perdas %4d | %+.2f pp\n",
               nomes[i],p.n,p.base,p.base+p.ganhos-p.perdas,p.ganhos,p.perdas,100.0*(p.ganhos-p.perdas)/p.n);
    }
    puts("Trios da mesma classe: campanhas vencidas ao especializar uma posicao por vez.");
    for(int i=1;i<TOTAL_CAMINHOS;i++) printf("%-10s %d/%d\n",nomes[i],puros[i],pares_puros[i]);
    printf("Combates que atingiram 300 acoes sem desfecho: %d\n",limites);
    puts("Heuristica fixa: prioriza abates, area e controle; considera cura com ate metade da vida.");
    puts("Os resultados dependem do rand() da plataforma. Nao estimam o desempenho de jogadores humanos.");
    return limites!=0;
}
