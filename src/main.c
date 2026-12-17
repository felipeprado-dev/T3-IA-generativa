#include "interface.h"

int main(void) {
    ChangeDirectory(GetApplicationDirectory());
    Jogo jogo = {0};
    if (!interface_inicializar(&jogo)) return 1;
    loop_jogo(&jogo);
    interface_finalizar(&jogo);
    return 0;
}

