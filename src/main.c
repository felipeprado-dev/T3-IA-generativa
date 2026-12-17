#include "interface.h"

#include <string.h>
int main(int argc,char **argv) {
    ChangeDirectory(GetApplicationDirectory());
    Jogo jogo = {0};
    if (!interface_inicializar(&jogo)) return 1;
    loop_jogo(&jogo,argc==2 && strcmp(argv[1],"--acampamento")==0);
    interface_finalizar(&jogo);
    return 0;
}

