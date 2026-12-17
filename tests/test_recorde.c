#include "../src/recorde.h"
#include <assert.h>
#include <stdio.h>

#define ARQ "recorde_teste.txt"

static void escrever(const char *conteudo) {
    FILE *f = fopen(ARQ, "w");
    assert(f);
    fputs(conteudo, f);
    fclose(f);
}

static int carrega(Recorde *r) {
    *r = (Recorde){99, 99};
    return recorde_carregar(ARQ, r);
}

static void comparar(void) {
    Recorde nada = {0, 0};
    assert(recorde_supera((Recorde){1, 30}, nada));
    assert(!recorde_supera((Recorde){0, 12}, nada));        // nenhuma fase vencida
    assert(recorde_supera((Recorde){3, 90}, (Recorde){2, 10})); // mais fases ganha
    assert(!recorde_supera((Recorde){2, 10}, (Recorde){3, 90}));
    assert(recorde_supera((Recorde){3, 40}, (Recorde){3, 41})); // empate: menos turnos
    assert(!recorde_supera((Recorde){3, 41}, (Recorde){3, 41})); // igual não grava
    assert(!recorde_supera((Recorde){3, 42}, (Recorde){3, 41}));
    assert(!recorde_supera((Recorde){6, 10}, nada));        // fora do limite
    assert(!recorde_supera((Recorde){2, 0}, nada));
}

static void salvar_e_carregar(void) {
    Recorde r;
    remove(ARQ);
    assert(!carrega(&r) && r.fases == 0 && r.turnos == 0);  // sem arquivo

    assert(recorde_salvar(ARQ, (Recorde){4, 57}));
    assert(carrega(&r) && r.fases == 4 && r.turnos == 57);
    assert(!recorde_salvar(ARQ, (Recorde){0, 0}));
    assert(carrega(&r) && r.fases == 4);                    // inválido não sobrescreve
    assert(!recorde_salvar(NULL, (Recorde){1, 1}));
    assert(!recorde_carregar(ARQ, NULL));
}

static void arquivo_zoado(void) {
    const char *ruins[] = {
        "", "lixo", "fases 3", "fases x turnos 10", "fases 3 turnos", "turnos 10 fases 3",
        "fases 9 turnos 10", "fases -1 turnos 10", "fases 3 turnos 0", "fases 3 turnos 10 extra",
        "fases 3abc turnos 10"
    };
    for (unsigned i = 0; i < sizeof ruins / sizeof ruins[0]; i++) {
        Recorde r;
        escrever(ruins[i]);
        assert(!carrega(&r) && r.fases == 0 && r.turnos == 0);
    }
    Recorde r;
    escrever("  fases 2\r\n turnos 33 \r\n");                 // espaços e fim de linha do Windows
    assert(carrega(&r) && r.fases == 2 && r.turnos == 33);
}

static void registrar(void) {
    Recorde r;
    remove(ARQ);
    assert(!recorde_registrar(ARQ, (Recorde){0, 20}));       // derrota na 1a fase não vira recorde
    assert(!carrega(&r));
    assert(recorde_registrar(ARQ, (Recorde){2, 50}));         // primeiro recorde
    assert(!recorde_registrar(ARQ, (Recorde){2, 50}));        // igual
    assert(!recorde_registrar(ARQ, (Recorde){1, 5}));         // menos fases
    assert(!recorde_registrar(ARQ, (Recorde){2, 51}));        // mais turnos
    assert(carrega(&r) && r.fases == 2 && r.turnos == 50);
    assert(recorde_registrar(ARQ, (Recorde){2, 44}));         // empate, menos turnos
    assert(recorde_registrar(ARQ, (Recorde){5, 120}));        // campanha completa
    assert(carrega(&r) && r.fases == 5 && r.turnos == 120);
    escrever("corrompido");
    assert(recorde_registrar(ARQ, (Recorde){1, 99}));         // zoado = sem recorde
    assert(carrega(&r) && r.fases == 1 && r.turnos == 99);
    remove(ARQ);
}

int main(void) {
    comparar();
    salvar_e_carregar();
    arquivo_zoado();
    registrar();
    printf("Recorde: comparar, salvar, carregar, arquivo invalido e gravar so se bater OK\n");
    return 0;
}
