#include "jogo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Configurações anteriores para comparação e testes de regressão.
static const Nivel classicos[NUM_COMBATES] = {
    {"Primeiro",3,{ERRANTE,LANCEIRO,XAMA},{40,40,40},10,1},
    {"Segundo",2,{LANCEIRO,XAMA},{65,65},14,2},
    {"Chefe",1,{OGRO},{160},18,3}
};
const int vida_classe[NUM_CLASSES] = {75,60,50};

static void pular_personagens_mortos(Jogo* jogo) {
    if (!jogo || jogo->batalha.turno.quantidade_personagens <= 0) return;

    int total = jogo->batalha.turno.quantidade_personagens;
    for (int i = 0; i < total; i++) {
        Personagem* atual = personagem_atual(&jogo->batalha.turno);
        if (atual && atual->vivo) return;
        avancar_turno(&jogo->batalha.turno);
    }
}

static void atualizar_estado_apos_acao(Jogo* jogo) {
    EstadoBatalha fim = verificar_fim_batalha(&jogo->batalha);
    if (fim != EM_ANDAMENTO) {
        for (int i=0;i<jogo->batalha.quantidade_jogadores;i++) {
            Personagem *p=&jogo->batalha.jogadores[i];
            memset(p->status,0,sizeof p->status);
        }
        for (int i=0;i<jogo->batalha.quantidade_inimigos;i++) {
            Personagem *p=&jogo->batalha.inimigos[i];
            memset(p->status,0,sizeof p->status);
        }
    }
    if (fim == DERROTA) {
        jogo->estado = JOGO_DERROTA;
        jogo_registrar_log(jogo, "DERROTA!");
    } else if (fim == VITORIA) {
        jogo->estatisticas.fases++;
        if (jogo_eh_chefe(jogo)) {
            jogo->estado = JOGO_VITORIA;
            jogo_registrar_log(jogo, "VITORIA FINAL!");
        } else {
            char msg[JOGO_TAM_LOG];
            jogo->estado = JOGO_VITORIA_COMBATE;
            snprintf(msg, sizeof msg, "VITORIA NO COMBATE %d!", jogo->combate_atual);
            jogo_registrar_log(jogo, msg);
        }
    } else {
        jogo->estado = JOGO_EM_ANDAMENTO;
        avancar_turno(&jogo->batalha.turno);
        pular_personagens_mortos(jogo);
    }
}

void jogo_registrar_log(Jogo* jogo, const char* mensagem) {
    if (!jogo || !mensagem) return;

    if (jogo->qtd_log < JOGO_MAX_LOG) {
        snprintf(jogo->log[jogo->qtd_log], JOGO_TAM_LOG, "%s", mensagem);
        jogo->qtd_log++;
    } else {
        for (int i = 1; i < JOGO_MAX_LOG; i++) {
            memcpy(jogo->log[i - 1], jogo->log[i], JOGO_TAM_LOG);
        }
        snprintf(jogo->log[JOGO_MAX_LOG - 1], JOGO_TAM_LOG, "%s", mensagem);
    }

    if (jogo->novos_logs < JOGO_MAX_LOG) {
        jogo->novos_logs++;
    }
}

int equipe_valida(const Equipe *e) {
    if (!e) return 0;
    for (int i = 0; i < MAX_JOGADORES; i++) {
        const Escolha *h = &e->heroi[i];
        if ((unsigned)h->classe >= NUM_CLASSES ||
            !memchr(h->nome, 0, sizeof h->nome) || h->nome[0] == ' ') return 0;
        int letras = 0;
        for (const unsigned char *p = (const unsigned char*)h->nome; *p; p++)
            if ((*p & 0xc0) != 0x80) letras++;
        if (!letras || letras > LIMITE_NOME) return 0;
    }
    return 1;
}

