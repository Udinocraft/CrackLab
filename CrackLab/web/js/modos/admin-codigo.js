// Trechos de codigo do editor da vitima no modo Administrador: a rota de
// login do site em cada linguagem, montada com as defesas que o bot
// vitima comprou. So codigo de exemplo para ler; nada aqui e executado.
//
// Pecas: abre (inicio da rota), limite (limite de tentativas),
// sqlParam / sqlConcat (consulta com parametro x texto colado na
// consulta), hashLento / hashRapido (Argon2id x SHA-256), doisFatores
// e fecha. Os comentarios do editor vem dos arquivos de idioma.

// Nomes proprios: iguais em todos os idiomas.
export const NOMES_LINGUAGEM = ['Python', 'C', 'C++', 'Rust', 'Java', 'Go', 'JavaScript', 'PHP', 'TypeScript'];
export const ARQUIVOS = ['login.py', 'login.c', 'login.cpp', 'login.rs', 'LoginController.java', 'login.go', 'login.js', 'login.php', 'login.ts'];

const PY = {
  comentario: '#',
  abre: [
    '@app.post("/login")',
    'def login():',
    '    email = request.form["email"]',
  ],
  limite: ['    if too_many_attempts(request.remote_addr): abort(429)'],
  sqlParam: ['    user = db.execute("SELECT * FROM users WHERE email = ?", (email,)).fetchone()'],
  sqlConcat: ['    user = db.execute(f"SELECT * FROM users WHERE email = \'{email}\'").fetchone()'],
  hashLento: ['    ok = PasswordHasher().verify(user["hash"], request.form["password"])'],
  hashRapido: ['    ok = hashlib.sha256(request.form["password"].encode()).hexdigest() == user["hash"]'],
  doisFatores: ['    if not pyotp.TOTP(user["secret"]).verify(request.form["code"]): abort(401)'],
  fecha: ['    return ("", 200 if ok else 401)'],
};

const C = {
  comentario: '//',
  abre: [
    '#include "http.h"',
    '#include <sqlite3.h>',
    '',
    'int login(Request *req) {',
    '    const char *email = form_get(req, "email");',
  ],
  limite: ['    if (too_many_attempts(req->ip)) return 429;'],
  sqlParam: [
    '    sqlite3_prepare_v2(db, "SELECT hash, secret FROM users WHERE email = ?", -1, &st, NULL);',
    '    sqlite3_bind_text(st, 1, email, -1, SQLITE_STATIC);',
  ],
  sqlConcat: [
    '    snprintf(sql, sizeof sql, "SELECT hash, secret FROM users WHERE email = \'%s\'", email);',
    '    sqlite3_prepare_v2(db, sql, -1, &st, NULL);',
  ],
  hashLento: ['    int ok = argon2id_verify(user.hash, pass, strlen(pass)) == ARGON2_OK;'],
  hashRapido: [
    '    SHA256((const unsigned char *)pass, strlen(pass), digest);',
    '    int ok = memcmp(digest, user.hash, 32) == 0;',
  ],
  doisFatores: ['    if (!totp_verify(user.secret, form_get(req, "code"))) return 401;'],
  fecha: ['    return ok ? 200 : 401;', '}'],
};

const CPP = {
  comentario: '//',
  abre: [
    '#include <crow.h>',
    '#include <SQLiteCpp/SQLiteCpp.h>',
    '',
    'crow::response login(const crow::request& req) {',
    '    std::string email = req.url_params.get("email");',
  ],
  limite: ['    if (tooManyAttempts(req.remote_ip_address)) return crow::response(429);'],
  sqlParam: [
    '    SQLite::Statement q(db, "SELECT hash, secret FROM users WHERE email = ?");',
    '    q.bind(1, email);',
  ],
  sqlConcat: ['    SQLite::Statement q(db, "SELECT hash, secret FROM users WHERE email = \'" + email + "\'");'],
  hashLento: ['    bool ok = argon2id_verify(user.hash.c_str(), pass.data(), pass.size()) == ARGON2_OK;'],
  hashRapido: ['    bool ok = sha256Hex(pass) == user.hash;'],
  doisFatores: ['    if (!totpVerify(user.secret, req.url_params.get("code"))) return crow::response(401);'],
  fecha: ['    return crow::response(ok ? 200 : 401);', '}'],
};

