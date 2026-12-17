#include <rlgl.h>
#include <raylib.h>
#include <assert.h>
static Vector2 cursor;
static int botao;
#define GetMousePosition() cursor
#define IsMouseButtonPressed(k) (botao==(k))
#include "../src/interface.c"
static void captura(Jogo *j, Painel ui, const char *nome) {
    BeginDrawing(); ClearBackground(BLACK);
    desenhar_arena(j,&ui);
    rlDrawRenderBatchActive();
    TakeScreenshot(nome); EndDrawing();
}
int main(void){
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    Jogo jogo={0};
    if(!interface_inicializar(&jogo))return 1;
    botao=MOUSE_BUTTON_LEFT;
    cursor=(Vector2){800,400};
    BeginDrawing();
    assert(menu_inicial(MENU)==MENU);
    rlDrawRenderBatchActive(); TakeScreenshot("menu.png"); EndDrawing();
    cursor=(Vector2){260,450};
    BeginDrawing(); assert(menu_inicial(MENU)==INSTRUCOES); EndDrawing();
    cursor=(Vector2){330,578};
    BeginDrawing(); assert(menu_inicial(INSTRUCOES)==MENU);
    rlDrawRenderBatchActive(); TakeScreenshot("instrucoes.png"); EndDrawing();
    cursor=(Vector2){230,520};
    BeginDrawing(); assert(menu_inicial(MENU)==SAIR); EndDrawing();
    cursor=(Vector2){200,360};
    BeginDrawing(); assert(menu_inicial(MENU)==EQUIPE); EndDrawing();
    assert(!jogo.baralhos[0] && jogo.combate_atual==0);
    puts("Menu e instrucoes: OK");
    Equipe e={{{MAGO,"Luna"},{ARQUEIRO,"João"},{GUERREIRO,"Bia"}}};
    jogo_inicializar(&jogo,&e);
    Baralho *b=jogo.baralhos[0];
    b->cartas[0]=PRISAO; b->cartas[1]=NEVASCA; b->cartas[2]=LUZ;
    captura(&jogo,(Painel){1,0},"alvos.png");
    Painel ui={0};
    cursor=(Vector2){450,600};
    botao=MOUSE_BUTTON_LEFT;
    entrada(&jogo,&ui); assert(ui.selecionada==1);
    botao=MOUSE_BUTTON_RIGHT;
    entrada(&jogo,&ui); assert(!ui.selecionada && b->inicio==0);
    botao=MOUSE_BUTTON_LEFT;
    entrada(&jogo,&ui);
    cursor=(Vector2){300,166};
    entrada(&jogo,&ui); assert(ui.selecionada==1 && b->inicio==0);
    cursor=(Vector2){961,331};
    entrada(&jogo,&ui); assert(!ui.selecionada && jogo.batalha.inimigos[1].status[GELO]);
    captura(&jogo,(Painel){0,0.3f},"gelo.png");
    captura(&jogo,(Painel){0,0},"efeitos.png");
    jogo_iniciar_combate(&jogo,1);
    jogo.batalha.jogadores[1].vida=30;
    cursor=(Vector2){625,600};
    entrada(&jogo,&ui); assert(ui.selecionada==2);
    cursor=(Vector2){310,330};
    entrada(&jogo,&ui); assert(jogo.batalha.jogadores[1].vida==40);
    puts("Cliques simulados: OK");
    for(int i=0;i<15;i++){
        Personagem *p=&jogo.batalha.jogadores[0];
        jogo_iniciar_combate(&jogo,1);
        jogo.acao=(Acao){.ator=p};
        Carta c=jogo.cartas[i];
        aplicar_habilidade(&jogo.batalha,&jogo.acao,c,c.tipo=='C'?p:jogo.batalha.inimigos);
        for(int k=0;k<=5;k++) {
            Painel ui={0,1.07f-k*0.2f};
            BeginDrawing(); desenhar_arena(&jogo,&ui); EndDrawing();
        }
    }
    for(int fase=2;fase<=3;fase++) {
        assert(jogo_iniciar_combate(&jogo,fase));
        captura(&jogo,(Painel){0},fase==2?"dupla.png":"ogro.png");
    }
    jogo_finalizar(&jogo);
    assert(jogo_inicializar_campanha(&jogo,&e));
    cursor=(Vector2){651,626};
    BeginDrawing(); assert(mapa(&jogo)==PARTIDA); EndDrawing();
    jogo.estado=JOGO_VITORIA_COMBATE;
    cursor=(Vector2){10,10};
    BeginDrawing(); assert(mapa(&jogo)==MAPA);
    rlDrawRenderBatchActive();TakeScreenshot("rotas.png");EndDrawing();
    cursor=(Vector2){350,620};
    BeginDrawing(); assert(mapa(&jogo)==PARTIDA); EndDrawing();
    assert(jogo.nivel==FLORESTA);
    captura(&jogo,(Painel){0},"floresta.png");
    jogo.estado=JOGO_VITORIA_COMBATE;
    cursor=(Vector2){645,625};
    BeginDrawing(); assert(mapa(&jogo)==POUSO); EndDrawing();
    jogo.batalha.jogadores[0].vida=16;
    cursor=(Vector2){0};
    EscolhaPouso escolha={-1,BASE};
    BeginDrawing(); assert(acampamento(&jogo,&escolha)==POUSO);
    rlDrawRenderBatchActive();TakeScreenshot("pouso.png");EndDrawing();
    cursor=(Vector2){645,625};
    for(int i=0;i<3;i++) {
        cursor=(Vector2){250+390*i,510};
        BeginDrawing();assert(acampamento(&jogo,&escolha)==POUSO);EndDrawing();
        assert(escolha.heroi==i);
        cursor=(Vector2){945,275};
        BeginDrawing();assert(acampamento(&jogo,&escolha)==POUSO);
        rlDrawRenderBatchActive();TakeScreenshot(TextFormat("opcoes%d.png",i));EndDrawing();
        if(i<2) {
            cursor=(Vector2){170,630};
            BeginDrawing();assert(acampamento(&jogo,&escolha)==POUSO);EndDrawing();
            assert(escolha.heroi==-1);
        }
    }
    cursor=(Vector2){645,625};
    BeginDrawing(); assert(acampamento(&jogo,&escolha)==MAPA);EndDrawing();
    assert(jogo.batalha.jogadores[2].caminho==TEMPLARIO);
    assert(jogo.descansou && jogo.batalha.jogadores[0].vida==34);
    puts("Mapa e acampamento OK");
    assert(jogo_entrar_nivel(&jogo,TORRE));
    for(int c=1;c<TOTAL_CAMINHOS;c++){
        Personagem *p=jogo.batalha.jogadores;
        jogo.batalha.jogadores[2].caminho=BASE;
        for(int i=0;i<3;i++) memset(p[i].status,0,sizeof p[i].status);
        for(int i=0;i<2;i++) {
            Personagem *e=&jogo.batalha.inimigos[i];
            memset(e->status,0,sizeof e->status);
            e->vida=e->vida_max;
        }
        p->classe=(c-1)/2;
        p->vida=p->vida_max=vida_classe[p->classe];
        p->caminho=c;
        int base=p->classe*5;
        Baralho *fila=jogo.baralhos[0];
        fila->cartas[fila->inicio]=base;
        fila->cartas[(fila->inicio+1)%MAX_CARTAS]=base+(base?1:3);
        fila->cartas[(fila->inicio+2)%MAX_CARTAS]=base+2;
        char arquivo[32];
        snprintf(arquivo,sizeof arquivo,"forma%d.png",c);
        captura(&jogo,(Painel){0},arquivo);
        for(int k=0;k<2;k++){
            jogo.acao=(Acao){.ator=p};
            Personagem *inimigo=jogo.batalha.inimigos;
            inimigo->vida=inimigo->vida_max;
            aplicar_habilidade(&jogo.batalha,&jogo.acao,carta_do_heroi(&jogo,p,fila->cartas[(fila->inicio+k)%MAX_CARTAS]),inimigo);
            BeginDrawing();desenhar_arena(&jogo,&(Painel){0,0.62f});EndDrawing();
        }
    }
    puts("Seis formas e doze variantes renderizadas");
    Tela tela_t = PARTIDA;
    bool pausado_t = false, erro_t = false;
    Painel ui_t = {1, 0};
    EscolhaPouso esc_t = {-1, BASE};
    tratar_escape(&jogo, &tela_t, &pausado_t, &erro_t, &ui_t, &esc_t);
    assert(ui_t.selecionada == 0 && !pausado_t && tela_t == PARTIDA);
    tratar_escape(&jogo, &tela_t, &pausado_t, &erro_t, &ui_t, &esc_t);
    assert(pausado_t && tela_t == PARTIDA);
    cursor = (Vector2){100, 100};
    BeginDrawing(); desenhar_arena(&jogo, &ui_t); assert(menu_pausa() == PAUSA_NENHUMA); EndDrawing();
    cursor = (Vector2){640, 320};
    BeginDrawing(); assert(menu_pausa() == PAUSA_CONTINUAR); EndDrawing();
    cursor = (Vector2){640, 395};
    BeginDrawing(); assert(menu_pausa() == PAUSA_MENU); EndDrawing();
    cursor = (Vector2){640, 467};
    BeginDrawing(); assert(menu_pausa() == PAUSA_SAIR); EndDrawing();
    tratar_escape(&jogo, &tela_t, &pausado_t, &erro_t, &ui_t, &esc_t);
    assert(!pausado_t);
    puts("Escape e overlay de pausa: OK");
    assert(sprites.fonte.texture.id != 0);
    assert(medir_texto("João", 20) == medir_texto("Joao", 20));
    assert(medir_texto("Bárbara", 20) == medir_texto("Barbara", 20));
    assert(medir_texto("Érico", 20) == medir_texto("Erico", 20));
    assert(medir_texto("Caçador", 20) == medir_texto("Cacador", 20));
    BeginDrawing();
    desenhar_texto("João Bárbara Érico Prisão Glacial Relâmpago Ruínas", 40, 40, 20, WHITE);
    EndDrawing();
    puts("Fonte dedicada e acentuacao UTF-8: OK");
    jogo_finalizar(&jogo);
    assert(jogo_inicializar(&jogo, &e));
    Baralho *b_area = jogo.baralhos[0];
    b_area->cartas[b_area->inicio] = NEVASCA;
    b_area->cartas[(b_area->inicio + 1) % MAX_CARTAS] = FORTALEZA;
    Painel ui_area = {0};
    botao = MOUSE_BUTTON_LEFT;
    cursor = (Vector2){450, 600};
    entrada(&jogo, &ui_area);
    assert(ui_area.selecionada == 1 && jogo.batalha.inimigos[0].vida == 40);
    cursor = (Vector2){961, 331};
    BeginDrawing(); desenhar_arena(&jogo, &ui_area); EndDrawing();
    entrada(&jogo, &ui_area);
    assert(ui_area.selecionada == 0 && jogo.batalha.inimigos[0].vida == 34 && jogo.batalha.inimigos[1].vida == 34);
    jogo_iniciar_combate(&jogo, 1);
    Personagem *ator_f = jogo_personagem_atual(&jogo);
    ator_f->vida = 20;
    b_area->cartas[b_area->inicio] = FORTALEZA;
    assert(alvo_valido_carta(jogo.cartas[FORTALEZA], ator_f, ator_f));
    assert(!alvo_valido_carta(jogo.cartas[FORTALEZA], ator_f, &jogo.batalha.jogadores[1]));
    assert(!alvo_valido_carta(jogo.cartas[FORTALEZA], ator_f, &jogo.batalha.inimigos[0]));
    ui_area = (Painel){0};
    cursor = (Vector2){450, 600};
    entrada(&jogo, &ui_area);
    assert(ui_area.selecionada == 1 && ator_f->vida == 20);
    cursor = (Vector2){310, 330};
    entrada(&jogo, &ui_area);
    assert(ui_area.selecionada == 1 && ator_f->vida == 20);
    cursor = (Vector2){300, 180};
    entrada(&jogo, &ui_area);
    assert(ui_area.selecionada == 0 && ator_f->vida == 25 && ator_f->status[ESCUDO] == 8);
    Transicao tr_t = {0};
    iniciar_transicao(&tr_t, TRANSICAO_TELA, EQUIPE, TOTAL_NIVEIS, -1);
    assert(tr_t.fase == 1 && tr_t.destino == EQUIPE);
    puts("Confirmacao de area, autocura e transicoes: OK");
    interface_finalizar(&jogo);
}
