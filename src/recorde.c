#include "recorde.h"
#include <stdio.h>

static int valido(Recorde r) {
    return r.fases >= 1 && r.fases <= RECORDE_MAX_FASES &&
           r.turnos >= 1 && r.turnos <= RECORDE_MAX_TURNOS;
}

int recorde_carregar(const char *caminho, Recorde *r) {
    if (!r) return 0;
    *r = (Recorde){0, 0};
    if (!caminho) return 0;
    FILE *f = fopen(caminho, "r");
    if (!f) return 0;
    Recorde lido = {0, 0};
    char sobra;
    int ok = fscanf(f, " fases %d turnos %d %c", &lido.fases, &lido.turnos, &sobra) == 2;
    fclose(f);
    if (!ok || !valido(lido)) return 0;
    *r = lido;
    return 1;
}

int recorde_salvar(const char *caminho, Recorde r) {
    if (!caminho || !valido(r)) return 0;
    FILE *f = fopen(caminho, "w");
    if (!f) return 0;
    int ok = fprintf(f, "fases %d\nturnos %d\n", r.fases, r.turnos) > 0;
    return fclose(f) == 0 && ok;
}

int recorde_supera(Recorde novo, Recorde atual) {
    if (!valido(novo)) return 0;
    if (!valido(atual)) return 1;
    if (novo.fases != atual.fases) return novo.fases > atual.fases;
    return novo.turnos < atual.turnos;
}

int recorde_registrar(const char *caminho, Recorde novo) {
    Recorde atual;
    recorde_carregar(caminho, &atual);
    if (!recorde_supera(novo, atual)) return 0;
    return recorde_salvar(caminho, novo);
}