/* Cada classe ocupa um bloco consecutivo no catálogo. */
static void montar_catalogo(Jogo *jogo) {
    const Carta cartas[NUM_CARTAS] = {
        {ESPADADA,"Espadada","Sangra após atacar: 4 de dano (+2 turnos, máx. 4).",'A',0,12},
        {QUEBRA,"Quebra-Guarda","Vulnerável por +2 golpes diretos (+4 cada, máx. 4).",'A',0,8},
        {TERREMOTO,"Terremoto","Reduz o próximo ataque inimigo à metade (+1 turno, máx. 3).",'A',1,5},
        {INVESTIDA,"Investida","Bônus de 5 contra um alvo vulnerável.",'A',0,15},
        {FORTALEZA,"Fortaleza","Recupera vida e soma +8 de escudo (máx. 12).",'C',0,5},
        {FLECHADA,"Flechada","Ataque preciso em um único inimigo.",'A',0,13},
        {VENENOSA,"Flecha Venenosa","Veneno: 3 de dano (+3 turnos, máx. 5).",'A',0,7},
        {MARCAR,"Marcar Presa","Marca o alvo: +8 em ataque individual (máx. 2).",'A',0,6},
        {CHUVA,"Chuva de Setas","Bônus de 3 contra envenenados.",'A',1,6},
        {INSTINTO_SELVAGEM,"Instinto Selvagem","Próximo ataque individual recebe +5 (máx. 10).",'C',0,8},
        {PRISAO,"Prisão Glacial","Impede uma ação. Depois, imunidade por 2 turnos (chefe: 3).",'A',0,6},
        {BOLA_FOGO,"Bola de Fogo","Queimadura: 4 de dano (+2 turnos, máx. 4).",'A',0,8},
        {RELAMPAGO,"Relâmpago","Próximo golpe causa 5 aos outros inimigos.",'A',0,10},
        {NEVASCA,"Nevasca","Bônus de 6 contra inimigos congelados.",'A',1,6},
        {LUZ,"Luz Arcana","Recupera a vida de um aliado vivo.",'C',0,10}
    };
    memcpy(jogo->cartas,cartas,sizeof cartas);
    jogo->carta_inimigo = (Carta){SOCO,"Soco","Ataque inimigo",'A',0,10};
}

int jogo_vida_inicial(ClasseHeroi classe, int modo_sereno) {
    if (classe < 0 || classe >= NUM_CLASSES) return 0;
    static const int vida_sereno[NUM_CLASSES] = {95, 75, 65};
    return modo_sereno ? vida_sereno[classe] : vida_classe[classe];
}

int jogo_cura_acampamento(const Jogo *jogo) {
    return (jogo && jogo->modo_sereno) ? CURA_ACAMPAMENTO_SERENO : CURA_ACAMPAMENTO;
}

int jogo_contar_sobreviventes(const Jogo *jogo) {
    if (!jogo) return 0;
    int vivos = 0;
    for (int i = 0; i < jogo->batalha.quantidade_jogadores && i < MAX_JOGADORES; i++) {
        if (jogo->batalha.jogadores[i].vivo) vivos++;
    }
    return vivos;
}

static int montar_equipe(Jogo* jogo, const Equipe *e, int modo_sereno) {
    if (!jogo || !equipe_valida(e)) return 0;
    memset(jogo, 0, sizeof *jogo);
    jogo->modo_sereno = modo_sereno ? 1 : 0;
    montar_catalogo(jogo);
    jogo->batalha.quantidade_jogadores = MAX_JOGADORES;
    for (int i = 0; i < MAX_JOGADORES; i++) {
        const Escolha *h = &e->heroi[i];
        Personagem *p = &jogo->batalha.jogadores[i];
        int vida = jogo_vida_inicial(h->classe, jogo->modo_sereno);
        *p = criar_personagem(h->nome, vida, vida, 12 - 2*i, 1, i);
        p->classe = h->classe;
        jogo->baralhos[i] = criarBaralho();
        if (!jogo->baralhos[i]) goto erro;
        int ids[POR_CLASSE];
        for (int k = 0; k < POR_CLASSE; k++) ids[k] = h->classe * POR_CLASSE + k;
        for (int k = POR_CLASSE - 1; k >= 0; k--) {
            int j = rand() % (k + 1);
            if (!inserirCarta(jogo->baralhos[i], ids[j])) goto erro;
            ids[j] = ids[k];
        }
    }
    jogo->nivel = TOTAL_NIVEIS;
    estatisticas_zerar(&jogo->estatisticas);
    return 1;
erro:
    jogo_finalizar(jogo);
    return 0;
}