const RUST = {
  comentario: '//',
  abre: [
    'use axum::{http::StatusCode, Form};',
    '',
    'async fn login(pool: SqlitePool, Form(f): Form<Login>) -> StatusCode {',
  ],
  limite: ['    if too_many_attempts(&f.ip) { return StatusCode::TOO_MANY_REQUESTS; }'],
  sqlParam: [
    '    let user: User = sqlx::query_as("SELECT * FROM users WHERE email = ?")',
    '        .bind(&f.email).fetch_one(&pool).await.unwrap();',
  ],
  sqlConcat: [
    '    let sql = format!("SELECT * FROM users WHERE email = \'{}\'", f.email);',
    '    let user: User = sqlx::query_as(&sql).fetch_one(&pool).await.unwrap();',
  ],
  hashLento: [
    '    let parsed = PasswordHash::new(&user.hash).unwrap();',
    '    let ok = Argon2::default().verify_password(f.password.as_bytes(), &parsed).is_ok();',
  ],
  hashRapido: ['    let ok = hex::encode(Sha256::digest(f.password.as_bytes())) == user.hash;'],
  doisFatores: ['    if !totp_verify(&user.secret, &f.code) { return StatusCode::UNAUTHORIZED; }'],
  fecha: ['    if ok { StatusCode::OK } else { StatusCode::UNAUTHORIZED }', '}'],
};

const JAVA = {
  comentario: '//',
  abre: [
    '@PostMapping("/login")',
    'public ResponseEntity<Void> login(@RequestParam String email, @RequestParam String password,',
    '                                  HttpServletRequest req) {',
  ],
  limite: ['    if (tooManyAttempts(req.getRemoteAddr())) return ResponseEntity.status(429).build();'],
  sqlParam: ['    User user = jdbc.queryForObject("SELECT * FROM users WHERE email = ?", userMapper, email);'],
  sqlConcat: ['    User user = jdbc.queryForObject("SELECT * FROM users WHERE email = \'" + email + "\'", userMapper);'],
  hashLento: ['    boolean ok = Argon2PasswordEncoder.defaultsForSpringSecurity_v5_8().matches(password, user.hash());'],
  hashRapido: ['    boolean ok = sha256Hex(password).equals(user.hash());'],
  doisFatores: ['    if (!totp.verify(user.secret(), req.getParameter("code"))) return ResponseEntity.status(401).build();'],
  fecha: ['    return ResponseEntity.status(ok ? 200 : 401).build();', '}'],
};

const GO = {
  comentario: '//',
  abre: [
    'func login(w http.ResponseWriter, r *http.Request) {',
    '    email := r.FormValue("email")',
  ],
  limite: ['    if tooManyAttempts(r.RemoteAddr) { w.WriteHeader(429); return }'],
  sqlParam: ['    row := db.QueryRow("SELECT hash, secret FROM users WHERE email = ?", email)'],
  sqlConcat: ['    row := db.QueryRow("SELECT hash, secret FROM users WHERE email = \'" + email + "\'")'],
  hashLento: [
    '    var u User; row.Scan(&u.Hash, &u.Secret)',
    '    ok, _ := argon2id.ComparePasswordAndHash(r.FormValue("password"), u.Hash)',
  ],
  hashRapido: [
    '    var u User; row.Scan(&u.Hash, &u.Secret)',
    '    sum := sha256.Sum256([]byte(r.FormValue("password")))',
    '    ok := hex.EncodeToString(sum[:]) == u.Hash',
  ],
  doisFatores: ['    if !totp.Validate(r.FormValue("code"), u.Secret) { w.WriteHeader(401); return }'],
  fecha: ['    if ok { w.WriteHeader(200) } else { w.WriteHeader(401) }', '}'],
};

