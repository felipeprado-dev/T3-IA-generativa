#include "placar.h"
#include <stdio.h>
#include <string.h>

static void limpar_equipe(const char *origem, char *destino, size_t tam) {
    if (!destino || tam == 0) return;
    size_t n = 0;
    for (const unsigned char *c = (const unsigned char *)(origem ? origem : ""); *c && n + 1 < tam; c++) {
        unsigned char ch = *c;
        if (ch < 32 || ch == 127) ch = ' ';
        if (ch == ' ' && (n == 0 || destino[n - 1] == ' ')) continue;
        destino[n++] = (char)ch;
    }
    while (n && destino[n - 1] == ' ') n--;
    destino[n] = '\0';
    if (!n) snprintf(destino, tam, "Equipe");
}

static int modo_valido(ModoJogo modo) {
    return modo == MODO_CLASSICO || modo == MODO_SERENO;
}

static int registro_valido(RegistroModo r) {
    return r.fases >= 1 && r.fases <= RECORDE_MAX_FASES &&
           r.turnos >= 1 && r.turnos <= RECORDE_MAX_TURNOS &&
           r.sobreviventes >= 0 && r.sobreviventes <= 3 &&
           r.cura_total >= 0 && r.dano_total >= 0 &&
           r.pontos > 0;
}

const char *placar_nome_modo(ModoJogo modo) {
    return modo == MODO_SERENO ? "Modo Sereno" : "Modo Clássico";
}

const char *placar_foco_modo(ModoJogo modo) {
    return modo == MODO_SERENO
        ? "Progresso e cuidado, sem pressa"
        : "Rapidez e precisão";
}

DetalhePontos placar_detalhar_pontos(ModoJogo modo, int fases, int turnos, int sobreviventes, int cura_total) {
    DetalhePontos d = {0, 0, 0, 0};
    if (fases < 1) return d;
    if (fases > RECORDE_MAX_FASES) fases = RECORDE_MAX_FASES;
    if (turnos < 1) turnos = 1;
    if (sobreviventes < 0) sobreviventes = 0;
    if (sobreviventes > 3) sobreviventes = 3;
    if (cura_total < 0) cura_total = 0;

    if (modo == MODO_SERENO) {
        // Modo Sereno valoriza progresso, manter a equipe de pé e cuidado (cura), sem punir jogar devagar.
        d.progresso = fases * 220 + (fases == RECORDE_MAX_FASES ? 160 : 0);
        d.sobreviventes = sobreviventes * 90;
        int bonus_cura = cura_total * 2;
        if (bonus_cura > 120) bonus_cura = 120;
        d.estilo = bonus_cura;
    } else {
        // Modo Clássico valoriza avanço rápido e eficiência por turno.
        d.progresso = fases * 200 + (fases == RECORDE_MAX_FASES ? 150 : 0);
        int meta_turnos = fases * 6;
        int excesso = turnos > meta_turnos ? turnos - meta_turnos : 0;
        int bonus_vel = fases * 60 - excesso * 10;
        d.estilo = bonus_vel > 0 ? bonus_vel : 0;
        d.sobreviventes = sobreviventes * 50;
    }
    d.total = d.progresso + d.estilo + d.sobreviventes;
    return d;
}

int placar_calcular_pontos(ModoJogo modo, int fases, int turnos, int sobreviventes, int cura_total) {
    return placar_detalhar_pontos(modo, fases, turnos, sobreviventes, cura_total).total;
}

RegistroModo placar_criar_registro(ModoJogo modo, int fases, int turnos, int sobreviventes,
                                   int cura_total, int dano_total, const char *equipe) {
    RegistroModo r = {0};
    r.fases = fases;
    r.turnos = turnos;
    r.sobreviventes = sobreviventes < 0 ? 0 : (sobreviventes > 3 ? 3 : sobreviventes);
    r.cura_total = cura_total < 0 ? 0 : cura_total;
    r.dano_total = dano_total < 0 ? 0 : dano_total;
    r.pontos = placar_calcular_pontos(modo, r.fases, r.turnos, r.sobreviventes, r.cura_total);
    limpar_equipe(equipe, r.equipe, sizeof r.equipe);
    return r;
}