void jogo_finalizar(Jogo* jogo) {
    if (!jogo) return;

    for (int i = 0; i < MAX_JOGADORES; i++) {
        if (jogo->baralhos[i]) {
            liberarBaralho(jogo->baralhos[i]);
            jogo->baralhos[i] = NULL;
        }
    }
}

int jogo_inicializar(Jogo *jogo, const Equipe *e) {
    return montar_equipe(jogo,e,0) && jogo_iniciar_combate(jogo,1);
}

int jogo_inicializar_campanha_modo(Jogo *jogo, const Equipe *e, int modo_sereno) {
    if (!montar_equipe(jogo,e,modo_sereno)) return 0;
    jogo->campanha=1;
    jogo->estado=JOGO_VITORIA_COMBATE;
    return 1;
}

int jogo_inicializar_campanha(Jogo *jogo, const Equipe *e) {
    return jogo_inicializar_campanha_modo(jogo, e, 0);
}

static int preparar_combate(Jogo *jogo, const Nivel *ficha) {
    jogo->acao = (Acao){0};
    jogo->combate_atual = ficha->etapa;
    jogo->carta_inimigo.efeito = ficha->dano;
    for (int i=0;i<MAX_JOGADORES;i++)
        memset(jogo->batalha.jogadores[i].status,0,sizeof jogo->batalha.jogadores[i].status);
    jogo->novos_logs = 0;
    int chefe = jogo_eh_chefe(jogo);
    int qtd_inimigos = ficha->quantidade;
    jogo->batalha.quantidade_inimigos = qtd_inimigos;
    for (int i = 0; i < qtd_inimigos; i++) {
        static const char *nomes[] = {"Errante", "Lanceiro", "Xamã", "Ogro"};
        TipoInimigo tipo = ficha->tipos[i];
        int vida = ficha->vida[i];
        Personagem *p = &jogo->batalha.inimigos[i];
        *p = criar_personagem(nomes[tipo], vida, vida, 9, 0, 0);
        preparar_inimigo(p, tipo);
        atualizar_intencao(p, &jogo->batalha, ficha->dano);
    }

    /* Referencias para os personagens dentro de jogo->batalha. */
    Personagem* participantes[MAX_JOGADORES + MAX_INIMIGOS];
    int n = 0;
    for (int i = 0; i < jogo->batalha.quantidade_jogadores; i++) {
        participantes[n++] = &jogo->batalha.jogadores[i];
    }
    for (int i = 0; i < jogo->batalha.quantidade_inimigos; i++) {
        participantes[n++] = &jogo->batalha.inimigos[i];
    }

    jogo->batalha.turno = criar_turno(participantes, n);

    EstadoBatalha fim = verificar_fim_batalha(&jogo->batalha);
    if (fim == DERROTA) {
        jogo->estado = JOGO_DERROTA;
    } else if (fim == VITORIA) {
        jogo->estado = chefe ? JOGO_VITORIA : JOGO_VITORIA_COMBATE;
    } else {
        jogo->estado = JOGO_EM_ANDAMENTO;
        pular_personagens_mortos(jogo);
    }

    char msg[JOGO_TAM_LOG];
    snprintf(msg, sizeof msg, "=== COMBATE %d: %d participantes ===", ficha->etapa, n);
    jogo_registrar_log(jogo, msg);

    return 1;
}

int jogo_iniciar_combate(Jogo *jogo, int numero_combate) {
    if (!jogo || jogo->campanha || numero_combate<1 || numero_combate>NUM_COMBATES) return 0;
    return preparar_combate(jogo,&classicos[numero_combate-1]);
}

int jogo_entrar_nivel(Jogo *jogo, NivelId destino) {
    if (!jogo || !jogo->campanha || jogo->estado!=JOGO_VITORIA_COMBATE ||
        !nivel_disponivel(jogo->nivel,destino) ||
        (jogo->nivel==ACAMPAMENTO && !jogo->descansou)) return 0;
    jogo->nivel=destino;
    if (destino==ACAMPAMENTO) {
        jogo->acao=(Acao){0};
        jogo->batalha.quantidade_inimigos=0;
        jogo->batalha.turno=(Turno){0};
        return 1;
    }
    return preparar_combate(jogo,&niveis[destino]);
}

