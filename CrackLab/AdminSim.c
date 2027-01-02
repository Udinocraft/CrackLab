/*
 * AdminSim.c - ver AdminSim.h. So regras de jogo: nenhum ataque real.
 */
#include "AdminSim.h"
#include "ForcaBruta.h"
#include "Aleatorio.h"

#include <string.h>

/* ------------------------------ tabelas ------------------------------ */

/* 0 pouco indicada, 1 boa, 2 ideal. */
static const unsigned char ADEQUACAO[AD_S_TOTAL][AD_L_TOTAL] = {
    /*               Py C  C++ Rust Java Go JS PHP TS */
    [AD_S_BANCO]    = { 1, 0, 1,  2,   2,  2, 0,  0, 1 },
    [AD_S_LOJA]     = { 1, 0, 0,  1,   1,  1, 2,  2, 2 },
    [AD_S_SOCIAL]   = { 2, 0, 0,  1,   1,  2, 1,  1, 2 },
    [AD_S_HOSPITAL] = { 1, 0, 0,  2,   2,  1, 0,  0, 1 },
    [AD_S_BLOG]     = { 1, 0, 0,  0,   0,  1, 2,  2, 2 },
    [AD_S_JOGO]     = { 0, 1, 2,  2,   1,  1, 1,  0, 1 },
};

/* Tracos 0..2: desempenho (capacidade contra DoS), acesso seguro ao
   banco por padrao, bibliotecas de hash de senha prontas. */
static const unsigned char TRACO[AD_L_TOTAL][AD_T_TOTAL] = {
    [AD_L_PYTHON] = { 0, 2, 2 },
    [AD_L_C]      = { 2, 0, 1 },
    [AD_L_CPP]    = { 2, 0, 1 },
    [AD_L_RUST]   = { 2, 2, 2 },
    [AD_L_JAVA]   = { 1, 2, 2 },
    [AD_L_GO]     = { 2, 1, 2 },
    [AD_L_JS]     = { 1, 1, 1 },
    [AD_L_PHP]    = { 0, 1, 2 },
    [AD_L_TS]     = { 1, 2, 1 },
};

static const int CUSTO_FORCA[AD_F_TOTAL] = { 2, 2, 3 };
static const int CUSTO_SOCIAL[AD_E_TOTAL] = { 2, 2 };

/* Prioridade de compra da vitima em cada tipo de site. Ela nao sabe
   quais ataques vem, entao reparte o dinheiro pelo que o site mais
   teme. Item = familia * 16 + id. */
#define IT(f, i) ((f) * 16 + (i))
#define S_(i) IT(AD_A_SQLI, i)
#define D_(i) IT(AD_A_DOS, i)
#define F_(i) IT(AD_A_FORCA, i)
#define E_(i) IT(AD_A_SOCIAL, i)
#define AD_ITENS (AD_F_TOTAL + SQ_D_TOTAL + DS_D_TOTAL + AD_E_TOTAL)

