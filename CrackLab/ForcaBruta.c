/*
 * ForcaBruta.c
 * ---------------------------------------------------------
 * Simulacao do modo Forca Bruta. Ver ForcaBruta.h.
 * Nenhum ataque real acontece aqui: so analise da senha e
 * calculo de tempo estimado a partir das taxas medidas.
 * ---------------------------------------------------------
 */

#include "ForcaBruta.h"
#include "Hash.h"
#include "Sha256.h"
#include "Aleatorio.h"
#include "Utf8.h"
#include "argon2.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>

const char CHARSET[] =
    "abcdefghijklmnopqrstuvwxyz"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "0123456789"
    "!@#$%^&*()-_=+[]{};:,.<>?/|~";

#define TAM_MINUSCULAS 26
#define TAM_MAIUSCULAS 26
#define TAM_DIGITOS    10
#define TAM_SIMBOLOS   33   /* pontuacao ASCII imprimivel + espaco */

/* Poder do atacante simulado no modo invasor (fixo): o desafio
   ali e acertar o plano, nao a dificuldade do atacante. */
#define MULTIPLICADOR_INVASOR 3e7
#define JANELA_INVASOR (3.0 * 86400.0)   /* 3 dias simulados */

static double g_taxaArgon = 1000.0;  /* valores padrao ate medir */
static double g_taxaSha = 2.0e6;

/* ----------------------------- taxas ----------------------------- */