typedef struct {
    ClasseHeroi classe;
    const char *nome;
    const char *resumo;
    Carta variantes[2];
} Especializacao;

// Os mesmos IDs da fila apontam para variantes locais, sem alterar o catálogo.
static const Especializacao caminhos[TOTAL_CAMINHOS] = {
    [BERSERKER] = {GUERREIRO,"Berserker","+6 de dano com metade da vida ou menos.",{
        {ESPADADA,"Corte Furioso","Sangra 2 vezes. Com até 50% de vida, +6 de dano.",'A',0,14},
        {INVESTIDA,"Frenesi","+5 contra vulnerável. Com até 50% de vida, +6.",'A',0,18}
    }},
    [TEMPLARIO] = {GUERREIRO,"Templário","Protege o aliado mais ferido com escudo.",{
        {ESPADADA,"Corte Sagrado","Sangra (+2 turnos). Aliado ferido soma +4 de escudo (máx. 12).",'A',0,12},
        {INVESTIDA,"Bastião","+5 contra vulnerável. Aliado soma +6 de escudo (máx. 12).",'A',0,15}
    }},
    [ASSASSINO] = {ARQUEIRO,"Assassino","Envenena e executa alvos com até 50% de vida.",{
        {FLECHADA,"Dardo Tóxico","Veneno: 3 de dano (+2 turnos, máx. 5).",'A',0,13},
        {VENENOSA,"Execução","Veneno (+3 turnos, máx. 5). +10 contra até 50% de vida.",'A',0,10}
    }},
    [SNIPER] = {ARQUEIRO,"Sniper","Marca a presa e causa dano extra em marcados.",{
        {FLECHADA,"Mira Longa","Marca o alvo. Próximo ataque individual recebe +8.",'A',0,14},
        {VENENOSA,"Tiro Perfeito","Veneno por 3 turnos. +6 extras se o alvo tiver marca.",'A',0,12}
    }},
    [AJUDANTE] = {MAGO,"Ajudante","Congela ou queima e restaura a vida de aliados.",{
        {PRISAO,"Gelo Protetor","Congela por 1 ação. Cura 8 no aliado mais ferido.",'A',0,6},
        {BOLA_FOGO,"Chama Vital","Queima por 2 turnos. Cura 3 em cada aliado vivo.",'A',0,8}
    }},
    [VAMPIRA] = {MAGO,"Vampira","Recupera metade do dano direto, até 8 PV.",{
        {PRISAO,"Toque Frio","Congela por 1 ação. Drena metade do dano, até 8.",'A',0,10},
        {BOLA_FOGO,"Pacto Rubro","Queima por 2 turnos. Drena metade do dano, até 8.",'A',0,13}
    }}
};

static int caminho_valido(Caminho c) {
    return c>BASE && c<TOTAL_CAMINHOS;
}

const char *nome_caminho(Caminho c) {
    return caminho_valido(c) ? caminhos[c].nome : "Base";
}

const char *resumo_caminho(Caminho c) {
    return caminho_valido(c) ? caminhos[c].resumo : "Sem especialização";
}

int jogo_especializar(Jogo *j,int indice,Caminho c) {
    if (!j || !j->campanha || j->nivel!=ACAMPAMENTO || j->descansou ||
        !caminho_valido(c) || indice<0 || indice>=j->batalha.quantidade_jogadores) return 0;
    Personagem *p=&j->batalha.jogadores[indice];
    if (!p->vivo || caminhos[c].classe!=p->classe) return 0;
    for (int i=0;i<j->batalha.quantidade_jogadores;i++)
        if (j->batalha.jogadores[i].caminho!=BASE) return 0;
    p->caminho=c;
    jogo_registrar_log(j,caminhos[c].nome);
    return 1;
}

Carta carta_do_heroi(const Jogo *j,const Personagem *p,int id) {
    if (!j || id<0 || id>=NUM_CARTAS) return (Carta){0};
    if (p && caminho_valido(p->caminho)) {
        const Especializacao *esp=&caminhos[p->caminho];
        for(int i=0;i<2;i++)
            if ((int)esp->variantes[i].habilidade==id) return esp->variantes[i];
    }
    return j->cartas[id];
}

