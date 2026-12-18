#include "narracao.h"
#include <stdio.h>
#include <string.h>

#define FILA_MAX 8

static char ultima[NARRACAO_TAM];
static unsigned versao = 0;
static bool voz = false;

static char fila[FILA_MAX][NARRACAO_TAM];
static int fila_inicio = 0, fila_qtd = 0;

size_t narracao_limpar(const char *entrada, char *saida, size_t tamanho) {
    if (!saida || tamanho == 0) return 0;
    size_t n = 0;
    bool espaco = true; // descarta espaços no início
    for (const unsigned char *c = (const unsigned char *)(entrada ? entrada : ""); *c && n + 1 < tamanho; c++) {
        unsigned char ch = *c;
        if (ch < 32 || ch == 127) ch = ' ';
        if (ch == ' ') {
            if (espaco) continue;
            espaco = true;
        } else {
            if (n == 0 && ch == '-') continue; // não vira opção de linha de comando
            espaco = false;
        }
        saida[n++] = (char)ch;
    }
    // Não corta um caractere UTF-8 ao meio quando o texto é truncado.
    size_t ini = n;
    while (ini && ((unsigned char)saida[ini - 1] & 0xC0) == 0x80) ini--;
    if (ini) {
        unsigned char lider = (unsigned char)saida[ini - 1];
        size_t esperado = lider >= 0xF0 ? 4 : lider >= 0xE0 ? 3 : lider >= 0xC0 ? 2 : 1;
        if (n - (ini - 1) < esperado) n = ini - 1;
    }
    while (n && saida[n - 1] == ' ') n--;
    saida[n] = '\0';
    return n;
}

static void enfileirar(const char *texto) {
    if (fila_qtd == FILA_MAX) { fila_inicio = (fila_inicio + 1) % FILA_MAX; fila_qtd--; }
    snprintf(fila[(fila_inicio + fila_qtd) % FILA_MAX], NARRACAO_TAM, "%s", texto);
    fila_qtd++;
}

static const char *desenfileirar(void) {
    if (!fila_qtd) return NULL;
    const char *t = fila[fila_inicio];
    fila_inicio = (fila_inicio + 1) % FILA_MAX;
    fila_qtd--;
    return t;
}

/* ---------------------------------------------------------------------------------------- */
#if defined(_WIN32)
/* Um único PowerShell fica aberto e lê uma fala por linha. '!' no início cancela a anterior. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static HANDLE escrita = NULL;
static PROCESS_INFORMATION proc;
static bool processo_ok = false;

static bool backend_iniciar(void) {
    if (processo_ok) return true;
    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    HANDLE leitura = NULL;
    if (!CreatePipe(&leitura, &escrita, &sa, 0)) return false;
    SetHandleInformation(escrita, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si;
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = leitura;
    si.hStdOutput = NULL;
    si.hStdError = NULL;
    wchar_t comando[] =
        L"powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -WindowStyle Hidden -Command \""
        L"[Console]::InputEncoding=[Text.Encoding]::UTF8;"
        L"Add-Type -AssemblyName System.Speech;"
        L"$v=New-Object System.Speech.Synthesis.SpeechSynthesizer;"
        L"foreach($x in $v.GetInstalledVoices()){if($x.VoiceInfo.Culture.Name -like 'pt*'){$v.SelectVoice($x.VoiceInfo.Name);break}};"
        L"while(($l=[Console]::In.ReadLine()) -ne $null){"
        L"if($l.StartsWith('!')){$v.SpeakAsyncCancelAll()};"
        L"if($l.Length -gt 1){[void]$v.SpeakAsync($l.Substring(1))}}\"";
    ZeroMemory(&proc, sizeof proc);
    processo_ok = CreateProcessW(NULL, comando, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &proc) != 0;
    CloseHandle(leitura);
    if (!processo_ok) { CloseHandle(escrita); escrita = NULL; }
    return processo_ok;
}

static void backend_parar(void) {
    if (!processo_ok) return;
    CloseHandle(escrita); // fim da entrada: o PowerShell sai do laço
    if (WaitForSingleObject(proc.hProcess, 300) != WAIT_OBJECT_0) TerminateProcess(proc.hProcess, 0);
    CloseHandle(proc.hProcess);
    CloseHandle(proc.hThread);
    escrita = NULL;
    processo_ok = false;
}

static void backend_enviar(const char *texto, bool interromper) {
    if (!processo_ok) return;
    char linha[NARRACAO_TAM + 3];
    int n = snprintf(linha, sizeof linha, "%c%s\n", interromper ? '!' : '+', texto);
    DWORD escrito;
    if (n > 0 && !WriteFile(escrita, linha, (DWORD)strlen(linha), &escrito, NULL)) backend_parar();
}

bool narracao_disponivel(void) { return processo_ok || backend_iniciar(); }
void narracao_inicializar(void) {}
void narracao_finalizar(void) { backend_parar(); }
void narracao_atualizar(void) {
    // O SAPI já mantém a própria fila.
    for (const char *t = desenfileirar(); t; t = desenfileirar()) backend_enviar(t, false);
}
static void falar_agora(const char *texto) {
    fila_qtd = 0;
    if (narracao_disponivel()) backend_enviar(texto, true);
}

/* ---------------------------------------------------------------------------------------- */
#elif defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