static double agora(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

void fb_medir_taxas(void) {
    unsigned char salt[SALT_TAM] = {0}, saida[HASH_TAM];
    char texto[24];
    int n = 0;
    double inicio = agora(), s = 0.0;
    do {
        int len = snprintf(texto, sizeof(texto), "medida%d", n);
        argon2id_hash_raw(ARGON2_JOGO_T, ARGON2_JOGO_M, ARGON2_JOGO_P,
                          texto, (size_t)len, salt, SALT_TAM, saida, HASH_TAM);
        n++;
        s = agora() - inicio;
    } while (s < 0.2 || n < 20);
    g_taxaArgon = n / s;
    g_taxaSha = sha256_medir_taxa();
}

double fb_taxa_argon_local(void) { return g_taxaArgon; }
double fb_taxa_sha_local(void) { return g_taxaSha; }

/* ---------------------------- analise ---------------------------- */

static int tamanho_alfabeto(int classes) {
    int t = 0;
    if (classes & CL_MINUSCULA) t += TAM_MINUSCULAS;
    if (classes & CL_MAIUSCULA) t += TAM_MAIUSCULAS;
    if (classes & CL_DIGITO)    t += TAM_DIGITOS;
    if (classes & CL_SIMBOLO)   t += TAM_SIMBOLOS;
    return t;
}

/* A analise trabalha com caracteres Unicode, e nao com bytes: uma letra
   russa ocupa 2 bytes em UTF-8, uma japonesa 3 e um emoji 4. */
#define MAX_ANALISE 512          /* caracteres; a API aceita menos do que isso */
#define QTD(v) (sizeof(v) / sizeof((v)[0]))

/* Alfabetos bem maiores que as classes acima. O tamanho e o dos caracteres
   de uso comum (os que um ataque testaria primeiro), e nao o de tudo o que
   existe no Unicode. */
static const struct { uint32_t primeiro, ultimo; int tamanho; } ALFABETOS_GRANDES[] = {
    { 0x3040,  0x309F,  83 },    /* hiragana */
    { 0x30A0,  0x30FF,  83 },    /* katakana */
    { 0x3400,  0x9FFF,  2000 },  /* ideogramas do chines e do japones */
    { 0xAC00,  0xD7A3,  2000 },  /* silabas do coreano */
    { 0x1F000, 0x1FAFF, 1000 }   /* emojis */
};

/* Ordens que todo mundo conhece: linhas do teclado e, onde a ordem do
   alfabeto nao e a dos codigos Unicode, o proprio alfabeto. */
static const struct { int padrao; const uint32_t *ordem; } LINHAS[] = {
    { PD_TECLADO, U"qwertyuiop" }, { PD_TECLADO, U"asdfghjkl" }, { PD_TECLADO, U"zxcvbnm" }, { PD_TECLADO, U"1234567890" },
    { PD_TECLADO, U"йцукенгшщзхъ" }, { PD_TECLADO, U"фывапролджэ" }, { PD_TECLADO, U"ячсмитьбю" },
    { PD_TECLADO, U"ضصثقفغعهخحجد" }, { PD_TECLADO, U"شسيبلاتنمكط" }, { PD_TECLADO, U"ئءؤرلاىةوزظ" },
    { PD_SEQUENCIA, U"ابتثجحخدذرزسشصضطظعغفقكلمنهوي" },
    { PD_SEQUENCIA, U"あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめもやゆよらりるれろわをん" },
    { PD_SEQUENCIA, U"アイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホマミムメモヤユヨラリルレロワヲン" },
    { PD_SEQUENCIA, U"가나다라마바사아자차카타파하" },
    { PD_SEQUENCIA, U"一二三四五六七八九十" }
};

/* Senhas mais usadas (listas publicas de vazamentos), com as dos idiomas do
   jogo. Entram sem acento e sem enfeites: forma_basica() cuida das variacoes. */
static const uint32_t *const COMUNS[] = {
    U"123456", U"1234", U"12345", U"1234567", U"12345678", U"123456789", U"1234567890", U"111111", U"000000", U"123123",
    U"654321", U"666666", U"121212", U"112233", U"159753", U"5201314",
    U"qwerty", U"qwertyuiop", U"asdfgh", U"asdfghjkl", U"zxcvbnm", U"azerty", U"abc123", U"aa123456", U"1q2w3e4r", U"1qaz2wsx",
    U"q1w2e3r4",
    U"password", U"pass", U"welcome", U"admin", U"administrator", U"login", U"letmein", U"root", U"user", U"guest", U"test",
    U"master", U"hello", U"secret", U"changeme", U"default", U"iloveyou", U"lovely", U"angel", U"dragon", U"monkey",
    U"football", U"baseball", U"soccer", U"sunshine", U"princess", U"shadow", U"superman", U"batman", U"pokemon", U"naruto",
    U"starwars", U"trustno1", U"freedom", U"whatever", U"michael", U"jordan", U"jessica", U"ashley", U"charlie", U"daniel",
    U"computer", U"internet", U"samsung", U"google", U"cookie", U"chocolate", U"summer", U"hunter", U"killer", U"flower",
    U"senha", U"brasil", U"flamengo", U"corinthians", U"palmeiras", U"futebol", U"teamo", U"mudar", U"jesus", U"gabriel",
    U"familia", U"estrela", U"contrasena", U"hola", U"barcelona", U"realmadrid", U"motdepasse", U"soleil", U"bonjour",
    U"doudou", U"passwort", U"hallo", U"schatz", U"geheim", U"ciao", U"juventus", U"amoremio", U"wachtwoord", U"welkom",
    U"losenord", U"hejsan", U"woaini", U"sakura",
    U"пароль", U"привет", U"любовь", U"密码", U"我爱你", U"パスワード", U"さくら", U"비밀번호", U"사랑해", U"كلمةالسر", U"حبيبي"
};
#define LOG10_COMUNS 4.0         /* a lista inteira com caixa, trocas e acentos: umas 10 mil tentativas */

static uint32_t minuscula(uint32_t c) {
    if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x410 && c <= 0x42F)) return c + 0x20;
    return c >= 0x400 && c <= 0x40F ? c + 0x50 : c;
}

/* Classe (CL_*) do caractere. O cirilico tem maiusculas e minusculas como o
   latim; letras acentuadas e de alfabetos sem caixa contam como simbolo. */
static int classe_de(uint32_t c) {
    if (c >= '0' && c <= '9') return CL_DIGITO;
    uint32_t m = minuscula(c);
    if ((m >= 'a' && m <= 'z') || (m >= 0x430 && m <= 0x45F)) return m == c ? CL_MINUSCULA : CL_MAIUSCULA;
    return CL_SIMBOLO;
}

static int eh_letra(uint32_t c) {
    if (c < 0xC0) return classe_de(c) & (CL_MINUSCULA | CL_MAIUSCULA);
    return !(c >= 0x2000 && c <= 0x303F) && !(c >= 0x1F000 && c <= 0x1FFFF);   /* pontuacao, simbolos e emojis */
}