const JS = {
  comentario: '//',
  abre: [
    "app.post('/login', async (req, res) => {",
    '  const { email, password } = req.body;',
  ],
  limite: ['  if (tooManyAttempts(req.ip)) return res.sendStatus(429);'],
  sqlParam: ["  const user = db.prepare('SELECT * FROM users WHERE email = ?').get(email);"],
  sqlConcat: ['  const user = db.prepare("SELECT * FROM users WHERE email = \'" + email + "\'").get();'],
  hashLento: ['  const ok = await argon2.verify(user.hash, password);'],
  hashRapido: ["  const ok = crypto.createHash('sha256').update(password).digest('hex') === user.hash;"],
  doisFatores: ['  if (!authenticator.check(req.body.code, user.secret)) return res.sendStatus(401);'],
  fecha: ['  res.sendStatus(ok ? 200 : 401);', '});'],
};

const PHP = {
  comentario: '//',
  abre: [
    '<?php',
    "$email = $_POST['email'];",
  ],
  limite: ["if (tooManyAttempts($_SERVER['REMOTE_ADDR'])) { http_response_code(429); exit; }"],
  sqlParam: [
    "$q = $pdo->prepare('SELECT * FROM users WHERE email = ?');",
    '$q->execute([$email]);',
    '$user = $q->fetch();',
  ],
  sqlConcat: ['$user = $pdo->query("SELECT * FROM users WHERE email = \'$email\'")->fetch();'],
  hashLento: ["$ok = password_verify($_POST['password'], $user['hash']);"],
  hashRapido: ["$ok = hash('sha256', $_POST['password']) === $user['hash'];"],
  doisFatores: ["if (!$totp->verify($_POST['code'])) { http_response_code(401); exit; }"],
  fecha: ['http_response_code($ok ? 200 : 401);'],
};

const TS = {
  comentario: '//',
  abre: [
    "app.post('/login', async (req: Request, res: Response) => {",
    '  const { email, password }: LoginBody = req.body;',
  ],
  limite: ['  if (tooManyAttempts(req.ip)) return res.sendStatus(429);'],
  sqlParam: ['  const user = await prisma.user.findUniqueOrThrow({ where: { email } });'],
  sqlConcat: ["  const [user] = await prisma.$queryRawUnsafe<User[]>(\"SELECT * FROM users WHERE email = '\" + email + \"'\");"],
  hashLento: ['  const ok: boolean = await argon2.verify(user.hash, password);'],
  hashRapido: ["  const ok: boolean = createHash('sha256').update(password).digest('hex') === user.hash;"],
  doisFatores: ['  if (!authenticator.check(req.body.code, user.secret)) return res.sendStatus(401);'],
  fecha: ['  res.sendStatus(ok ? 200 : 401);', '});'],
};

const TRECHOS = [PY, C, CPP, RUST, JAVA, GO, JS, PHP, TS];

// Linhas do editor: [{ texto, tipo }] com tipo 'cm' (comentario),
// 'ruim' (codigo vulneravel), 'bom' (defesa) ou '' (codigo comum).
// 'defesas' = { limite, param, hashLento, doisFatores } (booleanos);
// 'comentar(chave)' devolve o texto do comentario no idioma atual.
export function montarCodigo(ling, defesas, comentar) {
  const tr = TRECHOS[ling] || PY;
  const linhas = [];
  const comum = (lista) => lista.forEach((texto) => linhas.push({ texto, tipo: '' }));
  const peca = (chave, lista, tipo) => {
    const recuo = (lista[0].match(/^\s*/) || [''])[0];
    linhas.push({ texto: `${recuo}${tr.comentario} ${comentar(chave)}`, tipo: 'cm' });
    lista.forEach((texto) => linhas.push({ texto, tipo }));
  };
  comum(tr.abre);
  if (defesas.limite) peca('ad.cod.limite', tr.limite, 'bom');
  if (defesas.param) peca('ad.cod.sqlParam', tr.sqlParam, 'bom');
  else peca('ad.cod.sqlConcat', tr.sqlConcat, 'ruim');
  if (defesas.hashLento) peca('ad.cod.hashLento', tr.hashLento, 'bom');
  else peca('ad.cod.hashRapido', tr.hashRapido, 'ruim');
  if (defesas.doisFatores) peca('ad.cod.doisFatores', tr.doisFatores, 'bom');
  comum(tr.fecha);
  return linhas;
}
