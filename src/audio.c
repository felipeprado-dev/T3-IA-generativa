#include "audio.h"
#include <raylib.h>
#include <stdbool.h>

static const char *nomes_som[TOTAL_SONS] = {"carta", "dano", "cura", "vitoria"};
static const char *extensoes[] = {"wav", "ogg", "mp3"};


static Sound sons[TOTAL_SONS];
static bool som_ok[TOTAL_SONS];
static Music musica;
static bool musica_ok = false;
static bool dispositivo_ok = false;
static float volume = 0.7f;

void audio_inicializar(void) {
    InitAudioDevice();
    dispositivo_ok = IsAudioDeviceReady();
    if (!dispositivo_ok) return;

    for (int i = 0; i < TOTAL_SONS; i++) {
        som_ok[i] = false;
        for (int e = 0; e < 3 && !som_ok[i]; e++) {
            const char *caminho = TextFormat("assets/sons/%s.%s", nomes_som[i], extensoes[e]);
            if (!FileExists(caminho)) continue;
            sons[i] = LoadSound(caminho);
            som_ok[i] = sons[i].frameCount > 0;
        }
    }

    for (int e = 0; e < 3 && !musica_ok; e++) {
        const char *caminho = TextFormat("assets/sons/musica.%s", extensoes[e]);
        if (!FileExists(caminho)) continue;
        musica = LoadMusicStream(caminho);
        musica_ok = musica.frameCount > 0;
    }
    if (musica_ok) {
        musica.looping = true;
        SetMusicVolume(musica, 0.5f);
        PlayMusicStream(musica);
    }
    SetMasterVolume(volume);
}

void audio_finalizar(void) {
    if (!dispositivo_ok) return;
    for (int i = 0; i < TOTAL_SONS; i++)
        if (som_ok[i]) UnloadSound(sons[i]);
    if (musica_ok) UnloadMusicStream(musica);
    musica_ok = false;
    CloseAudioDevice();
    dispositivo_ok = false;
}

void audio_atualizar(void) {
    if (dispositivo_ok && musica_ok) UpdateMusicStream(musica);
}

void audio_tocar(SomJogo som) {
    if (!dispositivo_ok || som < 0 || som >= TOTAL_SONS || !som_ok[som]) return;
    PlaySound(sons[som]);
}

float audio_volume(void) {
    return volume;
}

void audio_definir_volume(float v) {
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    volume = v;
    if (dispositivo_ok) SetMasterVolume(volume);
}