/* Separa a senha em caracteres e devolve quantos sao. Conta um so o que o
   jogador ve como um so: letra + acento separado, emoji com tom de pele,
   emojis unidos (familias), bandeiras. Algarismos arabes e de largura
   inteira viram 0-9. */
static int separar(const char *senha, uint32_t *c) {
    int n = 0, unir = 0, meiaBandeira = 0;
    uint32_t v;
    for (int b; n < MAX_ANALISE && (b = utf8_ler(senha, &v)) > 0; senha += b) {
        int bandeira = v >= 0x1F1E6 && v <= 0x1F1FF;
        int completa = unir || (bandeira && meiaBandeira) || v == 0x200D ||
                       (v >= 0x300 && v <= 0x36F) || (v >= 0xFE00 && v <= 0xFE0F) ||
                       (v >= 0x1F3FB && v <= 0x1F3FF) || (v >= 0xE0020 && v <= 0xE007F);
        unir = v == 0x200D;
        meiaBandeira = bandeira && !meiaBandeira;
        if (completa && n > 0) continue;
        if (v >= 0x660 && v <= 0x669) v = '0' + (v - 0x660);
        if (v >= 0x6F0 && v <= 0x6F9) v = '0' + (v - 0x6F0);
        if (v >= 0xFF10 && v <= 0xFF19) v = '0' + (v - 0xFF10);
        c[n++] = v;
    }
    return n;
}

static int alfabeto_de(const uint32_t *c, int n, int *classes) {
    int grande[QTD(ALFABETOS_GRANDES)] = {0};
    *classes = 0;
    for (int i = 0; i < n; i++) {
        *classes |= classe_de(c[i]);
        for (size_t g = 0; g < QTD(ALFABETOS_GRANDES); g++)
            if (c[i] >= ALFABETOS_GRANDES[g].primeiro && c[i] <= ALFABETOS_GRANDES[g].ultimo) grande[g] = 1;
    }
    int tamanho = tamanho_alfabeto(*classes);
    for (size_t g = 0; g < QTD(ALFABETOS_GRANDES); g++) if (grande[g]) tamanho += ALFABETOS_GRANDES[g].tamanho;
    return tamanho;
}

static int contar_distintos(const uint32_t *c, int n) {
    int distintos = 0;
    for (int i = 0; i < n; i++) {
        int j = 0;
        while (c[j] != c[i]) j++;
        if (j == i) distintos++;
    }
    return distintos;
}

/* Trechos de 4+ caracteres que seguem uma das LINHAS, para a frente ou para
   tras, sem diferenciar maiusculas. Devolve a soma dos excessos (tamanho - 1). */
static int reducao_linhas(const uint32_t *c, int n, int *padroes) {
    int reducao = 0;
    int i = 0;
    while (i < n) {
        int melhor = 0, padrao = 0;
        for (size_t l = 0; l < QTD(LINHAS); l++) {
            const uint32_t *linha = LINHAS[l].ordem;
            for (int p = 0; linha[p]; p++) {
                for (int dir = -1; dir <= 1; dir += 2) {
                    int k = 0;
                    while (i + k < n && p + dir * k >= 0 && minuscula(c[i + k]) == linha[p + dir * k]) k++;
                    if (k > melhor) { melhor = k; padrao = LINHAS[l].padrao; }
                }
            }
        }
        if (melhor >= 4) { reducao += melhor - 1; *padroes |= padrao; i += melhor; }
        else i++;
    }
    return reducao;
}

/* Sequencias de codigos consecutivos ("abcd", "4321") com 3+ chars. */
static int entra_em_sequencia(uint32_t c) { return c >= 0x80 || classe_de(c) != CL_SIMBOLO; }
static int reducao_sequencia(const uint32_t *c, int n, int *padroes) {
    int reducao = 0;
    int i = 0;
    while (i < n - 2) {
        uint32_t passo = c[i + 1] - c[i];   /* sem sinal: 1 ou "-1" */
        if ((passo == 1 || passo == UINT32_MAX) && entra_em_sequencia(c[i])) {
            int k = 1;
            while (i + k < n && c[i + k] - c[i + k - 1] == passo && entra_em_sequencia(c[i + k])) k++;
            if (k >= 3) {
                reducao += k - 1;
                if (k >= 4 || k == n) *padroes |= PD_SEQUENCIA;
                i += k;
                continue;
            }
        }
        i++;
    }
    return reducao;
}

