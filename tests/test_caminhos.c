#include "../src/jogo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Prepara o ponto da campanha em que ocorre a escolha.
// As rotas completas são exercitadas por test_campanha.c.
static void testar(Caminho caminho) {
    ClasseHeroi classe=(caminho-1)/2;
    Equipe e={{{classe,"A"},{classe,"B"},{classe,"C"}}};
    Jogo j;
    assert(jogo_inicializar_campanha(&j,&e));
    assert(!jogo_especializar(&j,0,caminho));
    j.nivel=ACAMPAMENTO;
    Personagem *p=j.batalha.jogadores;
    assert(!jogo_especializar(&j,-1,caminho));
    assert(!jogo_especializar(&j,3,caminho));
    assert(!jogo_especializar(&j,0,BASE));
    assert(!jogo_especializar(&j,0,TOTAL_CAMINHOS));
    assert(!jogo_especializar(&j,0,classe==MAGO?SNIPER:VAMPIRA));
    p[0].vivo=0;
    assert(!jogo_especializar(&j,0,caminho));
    p[0].vivo=1;
    int ordem[POR_CLASSE];
    for(int i=0;i<POR_CLASSE;i++) ordem[i]=cartaNaPosicao(j.baralhos[0],i+1);
    assert(jogo_especializar(&j,0,caminho));
    assert(!jogo_especializar(&j,0,caminho));
    assert(!jogo_especializar(&j,1,caminho));
    assert(jogo_descansar(&j));
    assert(!jogo_especializar(&j,1,caminho));
    assert(jogo_entrar_nivel(&j,TORRE));
    assert(p[0].caminho==caminho && p[1].caminho==BASE);
    int variantes=0;
    for(int i=0;i<POR_CLASSE;i++){
        int id=ordem[i];
        assert(id==cartaNaPosicao(j.baralhos[0],i+1));
        Carta v=carta_do_heroi(&j,p,id);
        Carta original=carta_do_heroi(&j,p+1,id);
        assert(!strcmp(j.cartas[id].nome,original.nome));
        if(strcmp(v.nome,original.nome)) variantes++;
    }
    assert(variantes==2);
    Personagem *alvo=j.batalha.inimigos;
    p[0].vida=20; p[1].vida=1;
    int inicial=classe*POR_CLASSE;
    int segundo=inicial+(classe==GUERREIRO?3:1);
    for(int i=0;i<2;i++) {
        int id=i?segundo:inicial;
        // Posiciona o herói no turno e a carta desejada no topo da fila.
        j.batalha.turno.proximo=0;
        for(int k=0;k<POR_CLASSE && cartaNaPosicao(j.baralhos[0],1)!=id;k++)
            rotacionarCarta(j.baralhos[0]);
        alvo->vida=i && caminho==ASSASSINO?20:40;
        assert(jogo_usar_no_alvo(&j,1,0));
        switch(caminho) {
            case BERSERKER: assert(alvo->vida==(i?16:20)); break;
            case TEMPLARIO: assert(p[1].status[ESCUDO]==(i?6:4)); break;
            case ASSASSINO: assert(i? !alvo->vivo : alvo->status[VENENO]==2); break;
            case SNIPER: assert(i? alvo->vida==14 : alvo->status[MARCA]==1); break;
            case AJUDANTE: assert(p[1].vida==(i?12:9)); break;
            case VAMPIRA: assert(p[0].vida==(i?31:25)); break;
            default: assert(0);
        }
    }
    jogo_finalizar(&j);
    assert(jogo_inicializar_campanha(&j,&e));
    assert(p[0].caminho==BASE);
    j.nivel=ACAMPAMENTO;
    assert(jogo_descansar(&j));
    assert(!jogo_especializar(&j,0,caminho));
    jogo_finalizar(&j);
}

int main(void) {
    for(int c=BERSERKER;c<TOTAL_CAMINHOS;c++) testar(c);
    puts("Seis caminhos, 12 variantes, escolha unica, isolamento e reinicio OK");
}