static const int PRIORIDADE[AD_S_TOTAL][AD_ITENS] = {
    [AD_S_BANCO] = {
        S_(SQ_D_PARAM), F_(AD_F_2FA), S_(SQ_D_PARAM_INTERNO), F_(AD_F_HASH), E_(AD_E_TREINO),
        D_(DS_D_CDN), F_(AD_F_POLITICA), S_(SQ_D_ERROS), S_(SQ_D_PRIVILEGIO), E_(AD_E_CANAL),
        D_(DS_D_LIMITE), S_(SQ_D_VALIDACAO), D_(DS_D_FIREWALL), S_(SQ_D_WAF), S_(SQ_D_LIMITE),
        D_(DS_D_CACHE), S_(SQ_D_TIMEOUT), D_(DS_D_ESCALA), D_(DS_D_DESAFIO),
    },
    [AD_S_LOJA] = {
        D_(DS_D_CDN), S_(SQ_D_PARAM), F_(AD_F_HASH), D_(DS_D_CACHE), F_(AD_F_POLITICA),
        E_(AD_E_TREINO), S_(SQ_D_PARAM_INTERNO), D_(DS_D_LIMITE), F_(AD_F_2FA), S_(SQ_D_ERROS),
        D_(DS_D_FIREWALL), S_(SQ_D_VALIDACAO), E_(AD_E_CANAL), S_(SQ_D_PRIVILEGIO), D_(DS_D_ESCALA),
        S_(SQ_D_WAF), S_(SQ_D_LIMITE), D_(DS_D_DESAFIO), S_(SQ_D_TIMEOUT),
    },
    [AD_S_SOCIAL] = {
        F_(AD_F_HASH), E_(AD_E_TREINO), F_(AD_F_POLITICA), S_(SQ_D_PARAM), F_(AD_F_2FA),
        D_(DS_D_CDN), E_(AD_E_CANAL), S_(SQ_D_PARAM_INTERNO), D_(DS_D_CACHE), D_(DS_D_LIMITE),
        S_(SQ_D_ERROS), S_(SQ_D_PRIVILEGIO), D_(DS_D_FIREWALL), S_(SQ_D_VALIDACAO), S_(SQ_D_WAF),
        S_(SQ_D_LIMITE), D_(DS_D_ESCALA), D_(DS_D_DESAFIO), S_(SQ_D_TIMEOUT),
    },
    [AD_S_HOSPITAL] = {
        S_(SQ_D_PARAM), E_(AD_E_TREINO), F_(AD_F_2FA), S_(SQ_D_PARAM_INTERNO), F_(AD_F_HASH),
        E_(AD_E_CANAL), D_(DS_D_CDN), F_(AD_F_POLITICA), S_(SQ_D_PRIVILEGIO), S_(SQ_D_ERROS),
        D_(DS_D_LIMITE), S_(SQ_D_VALIDACAO), D_(DS_D_FIREWALL), S_(SQ_D_WAF), D_(DS_D_CACHE),
        S_(SQ_D_LIMITE), S_(SQ_D_TIMEOUT), D_(DS_D_ESCALA), D_(DS_D_DESAFIO),
    },
    [AD_S_BLOG] = {
        D_(DS_D_CDN), D_(DS_D_CACHE), F_(AD_F_HASH), S_(SQ_D_PARAM), D_(DS_D_LIMITE),
        E_(AD_E_TREINO), F_(AD_F_POLITICA), S_(SQ_D_PARAM_INTERNO), D_(DS_D_FIREWALL), S_(SQ_D_ERROS),
        F_(AD_F_2FA), D_(DS_D_ESCALA), S_(SQ_D_VALIDACAO), E_(AD_E_CANAL), S_(SQ_D_PRIVILEGIO),
        S_(SQ_D_WAF), D_(DS_D_DESAFIO), S_(SQ_D_LIMITE), S_(SQ_D_TIMEOUT),
    },
    [AD_S_JOGO] = {
        D_(DS_D_CDN), D_(DS_D_ESCALA), D_(DS_D_FIREWALL), F_(AD_F_HASH), D_(DS_D_LIMITE),
        F_(AD_F_POLITICA), S_(SQ_D_PARAM), E_(AD_E_TREINO), F_(AD_F_2FA), D_(DS_D_CACHE),
        S_(SQ_D_PARAM_INTERNO), D_(DS_D_DESAFIO), S_(SQ_D_ERROS), E_(AD_E_CANAL), S_(SQ_D_PRIVILEGIO),
        S_(SQ_D_VALIDACAO), S_(SQ_D_WAF), S_(SQ_D_LIMITE), S_(SQ_D_TIMEOUT),
    },
};

#define CHANCE_PULAR 0.15          /* 1a passada: a vitima pode deixar um item para depois */
#define ORCAMENTO_BASE 8
#define ORCAMENTO_POR_ADEQUACAO 3
#define SQL_RECON 1
#define DOS_ATAQUE_BASE 135.0
#define DOS_CHANCE_REFOCO 0.6

/* ------------------------------ consultas ------------------------------ */

int ad_adequacao(int site, int ling) {
    if (site < 0 || site >= AD_S_TOTAL || ling < 0 || ling >= AD_L_TOTAL) return -1;
    return ADEQUACAO[site][ling];
}

int ad_traco(int ling, int traco) {
    if (ling < 0 || ling >= AD_L_TOTAL || traco < 0 || traco >= AD_T_TOTAL) return -1;
    return TRACO[ling][traco];
}

int ad_custo(int familia, int id, int ling) {
    if (ling < 0 || ling >= AD_L_TOTAL) return 99;
    switch (familia) {
        case AD_A_FORCA:
            if (id < 0 || id >= AD_F_TOTAL) return 99;
            if (id == AD_F_HASH) {
                static const int HASH[3] = { 2, 1, 0 };   /* senhas 0, 1, 2 */
                return HASH[TRACO[ling][AD_T_SENHAS]];
            }
            return CUSTO_FORCA[id];
        case AD_A_SQLI:
            if (id < 0 || id >= SQ_D_TOTAL) return 99;
            if (id == SQ_D_PARAM) {
                static const int PARAM[3] = { 6, 3, 0 };  /* banco seguro 0, 1, 2 */
                return PARAM[TRACO[ling][AD_T_BANCO]];
            }
            return sq_custo((SqlDefesa)id);
        case AD_A_DOS:
            if (id < 0 || id >= DS_D_TOTAL) return 99;
            return ds_custo((DosDefesa)id);
        case AD_A_SOCIAL:
            if (id < 0 || id >= AD_E_TOTAL) return 99;
            return CUSTO_SOCIAL[id];
        default:
            return 99;
    }
}