/* log10 de quantas tentativas cobrem estes n caracteres, descontando
   sequencias, linhas do teclado e repeticoes. Anota os padroes achados. */
static double combinacoes(const uint32_t *c, int n, int *padroes) {
    int classes;
    double logAlf = log10((double)alfabeto_de(c, n, &classes));

    int reducao = reducao_sequencia(c, n, padroes);
    int redLinhas = reducao_linhas(c, n, padroes);
    if (redLinhas > reducao) reducao = redLinhas;

    int compEfetivo = n - reducao;
    if (compEfetivo < 1) compEfetivo = 1;
    double log10C = compEfetivo * logAlf;

    /* Poucos caracteres diferentes: o atacante so precisa combinar
       esses poucos -> espaco bem menor. */
    int distintos = contar_distintos(c, n);
    if (n >= 3 && (distintos <= 2 || distintos * 3 <= n)) {
        *padroes |= PD_REPETICAO;
        double alt = distintos * logAlf + log10((double)n) + n * log10((double)distintos);
        if (alt < log10C) log10C = alt;
    }
    return log10C;
}

/* Forma de um caractere para comparar com a lista de comuns: sem caixa, sem
   acento e com as trocas de sempre desfeitas ("P@ssw0rd" -> "password"). */
static uint32_t forma_basica(uint32_t c) {
    static const char SEM_ACENTO[] = "aaaaaaaceeeeiiiidnooooo/ouuuuypy";   /* U+00E0 a U+00FF */
    c = minuscula(c);
    if (c >= 0xE0 && c <= 0xFF) c = (uint32_t)SEM_ACENTO[c - 0xE0];
    switch (c) {
        case '4': case '@': return 'a';
        case '8': return 'b';
        case '3': return 'e';
        case '9': return 'g';
        case '1': case '!': case '|': case 'l': return 'i';
        case '0': return 'o';
        case '5': case '$': return 's';
        case '7': return 't';
        default: return c;
    }
}

/* A senha e uma das COMUNS, mesmo repetida ("senhasenha") ou com algarismos
   e simbolos em volta? Se for, devolve 1 e onde ela comeca e termina. */
static int achar_comum(const uint32_t *c, int n, int *inicio, int *fim) {
    int antes = 0, depois = n;   /* ate onde vao os enfeites de cada lado */
    while (antes < n && !eh_letra(c[antes])) antes++;
    while (depois > 0 && !eh_letra(c[depois - 1])) depois--;

    int achou = 0;
    for (size_t p = 0; p < QTD(COMUNS); p++) {
        const uint32_t *palavra = COMUNS[p];
        int tam = 0, temLetra = 0;
        for (; palavra[tam]; tam++) if (eh_letra(palavra[tam])) temLetra = 1;
        for (int i = 0; i <= antes && i + tam <= n; i++) {
            int k = 0;
            while (i + k < n && forma_basica(c[i + k]) == forma_basica(palavra[k % tam])) k++;
            k -= k % tam;   /* so palavras inteiras */
            if (k == 0 || i + k < depois) continue;
            if (!temLetra && k != n) continue;   /* "123456" dentro de um numero maior nao diz nada */
            if (!achou || k > *fim - *inicio) { *inicio = i; *fim = i + k; }
            achou = 1;
        }
    }
    return achou;
}