int placar_supera(RegistroModo novo, RegistroModo atual) {
    if (!registro_valido(novo)) return 0;
    if (!registro_valido(atual)) return 1;
    if (novo.pontos != atual.pontos) return novo.pontos > atual.pontos;
    if (novo.fases != atual.fases) return novo.fases > atual.fases;
    if (novo.sobreviventes != atual.sobreviventes) return novo.sobreviventes > atual.sobreviventes;
    return novo.turnos < atual.turnos;
}

void placar_zerar(Placar *p) {
    if (p) memset(p, 0, sizeof *p);
}

int placar_carregar(const char *caminho, Placar *p) {
    if (!p) return 0;
    placar_zerar(p);
    if (!caminho) return 0;
    FILE *f = fopen(caminho, "r");
    if (!f) return 0;
    Placar lido;
    placar_zerar(&lido);
    char linha[256];
    int lidas = 0;
    while (fgets(linha, sizeof linha, f)) {
        char chave[32];
        int modo = -1;
        if (sscanf(linha, " %31s %d", chave, &modo) != 2 || !modo_valido((ModoJogo)modo)) continue;
        if (strcmp(chave, "partidas") == 0) {
            int qtd = 0;
            if (sscanf(linha, " %*31s %*d %d", &qtd) == 1 && qtd >= 0 && qtd <= 1000000) {
                lido.partidas[modo] = qtd;
                lidas++;
            }
        } else if (strcmp(chave, "melhor") == 0) {
            RegistroModo r = {0};
            char equipe[PLACAR_TAM_EQUIPE] = {0};
            int n = sscanf(linha, " %*31s %*d %d %d %d %d %d %d %63[^\r\n]",
                           &r.pontos, &r.fases, &r.turnos, &r.sobreviventes,
                           &r.cura_total, &r.dano_total, equipe);
            if (n >= 6) {
                limpar_equipe(n >= 7 ? equipe : "Equipe", r.equipe, sizeof r.equipe);
                if (registro_valido(r)) {
                    lido.melhor[modo] = r;
                    lidas++;
                }
            }
        }
    }
    fclose(f);
    if (!lidas) return 0;
    *p = lido;
    return 1;
}

int placar_salvar(const char *caminho, const Placar *p) {
    if (!caminho || !p) return 0;
    FILE *f = fopen(caminho, "w");
    if (!f) return 0;
    int ok = 1;
    for (int m = 0; m < TOTAL_MODOS; m++) {
        if (p->partidas[m] > 0)
            ok &= fprintf(f, "partidas %d %d\n", m, p->partidas[m]) > 0;
        if (registro_valido(p->melhor[m])) {
            char eq[PLACAR_TAM_EQUIPE];
            limpar_equipe(p->melhor[m].equipe, eq, sizeof eq);
            ok &= fprintf(f, "melhor %d %d %d %d %d %d %d %s\n",
                          m, p->melhor[m].pontos, p->melhor[m].fases, p->melhor[m].turnos,
                          p->melhor[m].sobreviventes, p->melhor[m].cura_total,
                          p->melhor[m].dano_total, eq) > 0;
        }
    }
    return fclose(f) == 0 && ok;
}

int placar_registrar(const char *caminho, ModoJogo modo, RegistroModo novo, Placar *atualizado) {
    Placar p;
    placar_carregar(caminho, &p);
    if (!modo_valido(modo) || !registro_valido(novo)) {
        if (atualizado) *atualizado = p;
        return 0;
    }
    p.partidas[modo]++;
    int bateu = placar_supera(novo, p.melhor[modo]);
    if (bateu) {
        limpar_equipe(novo.equipe, novo.equipe, sizeof novo.equipe);
        p.melhor[modo] = novo;
    }
    placar_salvar(caminho, &p);
    if (atualizado) *atualizado = p;
    return bateu;
}