int ad_config_valida(const AdConfig *c) {
    if (!c) return 0;
    if (c->site < 0 || c->site >= AD_S_TOTAL) return 0;
    if (c->ling < 0 || c->ling >= AD_L_TOTAL) return 0;
    if (c->qtdAtaques < 1 || c->qtdAtaques > AD_MAX_ATAQUES) return 0;
    for (int i = 0; i < c->qtdAtaques; i++) {
        if (c->ataques[i] < 0 || c->ataques[i] >= AD_A_TOTAL) return 0;
        for (int k = 0; k < i; k++) if (c->ataques[k] == c->ataques[i]) return 0;
    }
    return c->aposta >= -1 && c->aposta <= 1;
}

/* ------------------------------ vitima ------------------------------ */

static int *ativa_de(AdPartida *p, int familia, int id) {
    switch (familia) {
        case AD_A_FORCA:  return &p->forcaAtivas[id];
        case AD_A_SQLI:   return &p->sqlAtivas[id];
        case AD_A_DOS:    return &p->dosAtivas[id];
        default:          return &p->socialAtivas[id];
    }
}

static void comprar(AdPartida *p, int familia, int id, int custo) {
    int *ativa = ativa_de(p, familia, id);
    if (*ativa || p->qtdCompras >= AD_MAX_COMPRAS || p->gasto + custo > p->orcamento) return;
    *ativa = 1;
    p->gasto += custo;
    AdCompra *c = &p->compras[p->qtdCompras++];
    c->familia = familia;
    c->id = id;
    c->custo = custo;
}

/* Passada 0: o que a linguagem ja traz de graca. Passada 1: segue a
   prioridade do site, as vezes deixando um item para depois. Passada
   2: gasta o que sobrou na mesma ordem. */
static void vitima_comprar(AdPartida *p) {
    const int *ordem = PRIORIDADE[p->cfg.site];
    for (int passada = 0; passada < 3; passada++) {
        for (int k = 0; k < AD_ITENS; k++) {
            int familia = ordem[k] / 16, id = ordem[k] % 16;
            int custo = ad_custo(familia, id, p->cfg.ling);
            if (passada == 0 && custo != 0) continue;
            if (passada == 1 && aleatorio_real() < CHANCE_PULAR) continue;
            comprar(p, familia, id, custo);
        }
    }
}

/* ------------------------------ ataques ------------------------------ */

/* Reconhecimento e depois tecnicas que nenhuma defesa ja vista
   bloqueia com certeza. */
static int sql_atacar(AdPartida *p, AdSql *saida) {
    SqlInvasor s;
    memset(&s, 0, sizeof(s));
    s.dif = DIF_OK;
    s.tentativas = AD_SQL_PASSOS;
    memcpy(s.defesas, p->sqlAtivas, sizeof(s.defesas));

    saida->qtd = 0;
    for (int i = 0; i < SQL_RECON && !s.fim; i++) saida->passos[saida->qtd++] = sq_invasor_agir(&s, -1, 0);
    while (!s.fim && saida->qtd < AD_SQL_PASSOS) {
        int boas[SQ_T_TOTAL], nBoas = 0, livres[SQ_T_TOTAL], nLivres = 0;
        for (int t = 0; t < SQ_T_TOTAL; t++) {
            if (s.testadas[t]) continue;
            livres[nLivres++] = t;
            int barrada = 0;
            for (int d = 0; d < SQ_D_TOTAL; d++)
                if (s.reveladas[d] && sq_bloqueia((SqlDefesa)d, (SqlTecnica)t)) barrada = 1;
            if (!barrada) boas[nBoas++] = t;
        }
        if (nLivres == 0) break;
        int t = nBoas > 0 ? boas[aleatorio_int(nBoas)] : livres[aleatorio_int(nLivres)];
        saida->passos[saida->qtd++] = sq_invasor_agir(&s, t, 0);
    }
    return s.venceu;
}

/* Ondas que crescem; da segunda em diante o bot tende a mirar o vetor
   menos protegido. Linguagem mais rapida = servidor aguenta mais. */
