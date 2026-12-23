/* Analise de forca: senhas em qualquer alfabeto, padroes e senhas comuns (ForcaBruta.c). */
#include "ForcaBruta.h"
#include "teste.h"

#include <math.h>
#include <string.h>

enum { FRACA, MEDIA, FORTE };
#define TODOS (PD_REPETICAO | PD_SEQUENCIA | PD_TECLADO | PD_SO_DIGITO | PD_COMUM)

/* Confere a classificacao e, nos bits de 'mascara', os padroes. */
static void senha(int linha, const char *s, int classificacao, int padroes, int mascara) {
    AnaliseSenha a = fb_analisar(s);
    if (a.classificacao == classificacao && (a.padroes & mascara) == padroes) return;
    g_falhas++;
    printf("linha %d: \"%s\": classificacao %d (esperada %d), padroes %d (esperados %d), %.1f bits, %d caracteres\n",
           linha, s, a.classificacao, classificacao, a.padroes & mascara, padroes, a.bitsEntropia, a.comprimento);
}
#define SENHA(s, classificacao, padroes) senha(__LINE__, s, classificacao, padroes, TODOS)
#define TEM(s, classificacao, padrao) senha(__LINE__, s, classificacao, padrao, padrao)

static int tamanho(const char *s) { return fb_analisar(s).comprimento; }

/* Senhas ASCII fora da lista de comuns: os numeros sao os da versao 3.0. */
static void igual_a_antes(int linha, const char *s, int classes, int alfabeto, int padroes, double bits) {
    AnaliseSenha a = fb_analisar(s);
    if (a.comprimento == (int)strlen(s) && a.classes == classes && a.tamanhoAlfabeto == alfabeto && a.padroes == padroes &&
        fabs(a.bitsEntropia - bits) < 0.01) return;
    g_falhas++;
    printf("linha %d: \"%s\" mudou: classes %d, alfabeto %d, padroes %d, %.2f bits\n", linha, s, a.classes, a.tamanhoAlfabeto,
           a.padroes, a.bitsEntropia);
}
#define IGUAL(...) igual_a_antes(__LINE__, __VA_ARGS__)

