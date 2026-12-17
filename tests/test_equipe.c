#include "../src/jogo.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void) {
    Jogo jogo = {0};
    Equipe e = {{{MAGO,"João"},{MAGO,"Ana"},{GUERREIRO,"Bia"}}};
    assert(!equipe_valida(&(Equipe){0}));
    for (int i=0; i<27; i++) {
        for (int j=0, k=i;j<3;j++,k/=3) e.heroi[j].classe=k%3;
        assert(jogo_inicializar(&jogo,&e));
        for (int j=0;j<3;j++) {
            const Personagem *p = jogo_obter_jogador(&jogo,j);
            assert(!strcmp(p->nome,e.heroi[j].nome) && p->classe==e.heroi[j].classe);
            int vistos=0;
            for (int k=1;k<=POR_CLASSE;k++) {
                int id=cartaNaPosicao(jogo.baralhos[j],k);
                assert(id>=0 && id<NUM_CARTAS && id/POR_CLASSE==p->classe);
                vistos |= 1<<(id%POR_CLASSE);
            }
            assert(vistos==(1<<POR_CLASSE)-1);
        }
        int antes[2][POR_CLASSE];
        for (int j=1;j<=2;j++)
            for (int k=0;k<POR_CLASSE;k++) antes[j-1][k]=cartaNaPosicao(jogo.baralhos[j],k+1);
        int id=cartaNaPosicao(jogo.baralhos[0],2);
        assert(jogo_usar_carta(&jogo,2));
        assert(cartaNaPosicao(jogo.baralhos[0],POR_CLASSE)==id);
        for (int j=1;j<=2;j++)
            for (int k=0;k<POR_CLASSE;k++) assert(antes[j-1][k]==cartaNaPosicao(jogo.baralhos[j],k+1));
        jogo_finalizar(&jogo);
    }
    strcpy(e.heroi[0].nome,"1234567890123");
    assert(!equipe_valida(&e));
    puts("27 trios, nomes e filas independentes: OK");
}