AnaliseSenha fb_analisar(const char *senha) {
    AnaliseSenha a;
    memset(&a, 0, sizeof(a));

    uint32_t c[MAX_ANALISE];
    int n = separar(senha, c);
    if (n == 0) return a;

    a.comprimento = n;
    a.tamanhoAlfabeto = alfabeto_de(c, n, &a.classes);
    if (a.classes == CL_DIGITO) a.padroes |= PD_SO_DIGITO;
    double log10C = combinacoes(c, n, &a.padroes);

    /* Senha comum: o ataque comeca por ela. Cada enfeite so multiplica as
       tentativas por 10, ou menos, se os enfeites tambem seguirem um padrao. */
    int inicio = 0, fim = 0;
    if (achar_comum(c, n, &inicio, &fim)) {
        a.padroes |= PD_COMUM;
        int ignorado = 0;
        double enfeites = 0.0;
        if (inicio > 0) enfeites += combinacoes(c, inicio, &ignorado);
        if (fim < n) enfeites += combinacoes(c + fim, n - fim, &ignorado);
        double comum = LOG10_COMUNS + fmin(enfeites, inicio + n - fim);
        if (comum < log10C) log10C = comum;
    }
    hash_apagar(c, sizeof(c));

    a.log10Combinacoes = log10C;
    a.bitsEntropia = log10C / log10(2.0);

    int pont = (int)(a.bitsEntropia / 12.0);
    if (pont > 6) pont = 6;
    if (pont < 0) pont = 0;
    a.pontuacao = pont;
    a.classificacao = a.bitsEntropia < 36.0 ? 0 : (a.bitsEntropia < 60.0 ? 1 : 2);
    return a;
}

/* --------------------------- simulacao --------------------------- */

double fb_multiplicador_atacante(Dificuldade d) {
    switch (d) {
        case DIF_EASY:       return 1e5;
        case DIF_OK:         return 1e6;
        case DIF_HARD:       return 1e7;
        case DIF_ULTRA_HARD:
        default:             return 1e8;
    }
}

static double pot10_limitado(double expoente) {
    if (expoente > 300) expoente = 300;
    return pow(10.0, expoente);
}

/* Tempo medio = metade do espaco / taxa (em log10 para nao estourar). */
static SimulacaoForca simular_com(double log10Comb, double multiplicador) {
    SimulacaoForca s;
    memset(&s, 0, sizeof(s));
    s.janela = FB_JANELA_SEGUNDOS;
    s.taxaArgon = g_taxaArgon * multiplicador;
    s.taxaArgonProd = s.taxaArgon * ((double)ARGON2_JOGO_M * ARGON2_JOGO_T) /
                                    ((double)ARGON2_PROD_M * ARGON2_PROD_T);
    s.taxaSha = g_taxaSha * multiplicador;

    double l2 = log10(2.0);
    s.segArgon     = pot10_limitado(log10Comb - l2 - log10(s.taxaArgon));
    s.segArgonProd = pot10_limitado(log10Comb - l2 - log10(s.taxaArgonProd));
    s.segSha       = pot10_limitado(log10Comb - l2 - log10(s.taxaSha));

    s.quebrada = s.segArgon <= s.janela;
    if (s.quebrada) s.fracaoPercorrida = 0.5;
    else s.fracaoPercorrida = s.janela / (2.0 * s.segArgon); /* < 0.5 */
    return s;
}

SimulacaoForca fb_simular(double log10Combinacoes, Dificuldade d) {
    return simular_com(log10Combinacoes, fb_multiplicador_atacante(d));
}

/* ---------------------------- senha do bot ---------------------------- */

static const char *const GRUPOS[4] = {
    "abcdefghijklmnopqrstuvwxyz",
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ",
    "0123456789",
    "!@#$%^&*()-_=+[]{};:,.<>?/|~"
};

