#include "../src/jogo.h"
#include "../src/placar.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define ARQ "placar_teste.txt"

static void testar_modo_sereno_jogo(void) {
    Equipe e = {{{GUERREIRO, "Vó Ana"}, {ARQUEIRO, "Tio Rui"}, {MAGO, "Dona Lia"}}};
    Jogo classico = {0}, sereno = {0};

    assert(jogo_inicializar_campanha(&classico, &e));
    assert(!classico.modo_sereno);
    assert(classico.batalha.jogadores[0].vida_max == 75);
    assert(classico.batalha.jogadores[1].vida_max == 60);
    assert(classico.batalha.jogadores[2].vida_max == 50);
    assert(jogo_cura_acampamento(&classico) == CURA_ACAMPAMENTO);

    assert(jogo_inicializar_campanha_modo(&sereno, &e, 1));
    assert(sereno.modo_sereno == 1);
    assert(sereno.batalha.jogadores[0].vida_max == 95);
    assert(sereno.batalha.jogadores[1].vida_max == 75);
    assert(sereno.batalha.jogadores[2].vida_max == 65);
    assert(jogo_cura_acampamento(&sereno) == CURA_ACAMPAMENTO_SERENO);
    assert(jogo_contar_sobreviventes(&sereno) == 3);

    // Descanso no acampamento cura 27 PV no Modo Sereno
    sereno.nivel = FLORESTA;
    assert(jogo_entrar_nivel(&sereno, ACAMPAMENTO));
    sereno.batalha.jogadores[0].vida = 40;
    assert(jogo_descansar(&sereno));
    assert(sereno.batalha.jogadores[0].vida == 67);

    jogo_finalizar(&classico);
    jogo_finalizar(&sereno);
    puts("Modo Sereno: vida inicial (+25%) e cura de acampamento (27 PV) OK");
}

static void testar_pontuacao_justa(void) {
    // Modo Sereno NÃO penaliza jogar com calma (30 turnos vs 90 turnos = mesma pontuação!)
    int sereno_rapido = placar_calcular_pontos(MODO_SERENO, 5, 30, 3, 45);
    int sereno_calmo = placar_calcular_pontos(MODO_SERENO, 5, 90, 3, 45);
    assert(sereno_rapido == sereno_calmo);
    assert(sereno_calmo == 1100 + 160 + 270 + 90); // 1620 pts

    // Modo Sereno valoriza cura e sobreviventes
    assert(placar_calcular_pontos(MODO_SERENO, 5, 50, 3, 60) >
           placar_calcular_pontos(MODO_SERENO, 5, 50, 3, 10));
    assert(placar_calcular_pontos(MODO_SERENO, 5, 50, 3, 30) >
           placar_calcular_pontos(MODO_SERENO, 5, 50, 1, 30));

    // Modo Clássico valoriza rapidez
    int classico_rapido = placar_calcular_pontos(MODO_CLASSICO, 5, 28, 3, 0);
    int classico_lento = placar_calcular_pontos(MODO_CLASSICO, 5, 55, 3, 0);
    assert(classico_rapido == 1600);
    assert(classico_rapido > classico_lento);

    // Competição equilibrada: campanha cuidadosa no Sereno compete de igual para igual com campanha rápida no Clássico!
    assert(sereno_calmo > classico_rapido); // 1620 vs 1600!
    int classico_medio = placar_calcular_pontos(MODO_CLASSICO, 5, 36, 2, 10);
    assert(classico_medio == 1490);
    assert(sereno_calmo > classico_medio);

    // Sem fase vencida = 0 pontos
    assert(placar_calcular_pontos(MODO_CLASSICO, 0, 10, 0, 20) == 0);
    assert(placar_calcular_pontos(MODO_SERENO, 0, 10, 0, 20) == 0);
    puts("Pontuacao justa: Clássico (rapidez) vs Sereno (cuidado sem pressa) OK");
}

static void testar_persistencia_e_duelo(void) {
    Placar p;
    char msg[256];
    remove(ARQ);
    assert(!placar_carregar(ARQ, &p));
    assert(placar_lider(&p, NULL) == PLACAR_SEM_DUELO);
    placar_resumo_duelo(&p, msg, sizeof msg);
    assert(strstr(msg, "Modo Clássico") && strstr(msg, "Modo Sereno"));

    // Registra Clássico (ex.: netinho jogando rápido)
    RegistroModo r_c = placar_criar_registro(MODO_CLASSICO, 5, 34, 2, 12, 320, "Lucas, Leo, Max");
    assert(placar_registrar(ARQ, MODO_CLASSICO, r_c, &p) == 1);
    assert(p.partidas[MODO_CLASSICO] == 1);
    assert(p.melhor[MODO_CLASSICO].pontos == r_c.pontos);
    assert(placar_lider(&p, NULL) == PLACAR_SEM_DUELO);

    // Registra Sereno (ex.: avó jogando com calma, todos vivos e usando cura)
    RegistroModo r_s = placar_criar_registro(MODO_SERENO, 5, 62, 3, 45, 340, "Vó Ana, Rui, Lia");
    assert(placar_registrar(ARQ, MODO_SERENO, r_s, &p) == 1);
    assert(p.partidas[MODO_SERENO] == 1);
    int diff = 0;
    assert(placar_lider(&p, &diff) == MODO_SERENO);
    assert(diff == r_s.pontos - r_c.pontos && diff > 0);

    // Recarrega do disco e verifica
    Placar lido;
    assert(placar_carregar(ARQ, &lido));
    assert(lido.melhor[MODO_CLASSICO].pontos == r_c.pontos);
    assert(lido.melhor[MODO_SERENO].pontos == r_s.pontos);
    assert(strcmp(lido.melhor[MODO_SERENO].equipe, "Vó Ana, Rui, Lia") == 0);

    // Resultado menor não sobrescreve o recorde, mas conta partida
    RegistroModo r_s2 = placar_criar_registro(MODO_SERENO, 2, 20, 0, 10, 90, "Teste");
    assert(placar_registrar(ARQ, MODO_SERENO, r_s2, &p) == 0);
    assert(p.partidas[MODO_SERENO] == 2);
    assert(p.melhor[MODO_SERENO].pontos == r_s.pontos);

    // Mensagem de comparação
    placar_comparar_partida(&p, MODO_SERENO, r_s.pontos, msg, sizeof msg);
    assert(strstr(msg, "Superou") != NULL);
    placar_comparar_partida(&p, MODO_CLASSICO, r_c.pontos, msg, sizeof msg);
    assert(strstr(msg, "Faltaram") != NULL);

    // Arquivo corrompido volta zerado
    FILE *f = fopen(ARQ, "w");
    assert(f);
    fputs("lixo invalido\n", f);
    fclose(f);
    assert(!placar_carregar(ARQ, &lido));
    assert(lido.melhor[MODO_CLASSICO].pontos == 0);

    remove(ARQ);
    puts("Placar comparativo: salvar, carregar, lider e mensagens OK");
}

int main(void) {
    testar_modo_sereno_jogo();
    testar_pontuacao_justa();
    testar_persistencia_e_duelo();
    return 0;
}