int jogo_descansar(Jogo *jogo) {
    if (!jogo || !jogo->campanha || jogo->nivel!=ACAMPAMENTO || jogo->descansou) return 0;
    int cura = jogo_cura_acampamento(jogo);
    for(int i=0;i<jogo->batalha.quantidade_jogadores;i++) {
        Personagem *p=&jogo->batalha.jogadores[i];
        curar(p,cura,p->vivo,p->vida_max);
    }
    jogo->descansou=1;
    return 1;
}

int jogo_proximo_combate(Jogo* jogo) {
    if (!jogo || jogo->estado != JOGO_VITORIA_COMBATE || jogo->combate_atual >= NUM_COMBATES) {
        return 0;
    }
    return jogo_iniciar_combate(jogo, jogo->combate_atual + 1);
}

Personagem* jogo_personagem_atual(Jogo* jogo) {
    if (!jogo || jogo->estado != JOGO_EM_ANDAMENTO) return NULL;

    pular_personagens_mortos(jogo);
    Personagem* atual = personagem_atual(&jogo->batalha.turno);
    if (!atual || !atual->vivo) return NULL;
    return atual;
}

Baralho* jogo_baralho_atual(Jogo* jogo) {
    Personagem* ator = jogo_personagem_atual(jogo);
    if (!ator || !ator->jogavel) return NULL;
    if (ator->numero_baralho < 0 || ator->numero_baralho >= MAX_JOGADORES) return NULL;
    return jogo->baralhos[ator->numero_baralho];
}

int jogo_obter_mao_atual(const Jogo* jogo, int ids_cartas[CARTAS_MAO]) {
    if (!jogo || !ids_cartas || jogo->estado != JOGO_EM_ANDAMENTO) return 0;

    Personagem* ator = personagem_atual(&jogo->batalha.turno);
    if (!ator || !ator->vivo || !ator->jogavel) return 0;
    if (ator->numero_baralho < 0 || ator->numero_baralho >= MAX_JOGADORES) return 0;

    Baralho* deck = jogo->baralhos[ator->numero_baralho];
    if (!deck) return 0;

    int qtd = deck->qtd < CARTAS_MAO ? deck->qtd : CARTAS_MAO;
    for (int i = 0; i < qtd; i++) {
        ids_cartas[i] = cartaNaPosicao(deck, i + 1);
    }
    return qtd;
}

Carta jogo_obter_carta(const Jogo* jogo, int id_carta) {
    Carta vazia = {0};
    if (!jogo || id_carta < 0 || id_carta >= NUM_CARTAS) return vazia;
    return jogo->cartas[id_carta];
}

int jogo_eh_turno_jogador(Jogo* jogo) {
    Personagem* ator = jogo_personagem_atual(jogo);
    return ator != NULL && ator->jogavel != 0;
}

int jogo_eh_chefe(const Jogo* jogo) {
    return jogo && (jogo->campanha ? jogo->nivel==TRONO : jogo->combate_atual==NUM_COMBATES);
}

EstadoJogo jogo_obter_estado(const Jogo* jogo) {
    if (!jogo) return JOGO_DERROTA;
    return jogo->estado;
}

int jogo_obter_combate_atual(const Jogo* jogo) {
    if (!jogo) return 0;
    return jogo->combate_atual;
}

int jogo_obter_quantidade_jogadores(const Jogo* jogo) {
    if (!jogo) return 0;
    return jogo->batalha.quantidade_jogadores;
}

int jogo_obter_quantidade_inimigos(const Jogo* jogo) {
    if (!jogo) return 0;
    return jogo->batalha.quantidade_inimigos;
}

const Personagem* jogo_obter_jogador(const Jogo* jogo, int indice) {
    if (!jogo || indice < 0 || indice >= jogo->batalha.quantidade_jogadores) return NULL;
    return &jogo->batalha.jogadores[indice];
}

const Personagem* jogo_obter_inimigo(const Jogo* jogo, int indice) {
    if (!jogo || indice < 0 || indice >= jogo->batalha.quantidade_inimigos) return NULL;
    return &jogo->batalha.inimigos[indice];
}