void fb_gerar_senha_bot(Dificuldade d, char *saida, size_t tam) {
    int minLen, maxLen, minClasses, maxClasses;
    switch (d) {
        case DIF_EASY:       minLen = 4;  maxLen = 6;  minClasses = 1; maxClasses = 2; break;
        case DIF_OK:         minLen = 7;  maxLen = 9;  minClasses = 2; maxClasses = 3; break;
        case DIF_HARD:       minLen = 9;  maxLen = 12; minClasses = 3; maxClasses = 4; break;
        case DIF_ULTRA_HARD:
        default:             minLen = 14; maxLen = 20; minClasses = 4; maxClasses = 4; break;
    }
    int len = minLen + aleatorio_int(maxLen - minLen + 1);
    if ((size_t)len >= tam) len = (int)tam - 1;

    /* Escolhe quais classes o bot usa (sempre comeca pelas minusculas,
       como uma pessoa faria). */
    int qtdClasses = minClasses + aleatorio_int(maxClasses - minClasses + 1);
    int usar[4] = {1, 0, 0, 0};
    int ordem[3] = {1, 2, 3};
    for (int i = 2; i > 0; i--) { int j = aleatorio_int(i + 1); int t = ordem[i]; ordem[i] = ordem[j]; ordem[j] = t; }
    for (int i = 0; i < qtdClasses - 1; i++) usar[ordem[i]] = 1;

    char grupoDe[64];
    int pos = 0;
    for (int g = 0; g < 4 && pos < len; g++) if (usar[g]) grupoDe[pos++] = (char)g; /* um de cada */
    while (pos < len) {
        int g;
        do { g = aleatorio_int(4); } while (!usar[g]);
        grupoDe[pos++] = (char)g;
    }
    for (int i = len - 1; i > 0; i--) { int j = aleatorio_int(i + 1); char t = grupoDe[i]; grupoDe[i] = grupoDe[j]; grupoDe[j] = t; }

    for (int i = 0; i < len; i++) {
        const char *grupo = GRUPOS[(int)grupoDe[i]];
        saida[i] = grupo[aleatorio_int((int)strlen(grupo))];
    }
    saida[len] = '\0';
}

/* --------------------------- plano do invasor --------------------------- */

double fb_multiplicador_invasor(void) { return MULTIPLICADOR_INVASOR; }
double fb_janela_invasor(void) { return JANELA_INVASOR; }

/* log10( soma de 10^t para t em termos[] ) sem estourar. */
static double log10_soma(const double *termos, int n) {
    if (n <= 0) return -INFINITY;
    double max = termos[0];
    for (int i = 1; i < n; i++) if (termos[i] > max) max = termos[i];
    double s = 0.0;
    for (int i = 0; i < n; i++) s += pow(10.0, termos[i] - max);
    return max + log10(s);
}

ResultadoPlano fb_avaliar_plano(const PlanoAtaque *plano, const AnaliseSenha *alvo, Dificuldade d) {
    (void)d;
    ResultadoPlano r;
    memset(&r, 0, sizeof(r));

    int classes = plano->classes & (CL_MINUSCULA | CL_MAIUSCULA | CL_DIGITO | CL_SIMBOLO);
    if (!classes) classes = CL_MINUSCULA;
    int cmin = plano->compMin < 1 ? 1 : plano->compMin;
    int cmax = plano->compMax < cmin ? cmin : plano->compMax;
    if (cmax > 64) cmax = 64;

    double logA = log10((double)tamanho_alfabeto(classes));
    double termos[64];
    int n = 0;
    for (int L = cmin; L <= cmax; L++) termos[n++] = L * logA;
    r.log10Espaco = log10_soma(termos, n);

    r.cobre = ((alvo->classes & ~classes) == 0) &&
              alvo->comprimento >= cmin && alvo->comprimento <= cmax;

    double log10Ate;
    if (r.cobre) {
        /* tamanhos menores inteiros + metade do tamanho certo */
        double t2[65];
        int m = 0;
        for (int L = cmin; L < alvo->comprimento; L++) t2[m++] = L * logA;
        t2[m++] = alvo->comprimento * logA - log10(2.0);
        log10Ate = log10_soma(t2, m);
    } else {
        log10Ate = r.log10Espaco; /* percorre tudo e nao acha */
    }

    /* simular_com usa "metade do espaco"; compensa somando log10(2). */
    r.sim = simular_com(log10Ate + log10(2.0), MULTIPLICADOR_INVASOR);
    r.sim.janela = JANELA_INVASOR;
    r.sim.quebrada = r.sim.segArgon <= r.sim.janela;
    r.sim.fracaoPercorrida = r.sim.quebrada ? 1.0 : r.sim.janela / r.sim.segArgon;
    if (!r.cobre) {
        r.sim.quebrada = 0;
        double total = r.sim.segArgon;
        r.sim.fracaoPercorrida = total > 0 ? (r.sim.janela / total) : 1.0;
        if (r.sim.fracaoPercorrida > 1.0) r.sim.fracaoPercorrida = 1.0;
    }
    return r;
}
