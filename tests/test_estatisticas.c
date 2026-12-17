#include "../src/jogo.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static Batalha batalha_falsa(void) {
    Batalha b = {0};
    b.quantidade_jogadores = 3;
    b.quantidade_inimigos = 2;
    for (int i = 0; i < 3; i++) b.jogadores[i].vida = 40;
    for (int i = 0; i < 2; i++) b.inimigos[i].vida = 30;
    return b;
}

static void contagem_manual(void) {
    Estatisticas e;
    estatisticas_zerar(&e);
    assert(e.turnos == 0 && e.dano_total == 0 && e.cura_total == 0);
    assert(estatisticas_melhor_heroi(&e) == -1);

    Batalha b = batalha_falsa();
    // Herói 1 tira 10 e 5 dos inimigos e cura 8 de um aliado.
    FotoVidas antes = estatisticas_foto(&b);
    b.inimigos[0].vida -= 10;
    b.inimigos[1].vida -= 5;
    b.jogadores[2].vida += 8;
    estatisticas_registrar(&e, antes, &b, 1);
    assert(e.turnos == 1 && e.dano_total == 15 && e.cura_total == 8);
    assert(e.dano_heroi[1] == 15 && e.dano_heroi[0] == 0);
    assert(estatisticas_melhor_heroi(&e) == 1);

    // Turno do inimigo: veneno tira 3 dele e ele bate 12 num herói.
    antes = estatisticas_foto(&b);
    b.inimigos[0].vida -= 3;
    b.jogadores[0].vida -= 12;
    estatisticas_registrar(&e, antes, &b, -1);
    assert(e.turnos == 1);
    assert(e.dano_total == 18 && e.cura_total == 8);
    assert(e.dano_heroi[0] + e.dano_heroi[1] + e.dano_heroi[2] == 15);

    // Rotação: conta turno, sem dano.
    estatisticas_registrar(&e, estatisticas_foto(&b), &b, 0);
    assert(e.turnos == 2 && e.dano_total == 18);

    // Empate fica com o primeiro herói.
    antes = estatisticas_foto(&b);
    b.inimigos[1].vida -= 15;
    estatisticas_registrar(&e, antes, &b, 0);
    assert(e.dano_heroi[0] == 15 && estatisticas_melhor_heroi(&e) == 0);

    // Entradas inválidas não alteram nada.
    Estatisticas copia = e;
    estatisticas_registrar(&e, antes, NULL, 0);
    estatisticas_registrar(NULL, antes, &b, 0);
    assert(e.turnos == copia.turnos && e.dano_total == copia.dano_total);
    assert(estatisticas_melhor_heroi(NULL) == -1);
}

static int vida_inimigos(const Jogo *j) {
    int soma = 0;
    for (int i = 0; i < j->batalha.quantidade_inimigos; i++) soma += j->batalha.inimigos[i].vida;
    return soma;
}

static void contagem_no_jogo(void) {
    Jogo j = {0};
    Equipe e = {{{GUERREIRO, "A"}, {ARQUEIRO, "B"}, {MAGO, "C"}}};
    srand(17);
    assert(jogo_inicializar_campanha(&j, &e));
    const Estatisticas *s = jogo_obter_estatisticas(&j);
    assert(s->turnos == 0 && s->dano_total == 0 && s->cura_total == 0 && s->fases == 0);
    assert(jogo_entrar_nivel(&j, CLAREIRA));

    int dano_visto = 0, turnos_vistos = 0;
    for (int rodada = 0; j.estado == JOGO_EM_ANDAMENTO && rodada < 300; rodada++) {
        int antes = vida_inimigos(&j);
        if (jogo_eh_turno_jogador(&j)) {
            int pos = jogo_escolher_acao_automatica(&j);
            if (pos == ACAO_ROTACIONAR) assert(jogo_rotacionar_baralho(&j));
            else assert(jogo_usar_carta(&j, pos));
            turnos_vistos++;
        } else assert(jogo_executar_turno_inimigo(&j));
        int depois = vida_inimigos(&j);
        if (antes > depois) dano_visto += antes - depois;
        assert(s->turnos == turnos_vistos && s->dano_total == dano_visto);
    }
    assert(j.estado == JOGO_VITORIA_COMBATE && s->fases == 1);
    int soma = s->dano_heroi[0] + s->dano_heroi[1] + s->dano_heroi[2];
    assert(soma > 0 && soma <= s->dano_total);
    int m = estatisticas_melhor_heroi(s);
    for (int i = 0; i < 3; i++) assert(s->dano_heroi[m] >= s->dano_heroi[i]);

    // Campanha nova zera tudo.
    jogo_finalizar(&j);
    assert(jogo_inicializar_campanha(&j, &e));
    s = jogo_obter_estatisticas(&j);
    assert(s->turnos == 0 && s->dano_total == 0 && s->cura_total == 0 && s->fases == 0);
    for (int i = 0; i < 3; i++) assert(s->dano_heroi[i] == 0);
    jogo_finalizar(&j);
}

static void cura_no_jogo(void) {
    Jogo j = {0};
    Equipe e = {{{GUERREIRO, "A"}, {GUERREIRO, "B"}, {GUERREIRO, "C"}}};
    srand(5);
    assert(jogo_inicializar_campanha(&j, &e));
    assert(jogo_entrar_nivel(&j, CLAREIRA));
    int curou = 0;
    for (int rodada = 0; j.estado == JOGO_EM_ANDAMENTO && rodada < 200 && !curou; rodada++) {
        if (!jogo_eh_turno_jogador(&j)) { assert(jogo_executar_turno_inimigo(&j)); continue; }
        Personagem *ator = jogo_personagem_atual(&j);
        int ids[CARTAS_MAO], n = jogo_obter_mao_atual(&j, ids), pos = 0;
        for (int i = 0; i < n; i++)
            if (carta_do_heroi(&j, ator, ids[i]).tipo == 'C') pos = i + 1;
        if (!pos) { assert(jogo_rotacionar_baralho(&j)); continue; }
        Carta c = carta_do_heroi(&j, ator, ids[pos - 1]);
        ator->vida = 20;
        int antes = jogo_obter_estatisticas(&j)->cura_total;
        assert(jogo_usar_no_alvo(&j, pos, ator->numero_baralho));
        assert(jogo_obter_estatisticas(&j)->cura_total == antes + c.efeito);
        curou = 1;
    }
    assert(curou);
    jogo_finalizar(&j);
}

int main(void) {
    contagem_manual();
    contagem_no_jogo();
    cura_no_jogo();
    printf("Estatisticas: turnos, dano, cura, fases, melhor heroi e reinicio OK\n");
    return 0;
}
