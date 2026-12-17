#include "../src/jogo.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void vencer(Jogo *j, NivelId nivel) {
    assert(jogo_entrar_nivel(j,nivel));
    assert(j->estado==JOGO_EM_ANDAMENTO);
    assert(j->batalha.quantidade_inimigos==niveis[nivel].quantidade);
    assert(j->combate_atual==niveis[nivel].etapa);
    assert(jogo_eh_chefe(j)==(nivel==TRONO));
    assert(!jogo_entrar_nivel(j,ACAMPAMENTO));
    for(int i=0;i<niveis[nivel].quantidade;i++) {
        Personagem *p=&j->batalha.inimigos[i];
        assert(p->vida==niveis[nivel].vida[i] && p->especie==niveis[nivel].tipos[i]);
    }
    for(int rodada=0;j->estado==JOGO_EM_ANDAMENTO && rodada<300;rodada++) {
        if (jogo_eh_turno_jogador(j)) {
            int pos=jogo_escolher_acao_automatica(j);
            assert(jogo_usar_carta(j,pos));
        } else assert(jogo_executar_turno_inimigo(j));
    }
    assert(j->estado==(nivel==TRONO?JOGO_VITORIA:JOGO_VITORIA_COMBATE));
}

static void rota(NivelId primeiro,NivelId segundo) {
    Jogo j={0};
    Equipe e={{{GUERREIRO,"A"},{GUERREIRO,"B"},{GUERREIRO,"C"}}};
    srand(17);
    assert(jogo_inicializar_campanha(&j,&e));
    assert(j.nivel==TOTAL_NIVEIS && !j.combate_atual);
    assert(!jogo_entrar_nivel(&j,TRONO));
    assert(!jogo_descansar(&j));
    assert(!jogo_iniciar_combate(&j,3));
    vencer(&j,CLAREIRA);
    assert(!jogo_entrar_nivel(&j,CLAREIRA));
    assert(!jogo_entrar_nivel(&j,ACAMPAMENTO));
    vencer(&j,primeiro);
    assert(!jogo_entrar_nivel(&j,segundo));
    int ordem[POR_CLASSE];
    for(int i=0;i<POR_CLASSE;i++) ordem[i]=cartaNaPosicao(j.baralhos[0],i+1);
    assert(jogo_entrar_nivel(&j,ACAMPAMENTO));
    assert(!jogo_entrar_nivel(&j,segundo));
    Personagem *p=j.batalha.jogadores;
    p[0].vida=50;
    p[1].vida=74;
    assert(jogo_descansar(&j));
    assert(!jogo_descansar(&j));
    assert(p[0].vida==68 && p[1].vida==75);
    for(int i=0;i<POR_CLASSE;i++) assert(ordem[i]==cartaNaPosicao(j.baralhos[0],i+1));
    vencer(&j,segundo);
    assert(!jogo_entrar_nivel(&j,ACAMPAMENTO));
    assert(!jogo_descansar(&j));
    vencer(&j,NIVEL_FORTALEZA);
    vencer(&j,TRONO);
    assert(!jogo_entrar_nivel(&j,CLAREIRA));
    jogo_finalizar(&j);
}

int main(void) {
    assert(!nivel_disponivel((NivelId)-1,CLAREIRA));
    assert(!nivel_disponivel(CLAREIRA,TOTAL_NIVEIS));
    rota(FLORESTA,PANTANO);
    rota(FLORESTA,TORRE);
    rota(RUINAS,PANTANO);
    rota(RUINAS,TORRE);
    puts("Campanha: 4 rotas, transicoes, cura unica e chefe OK");
}