typedef enum { SEM_VOZ, ESPEAK_NG, ESPEAK, SPD_SAY, SAY } Programa;
static Programa programa = SEM_VOZ;
static bool procurou = false;
static pid_t atual = 0;

static bool no_path(const char *nome) {
    const char *path = getenv("PATH");
    if (!path) return false;
    char dir[1024];
    while (*path) {
        size_t n = strcspn(path, ":");
        if (n && n < sizeof dir - 64) {
            snprintf(dir, sizeof dir, "%.*s/%s", (int)n, path, nome);
            if (access(dir, X_OK) == 0) return true;
        }
        path += n + (path[n] == ':');
    }
    return false;
}

static void procurar(void) {
    if (procurou) return;
    procurou = true;
#if defined(__APPLE__)
    if (no_path("say")) programa = SAY;
#else
    if (no_path("espeak-ng")) programa = ESPEAK_NG;
    else if (no_path("espeak")) programa = ESPEAK;
    else if (no_path("spd-say")) programa = SPD_SAY;
#endif
}

static pid_t executar(char *const argv[]) {
    posix_spawn_file_actions_t acoes;
    posix_spawn_file_actions_init(&acoes);
    posix_spawn_file_actions_addopen(&acoes, 1, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&acoes, 2, "/dev/null", O_WRONLY, 0);
    pid_t pid = 0;
    // Sem shell: o texto vai como argumento e não é interpretado.
    if (posix_spawnp(&pid, argv[0], &acoes, NULL, argv, environ) != 0) pid = 0;
    posix_spawn_file_actions_destroy(&acoes);
    return pid;
}

static void calar(void) {
    if (atual > 0) {
        kill(atual, SIGTERM);
        waitpid(atual, NULL, 0);
        atual = 0;
    }
    if (programa == SPD_SAY) {
        char *argv[] = {"spd-say", "-C", NULL};
        pid_t p = executar(argv);
        if (p > 0) waitpid(p, NULL, 0);
    }
}

static void iniciar_fala(const char *texto) {
    if (!texto || !*texto) return; // espeak leria a entrada padrão
    char copia[NARRACAO_TAM];
    snprintf(copia, sizeof copia, "%s", texto);
    char *argv[8] = {0};
    switch (programa) {
        case ESPEAK_NG: argv[0] = "espeak-ng"; argv[1] = "-v"; argv[2] = "pt-br"; argv[3] = "-s"; argv[4] = "165"; argv[5] = copia; break;
        case ESPEAK: argv[0] = "espeak"; argv[1] = "-v"; argv[2] = "pt"; argv[3] = "-s"; argv[4] = "165"; argv[5] = copia; break;
        case SPD_SAY: argv[0] = "spd-say"; argv[1] = "-l"; argv[2] = "pt"; argv[3] = "-w"; argv[4] = copia; break;
        case SAY: argv[0] = "say"; argv[1] = copia; break;
        default: return;
    }
    atual = executar(argv);
}

bool narracao_disponivel(void) { procurar(); return programa != SEM_VOZ; }
void narracao_inicializar(void) { signal(SIGPIPE, SIG_IGN); }
void narracao_finalizar(void) { fila_qtd = 0; calar(); }

void narracao_atualizar(void) {
    if (atual > 0 && waitpid(atual, NULL, WNOHANG) != 0) atual = 0;
    if (atual > 0 || !voz) return;
    const char *t = desenfileirar();
    if (t && narracao_disponivel()) iniciar_fala(t);
}

static void falar_agora(const char *texto) {
    fila_qtd = 0;
    if (!narracao_disponivel()) return;
    calar();
    iniciar_fala(texto);
}

/* ---------------------------------------------------------------------------------------- */
#else
bool narracao_disponivel(void) { return false; }
void narracao_inicializar(void) {}
void narracao_finalizar(void) {}
void narracao_atualizar(void) { fila_qtd = 0; }
static void falar_agora(const char *texto) { (void)texto; }
#endif

void narracao_definir_voz(bool ligada) {
    if (voz && !ligada) { fila_qtd = 0; falar_agora(""); }
    voz = ligada;
}

bool narracao_voz_ligada(void) { return voz; }

void narracao_falar(const char *texto, bool interromper) {
    char limpo[NARRACAO_TAM];
    if (!narracao_limpar(texto, limpo, sizeof limpo)) return;
    snprintf(ultima, sizeof ultima, "%s", limpo);
    versao++;
    if (!voz) return;
    if (interromper) falar_agora(limpo);
    else enfileirar(limpo);
}

const char *narracao_ultima(void) { return ultima; }
unsigned narracao_versao(void) { return versao; }