static int dos_atacar(AdPartida *p, AdDos *saida) {
    static const double MULT[3] = { 0.75, 1.0, 1.3 };   /* desempenho 0, 1, 2 */
    saida->multCapacidade = MULT[TRACO[p->cfg.ling][AD_T_DESEMPENHO]];
    double soma = 0.0;
    for (int o = 0; o < AD_DOS_ONDAS; o++) {
        double ataque[DS_V_TOTAL];
        int foco = aleatorio_int(DS_V_TOTAL);
        if (o > 0 && aleatorio_real() < DOS_CHANCE_REFOCO) foco = ds_vetor_mais_aberto(p->dosAtivas);
        ds_distribuir_ataque(DOS_ATAQUE_BASE * (1.0 + 0.12 * o), foco, ataque);
        saida->foco[o] = foco;
        saida->ondas[o] = ds_rodar_onda(ataque, p->dosAtivas, saida->multCapacidade);
        soma += saida->ondas[o].disponibilidadeOnda;
    }
    saida->media = soma / AD_DOS_ONDAS;
    return saida->media < ds_meta_vitima();
}

/* Politica de senha = senhas fortes; hash lento = Argon2id em vez de
   SHA-256; 2FA = a senha quebrada sozinha nao abre a conta. */
static int forca_atacar(AdPartida *p, AdForca *saida) {
    char senha[32];
    saida->politica = p->forcaAtivas[AD_F_POLITICA];
    saida->hashLento = p->forcaAtivas[AD_F_HASH];
    saida->doisFatores = p->forcaAtivas[AD_F_2FA];
    Dificuldade nivel = saida->politica ? (aleatorio_int(2) ? DIF_ULTRA_HARD : DIF_HARD)
                                        : (aleatorio_int(2) ? DIF_OK : DIF_EASY);
    fb_gerar_senha_bot(nivel, senha, sizeof(senha));
    AnaliseSenha a = fb_analisar(senha);
    memset(senha, 0, sizeof(senha));
    SimulacaoForca s = fb_simular(a.log10Combinacoes, DIF_OK);
    saida->comprimento = a.comprimento;
    saida->classes = a.classes;
    saida->log10Combinacoes = a.log10Combinacoes;
    saida->segundos = saida->hashLento ? s.segArgon : s.segSha;
    saida->janela = s.janela;
    saida->quebrada = saida->segundos <= saida->janela;
    return saida->quebrada && !saida->doisFatores;
}

/* O bot invasor escolhe quase sempre a mensagem mais discreta; o
   treinamento e a confirmacao por outro canal deixam a vitima mais
   atenta (nivel do bot vitima). */
static int social_atacar(AdPartida *p, AdSocial *saida) {
    SeInvasor s;
    int nivel = 1 + p->socialAtivas[AD_E_TREINO] + p->socialAtivas[AD_E_CANAL];
    if (nivel > DIF_ULTRA_HARD) nivel = DIF_ULTRA_HARD;
    saida->persona = aleatorio_int(SE_P_TOTAL);
    saida->nivel = nivel;
    se_invasor_iniciar(&s, (Dificuldade)nivel, saida->persona, SE_A_MARINA, SE_DIALOGO_NORMAL);
    saida->qtd = 0;
    while (!s.fim && saida->qtd < AD_SOCIAL_PASSOS) {
        double r = aleatorio_real();
        int slot = r < 0.6 ? 0 : (r < 0.9 ? 1 : 2);
        SeRespostaInvasor ri;
        if (!se_invasor_responder(&s, slot, &ri)) break;
        saida->slot[saida->qtd] = slot;
        saida->desconfiada[saida->qtd] = ri.desconfiada;
        saida->suspeita[saida->qtd] = ri.suspeitaDepois;
        saida->qtd++;
    }
    saida->motivo = s.motivo;
    saida->sinais = s.sinais;
    return s.venceu;
}

/* ------------------------------ partida ------------------------------ */

int ad_jogar(const AdConfig *cfg, AdPartida *p) {
    if (!ad_config_valida(cfg) || !p) return 0;
    memset(p, 0, sizeof(*p));
    p->cfg = *cfg;
    p->adequacao = ADEQUACAO[cfg->site][cfg->ling];
    p->orcamento = ORCAMENTO_BASE + ORCAMENTO_POR_ADEQUACAO * p->adequacao + aleatorio_int(3);
    vitima_comprar(p);

    for (int i = 0; i < cfg->qtdAtaques; i++) {
        AdResultado *r = &p->res[i];
        r->tipo = cfg->ataques[i];
        switch (r->tipo) {
            case AD_A_FORCA: r->sucesso = forca_atacar(p, &r->forca); break;
            case AD_A_SQLI:  r->sucesso = sql_atacar(p, &r->sql); break;
            case AD_A_DOS:   r->sucesso = dos_atacar(p, &r->dos); break;
            default:         r->sucesso = social_atacar(p, &r->social); break;
        }
        if (r->sucesso) p->invasorVenceu = 1;
    }
    p->acertou = cfg->aposta < 0 ? -1 : ((cfg->aposta == 1) == p->invasorVenceu);
    return 1;
}
