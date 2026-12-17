#ifndef RECORDE_H
#define RECORDE_H

#define RECORDE_ARQUIVO "recorde.txt"
#define RECORDE_MAX_FASES 5
#define RECORDE_MAX_TURNOS 100000

/* Melhor campanha: mais fases vencidas e, no empate, menos turnos. fases == 0 = sem recorde. */
typedef struct {
    int fases;
    int turnos;
} Recorde;

/* Lê o arquivo. Ausente ou inválido: preenche {0,0} e retorna 0. */
int recorde_carregar(const char *caminho, Recorde *r);
int recorde_salvar(const char *caminho, Recorde r);

/* 1 se novo supera atual. Campanha sem fase vencida nunca é recorde. */
int recorde_supera(Recorde novo, Recorde atual);

/* Carrega, compara e grava só se bater. Retorna 1 se gravou. */
int recorde_registrar(const char *caminho, Recorde novo);

#endif
