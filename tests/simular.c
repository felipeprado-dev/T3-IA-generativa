#include "../src/jogo.h"
#include <stdio.h>
#include <stdlib.h>
// Prioriza abates, controle, dano em área e alvos com pouca vida.
// Não usa cura e não simula um jogador humano.
static int jogar(Jogo *j) {
    int mao[3], n=jogo_obter_mao_atual(j,mao);
    int melhor=-1,pos=0,alvo=0,vivos=0;
    for(int i=0;i<j->batalha.quantidade_inimigos;i++) vivos+=j->batalha.inimigos[i].vivo;
    for(int k=0;k<n;k++) {
        Carta c=j->cartas[mao[k]];
        if (c.tipo!='A') continue;
        for(int i=0;i<j->batalha.quantidade_inimigos;i++) {
            Personagem *p=&j->batalha.inimigos[i];
            if(!p->vivo) continue;
            int valor=c.efeito*(c.area?vivos:1);
            if(c.efeito>=p->vida) valor+=40;
            if(!c.area && p->vida<p->vida_max) valor+=3;
            if(c.habilidade==PRISAO && !p->status[IMUNE] && !p->status[GELO]) valor+=j->carta_inimigo.efeito;
            if(c.habilidade==TERREMOTO) valor+=vivos*4;
            if(c.habilidade==QUEBRA || c.habilidade==MARCAR) valor+=7;
            if(c.habilidade==VENENOSA || c.habilidade==BOLA_FOGO || c.habilidade==ESPADADA) valor+=5;
            if(c.habilidade==RELAMPAGO) valor+=5*(vivos-1);
            if(valor>melhor) {melhor=valor; alvo=i; pos=k+1;}
        }
    }
    return jogo_usar_no_alvo(j,pos,alvo);
}
int main(int argc,char **argv) {
    (void)argv;
    int total=0;
    for(int c=0;c<27;c++){
        Equipe e={{{c%3,"A"},{c/3%3,"B"},{c/9,"C"}}};
        int wins=0;
        for(int k=0;k<100;k++) {
            srand(k); Jogo j={0};
            if(!jogo_inicializar(&j,&e)) return 1;
            srand(k);
            for(int r=0;r<300;r++) {
                if (j.estado==JOGO_VITORIA_COMBATE) jogo_proximo_combate(&j);
                if (j.estado!=JOGO_EM_ANDAMENTO) break;
                if(jogo_eh_turno_jogador(&j)) {
                    int pos=jogo_escolher_acao_automatica(&j);
                    if (!(argc>1 ? jogar(&j) : jogo_usar_carta(&j,pos))) return 2;
                } else jogo_executar_turno_inimigo(&j);
            }
            if(j.estado==JOGO_VITORIA)wins++;
            jogo_finalizar(&j);
        }
        printf("%c%c%c: %d/100\n","GAM"[c%3],"GAM"[c/3%3],"GAM"[c/9],wins);
        total+=wins;
    }
    printf("total %d/2700\n",total);
}