int jogo_usar_no_alvo(Jogo *jogo, int pos, int indice) {
    Baralho *deck = jogo_baralho_atual(jogo);
    if (!deck || pos<1 || pos>CARTAS_MAO) return 0;
    int id = cartaNaPosicao(deck,pos);
    if (id<0 || id>=NUM_CARTAS) return 0;
    Personagem *ator = jogo_personagem_atual(jogo);
    Carta c = carta_do_heroi(jogo,ator,id);
    Personagem *alvo = ator;
    if (c.habilidade == LUZ || (c.tipo=='A' && !c.area))
        alvo = alvo_vivo(&jogo->batalha,c.habilidade==LUZ,indice);
    // Um clique inválido não altera a mão nem o turno.
    if (!alvo || usarCarta(deck,pos)<0) return 0;
    jogo->acao = (Acao){.ator=ator};
    jogo->novos_logs=0;
    jogo_registrar_log(jogo,c.nome);
    FotoVidas antes = estatisticas_foto(&jogo->batalha);
    aplicar_habilidade(&jogo->batalha,&jogo->acao,c,alvo);
    estatisticas_registrar(&jogo->estatisticas,antes,&jogo->batalha,ator->numero_baralho);
    atualizar_estado_apos_acao(jogo);
    return 1;
}

int jogo_usar_carta(Jogo *jogo, int pos) {
    Personagem *ator = jogo_personagem_atual(jogo);
    if (!ator || !ator->jogavel) return 0;
    for (int i=0;i<jogo->batalha.quantidade_inimigos;i++)
        if (jogo->batalha.inimigos[i].vivo) {
            int id = cartaNaPosicao(jogo_baralho_atual(jogo),pos);
            return jogo_usar_no_alvo(jogo,pos,id==LUZ ? ator->numero_baralho : i);
        }
    return 0;
}

int jogo_rotacionar_baralho(Jogo* jogo) {
    if (!jogo || jogo->estado != JOGO_EM_ANDAMENTO) return 0;

    Personagem* ator = jogo_personagem_atual(jogo);
    if (!ator || !ator->jogavel) return 0;

    Baralho* deck = jogo_baralho_atual(jogo);
    if (!deck || baralhoVazio(deck)) return 0;

    jogo->novos_logs = 0;
    rotacionarCarta(deck);

    char msg[JOGO_TAM_LOG];
    snprintf(msg, sizeof msg, "%s rotaciona o baralho.", ator->nome);
    jogo_registrar_log(jogo, msg);

    estatisticas_registrar(&jogo->estatisticas, estatisticas_foto(&jogo->batalha), &jogo->batalha, ator->numero_baralho);
    atualizar_estado_apos_acao(jogo);
    return 1;
}

int jogo_executar_turno_inimigo(Jogo* jogo) {
    if (!jogo || jogo->estado != JOGO_EM_ANDAMENTO) return 0;

    Personagem* ator = jogo_personagem_atual(jogo);
    if (!ator || ator->jogavel) return 0;

    jogo->novos_logs = 0;
    jogo->acao = (Acao){.ator=ator,.habilidade=SOCO};
    FotoVidas antes = estatisticas_foto(&jogo->batalha);
    executar_plano(&jogo->acao, &jogo->batalha, NULL, jogo->carta_inimigo.efeito);
    estatisticas_registrar(&jogo->estatisticas, antes, &jogo->batalha, -1);
    if (jogo->acao.nome_inimigo) jogo_registrar_log(jogo,jogo->acao.nome_inimigo);
    atualizar_estado_apos_acao(jogo);
    return 1;
}

const Estatisticas *jogo_obter_estatisticas(const Jogo *jogo) {
    return jogo ? &jogo->estatisticas : NULL;
}

int jogo_escolher_acao_automatica(const Jogo* jogo) {
    int mao[CARTAS_MAO];
    int qtd = jogo_obter_mao_atual(jogo, mao);
    if (qtd == 0) return 0;

    for (int i = 0; i < qtd; i++) {
        Carta c = carta_do_heroi(jogo, personagem_atual(&jogo->batalha.turno), mao[i]);
        if (c.tipo == 'A') return i + 1;
    }
    return ACAO_ROTACIONAR;
}