int placar_lider(const Placar *p, int *diferenca) {
    if (diferenca) *diferenca = 0;
    if (!p) return PLACAR_SEM_DUELO;
    int tem_c = registro_valido(p->melhor[MODO_CLASSICO]);
    int tem_s = registro_valido(p->melhor[MODO_SERENO]);
    if (!tem_c || !tem_s) return PLACAR_SEM_DUELO;
    int diff = p->melhor[MODO_CLASSICO].pontos - p->melhor[MODO_SERENO].pontos;
    if (diff == 0) return PLACAR_EMPATE;
    if (diferenca) *diferenca = diff > 0 ? diff : -diff;
    return diff > 0 ? MODO_CLASSICO : MODO_SERENO;
}

void placar_resumo_duelo(const Placar *p, char *buf, size_t tam) {
    if (!buf || tam == 0) return;
    if (!p) { buf[0] = '\0'; return; }
    int tem_c = registro_valido(p->melhor[MODO_CLASSICO]);
    int tem_s = registro_valido(p->melhor[MODO_SERENO]);
    if (!tem_c && !tem_s) {
        snprintf(buf, tam, "Jogue no Modo Clássico e no Modo Sereno para iniciar o desafio!");
        return;
    }
    if (tem_c && !tem_s) {
        snprintf(buf, tam, "Modo Clássico marcou %d pts! Falta o Modo Sereno entrar na disputa.",
                 p->melhor[MODO_CLASSICO].pontos);
        return;
    }
    if (!tem_c && tem_s) {
        snprintf(buf, tam, "Modo Sereno marcou %d pts! Falta o Modo Clássico entrar na disputa.",
                 p->melhor[MODO_SERENO].pontos);
        return;
    }
    int diff = 0;
    int lider = placar_lider(p, &diff);
    if (lider == PLACAR_EMPATE) {
        snprintf(buf, tam, "Empate na disputa! Clássico %d pts × Sereno %d pts.",
                 p->melhor[MODO_CLASSICO].pontos, p->melhor[MODO_SERENO].pontos);
    } else {
        snprintf(buf, tam, "%s lidera por +%d pts! (%d × %d)",
                 placar_nome_modo((ModoJogo)lider), diff,
                 p->melhor[MODO_CLASSICO].pontos, p->melhor[MODO_SERENO].pontos);
    }
}

void placar_comparar_partida(const Placar *p, ModoJogo modo_jogado, int pontos_partida, char *buf, size_t tam) {
    if (!buf || tam == 0) return;
    if (!p || !modo_valido(modo_jogado) || pontos_partida <= 0) {
        snprintf(buf, tam, "Vença ao menos uma fase para pontuar no desafio Clássico × Sereno.");
        return;
    }
    ModoJogo outro = modo_jogado == MODO_SERENO ? MODO_CLASSICO : MODO_SERENO;
    if (!registro_valido(p->melhor[outro])) {
        snprintf(buf, tam, "Marca registrada! Agora desafie alguém no %s.", placar_nome_modo(outro));
        return;
    }
    int rival = p->melhor[outro].pontos;
    int diff = pontos_partida - rival;
    if (diff > 0) {
        snprintf(buf, tam, "Superou o melhor %s (%d pts) por +%d pts!",
                 placar_nome_modo(outro), rival, diff);
    } else if (diff == 0) {
        snprintf(buf, tam, "Empate exato com o melhor %s (%d pts)!",
                 placar_nome_modo(outro), rival);
    } else {
        snprintf(buf, tam, "Faltaram %d pts para alcançar o melhor %s (%d pts).",
                 -diff, placar_nome_modo(outro), rival);
    }
}
