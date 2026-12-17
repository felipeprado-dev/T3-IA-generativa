#ifndef AUDIO_H
#define AUDIO_H

/* Sons do jogo. Arquivo ausente ou sem placa de som: o jogo segue mudo. */
typedef enum {
    SOM_CARTA = 0,
    SOM_DANO,
    SOM_CURA,
    SOM_VITORIA,
    TOTAL_SONS
} SomJogo;

void audio_inicializar(void);
void audio_finalizar(void);
void audio_atualizar(void);
void audio_tocar(SomJogo som);

float audio_volume(void);
void audio_definir_volume(float volume);

#endif