int main(void) {
    /* uma frase comum em cada idioma do jogo e forte e nao tem padrao nenhum */
    SENHA("chuva forte no sábado", FORTE, 0);
    SENHA("mañana lloverá en Córdoba", FORTE, 0);
    SENHA("où est passé l'été dernier", FORTE, 0);
    SENHA("Grüße aus dem Frühling", FORTE, 0);
    SENHA("perché no, è già così", FORTE, 0);
    SENHA("een coöperatie in één dag", FORTE, 0);
    SENHA("två små åar över ängen", FORTE, 0);
    SENHA("rainy evening in Glasgow", FORTE, 0);
    SENHA("Дождливый вечер в Казани", FORTE, 0);
    SENHA("الشمس تشرق كل صباح جديد", FORTE, 0);
    SENHA("さくらの木の下で会いましょう", FORTE, 0);
    SENHA("桜の花が咲いた", FORTE, 0);
    SENHA("明天早上去公园跑步", FORTE, 0);
    SENHA("내일아침공원에서달리기", FORTE, 0);

    /* a mesma quantidade e variedade de letras vale o mesmo em russo e em latim */
    CONFERE(fb_analisar("дождливый").bitsEntropia == fb_analisar("zbovikqse").bitsEntropia);
    CONFERE(fb_analisar("Дождливый").classes == (CL_MAIUSCULA | CL_MINUSCULA));
    CONFERE(fb_analisar("ЁЖИК ёжик 7").classes == (CL_MAIUSCULA | CL_MINUSCULA | CL_DIGITO | CL_SIMBOLO));

    /* tamanho em caracteres, e nao em bytes nem em pedacos de emoji */
    CONFERE(tamanho("ação") == 4);
    CONFERE(tamanho("a\xCC\x81" "bc") == 3);                 /* a + acento separado */
    CONFERE(tamanho("日本語") == 3);
    CONFERE(tamanho("😀😀") == 2);
    CONFERE(tamanho("👍🏽") == 1);                            /* tom de pele */
    CONFERE(tamanho("👨‍👩‍👧‍👦") == 1);                             /* quatro emojis unidos */
    CONFERE(tamanho("🇧🇷🇯🇵") == 2);                          /* bandeiras: dois codigos cada */
    CONFERE(tamanho("❤️x") == 2);
    CONFERE(tamanho("\xFF") == 1);                           /* byte invalido */
    TEM("👨‍👩‍👧‍👦👨‍👩‍👧‍👦", FRACA, 0);

    /* repeticao */
    SENHA("яяяяяяяяяяяя", FRACA, PD_REPETICAO);
    SENHA("ああああああああああ", FRACA, PD_REPETICAO);
    SENHA("😀😀😀😀😀😀😀😀😀😀", FRACA, PD_REPETICAO);
    SENHA("اااااااااااااا", FRACA, PD_REPETICAO);

    /* sequencias e teclado tambem existem fora do latim */
    TEM("абвгдежзий", FRACA, PD_SEQUENCIA);
    TEM("あいうえおかきくけこ", FRACA, PD_SEQUENCIA);
    TEM("アイウエオカキクケコ", FRACA, PD_SEQUENCIA);
    TEM("가나다라마바사아자차", FRACA, PD_SEQUENCIA);
    TEM("ابتثجحخدذر", FRACA, PD_SEQUENCIA);
    TEM("一二三四五六七八九十", FRACA, PD_SEQUENCIA);
    TEM("йцукенгшщз", FRACA, PD_TECLADO);
    TEM("ЙЦУКЕНГШЩЗ", FRACA, PD_TECLADO);
    TEM("ضصثقفغعهخحجد", FRACA, PD_TECLADO);
    /* algarismos arabes e de largura inteira sao algarismos */
    SENHA("٨٥٢٠١٩٤٧", FRACA, PD_SO_DIGITO);
    SENHA("９０８２５１７３", FRACA, PD_SO_DIGITO);
    TEM("١٢٣٤٥٦", FRACA, PD_COMUM);

    /* ASCII: nada muda para quem nao usa senha comum */
    IGUAL("", 0, 0, 0, 0.0);
    IGUAL("x", CL_MINUSCULA, 26, 0, 4.70);
    IGUAL("correct horse battery", CL_MINUSCULA | CL_SIMBOLO, 59, 0, 123.54);
    IGUAL("x7Kq#mP2vL9z", 15, 95, 0, 78.84);
    IGUAL("mnopqrs", CL_MINUSCULA, 26, PD_SEQUENCIA, 4.70);
    IGUAL("Lkjhgfd77", 7, 62, PD_TECLADO, 17.86);
    IGUAL("aabbaabbaabb", CL_MINUSCULA, 26, PD_REPETICAO, 24.99);
    IGUAL("83920174", CL_DIGITO, 10, PD_SO_DIGITO, 26.58);
    IGUAL("zzzxxxyyy", CL_MINUSCULA, 26, PD_REPETICAO, 31.54);

    /* senhas comuns, com as variacoes de sempre, sao fracas */
    TEM("password", FRACA, PD_COMUM);
    TEM("P@ssw0rd123!", FRACA, PD_COMUM);
    TEM("Password2024!", FRACA, PD_COMUM);
    TEM("Iloveyou2024!!", FRACA, PD_COMUM);
    TEM("Princess2024!!", FRACA, PD_COMUM);
    TEM("Flamengo@2024", FRACA, PD_COMUM);
    TEM("Senha@123456", FRACA, PD_COMUM);
    TEM("Admin@2024#", FRACA, PD_COMUM);
    TEM("@dm1n", FRACA, PD_COMUM);
    TEM("Trustno1Trustno1", FRACA, PD_COMUM);
    TEM("***DRAGON***", FRACA, PD_COMUM);
    TEM("password!!!!!!!!!!!!!!!!!!!!!!!!", FRACA, PD_COMUM);
    TEM("Password😀", FRACA, PD_COMUM);
    TEM("Contraseña2024", FRACA, PD_COMUM);
    TEM("Lösenord1!", FRACA, PD_COMUM);
    TEM("Пароль2024!", FRACA, PD_COMUM);
    TEM("パスワード123", FRACA, PD_COMUM);
    TEM("密码123456", FRACA, PD_COMUM);
    TEM("비밀번호1234", FRACA, PD_COMUM);
    TEM("123456", FRACA, PD_COMUM);

    /* mas so quando a palavra comum e a senha: com 20 caracteres ao acaso em volta, segue forte */
    TEM("password#81%42$97&60!53@", FORTE, PD_COMUM);
    SENHA("passwordless login rocks", FORTE, 0);
    SENHA("minha senha tem um dragon", FORTE, 0);
    SENHA("Dragonfly-Umbrella-42", FORTE, 0);
    SENHA("83741234", FRACA, PD_SO_DIGITO | PD_SEQUENCIA | PD_TECLADO);

    /* o maximo que cabe, sem passar do buffer (o ASan confere) */
    static char grande[4 * 3000 + 1];
    for (int i = 0; i < 3000; i++) memcpy(grande + 4 * i, "\xF0\x9F\x98\x80", 4);
    TEM(grande, FRACA, PD_REPETICAO);
    memset(grande, '7', sizeof(grande) - 1);
    TEM(grande, FRACA, PD_REPETICAO);
    return g_falhas != 0;
}
