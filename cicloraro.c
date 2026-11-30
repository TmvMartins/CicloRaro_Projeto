/*
 * CicloRaro - Prototipo academico de gestao de residuos eletroeletronicos
 * Linguagem C11 + SQLite3 + TCP/IP (Winsock no Windows, BSD sockets no Linux)
 * Equipe UNIP - PIM 2026
 *
 * IMPORTANTE: prototipo educacional com dados ficticios. O modo rede usa texto
 * simples, sem autenticacao ou TLS: usar apenas localhost/LAN isolada.
 */
#ifdef _WIN32
#define _WIN32_WINNT 0x0601
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "Ws2_32.lib")
typedef SOCKET socket_t;
#define SOCKET_INVALID INVALID_SOCKET
#define close_socket closesocket
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/time.h>
typedef int socket_t;
#define SOCKET_INVALID (-1)
#define close_socket close
#endif
#include <sqlite3.h>
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PORTA_PADRAO 5050
#define REQ_MAX 2048
#define RESP_MAX 65536
#define INPUT_MAX 256

static const char *CATEGORIAS[] = {
    "Motor eletrico", "Ima industrial", "Equipamento eletronico",
    "Componente industrial", "Outro"
};
static const char *CLASSIFICACOES[] = {
    "Potencial para terras raras", "Potencial para minerais criticos",
    "Reaproveitamento de componentes", "Reciclagem especializada"
};

static const char *DDL =
    "PRAGMA foreign_keys = ON;"
    "CREATE TABLE IF NOT EXISTS categorias ("
    "id INTEGER PRIMARY KEY AUTOINCREMENT,"
    "nome TEXT NOT NULL UNIQUE);"
    "INSERT OR IGNORE INTO categorias(nome) VALUES"
    "('Motor eletrico'),('Ima industrial'),('Equipamento eletronico'),"
    "('Componente industrial'),('Outro');"
    "CREATE TABLE IF NOT EXISTS materiais ("
    "id TEXT PRIMARY KEY NOT NULL,"
    "categoria_id INTEGER NOT NULL REFERENCES categorias(id),"
    "descricao TEXT NOT NULL,"
    "massa_kg REAL NOT NULL CHECK (massa_kg >= 0),"
    "procedencia TEXT NOT NULL, data_recebimento TEXT NOT NULL,"
    "classificacao TEXT, situacao TEXT NOT NULL DEFAULT 'Recebido',"
    "criado_em TEXT NOT NULL DEFAULT (datetime('now'))"
    ");"
    "CREATE TABLE IF NOT EXISTS destinacoes ("
    "id INTEGER PRIMARY KEY AUTOINCREMENT,"
    "material_id TEXT NOT NULL UNIQUE REFERENCES materiais(id),"
    "destino TEXT NOT NULL, data_destinacao TEXT NOT NULL"
    ");"
    "CREATE TABLE IF NOT EXISTS movimentacoes ("
    "id INTEGER PRIMARY KEY AUTOINCREMENT,"
    "material_id TEXT NOT NULL REFERENCES materiais(id),"
    "evento TEXT NOT NULL, detalhes TEXT NOT NULL,"
    "registrado_em TEXT NOT NULL DEFAULT (datetime('now'))"
    ");"
    "CREATE INDEX IF NOT EXISTS idx_materiais_categoria ON materiais(categoria_id);"
    "CREATE INDEX IF NOT EXISTS idx_materiais_situacao ON materiais(situacao);"
    "CREATE INDEX IF NOT EXISTS idx_movimentacoes_material ON movimentacoes(material_id);";

typedef struct { char *data; size_t len, capacity; } Resposta;

static void acrescentar(Resposta *r, const char *fmt, ...) {
    if (!r || r->len >= r->capacity - 1) return;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(r->data + r->len, r->capacity - r->len, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if ((size_t)n >= r->capacity - r->len) {
        r->len = r->capacity - 1;
        r->data[r->len] = '\0';
    } else r->len += (size_t)n;
}

static int campo_valido(const char *s, size_t max) {
    if (!s || !*s || strlen(s) > max) return 0;
    int tem_texto = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
        if (*p == '|' || *p == '\r' || *p == '\n' || *p < 32) return 0;
        if (!isspace(*p)) tem_texto = 1;
    }
    return tem_texto;
}
static int na_lista(const char *valor, const char *const *opcoes, size_t total) {
    for (size_t i = 0; i < total; ++i)
        if (strcmp(valor, opcoes[i]) == 0) return 1;
    return 0;
}
#define CONTAGEM(a) (sizeof(a)/sizeof((a)[0]))

static int data_valida(const char *s) {
    if (!s || strlen(s) != 10 || s[4] != '-' || s[7] != '-') return 0;
    for (int i = 0; i < 10; ++i)
        if (i != 4 && i != 7 && !isdigit((unsigned char)s[i])) return 0;
    int a = (s[0]-'0')*1000+(s[1]-'0')*100+(s[2]-'0')*10+s[3]-'0';
    int m = (s[5]-'0')*10+s[6]-'0', d = (s[8]-'0')*10+s[9]-'0';
    if (a < 2000 || a > 2100 || m < 1 || m > 12) return 0;
    int dias[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (m == 2 && (a%400==0 || (a%4==0 && a%100!=0))) dias[1] = 29;
    return d >= 1 && d <= dias[m-1];
}
static int massa_valida(const char *s, double *destino) {
    if (!s || !*s) return 0;
    char *fim = NULL;
    errno = 0;
    double x = strtod(s, &fim);
    if (errno || fim == s || *fim || !isfinite(x) || x < 0 || x > 1000000000.0) return 0;
    *destino = x;
    return 1;
}
static int exec_sql(sqlite3 *db, const char *sql) {
    return sqlite3_exec(db, sql, NULL, NULL, NULL) == SQLITE_OK;
}
static int preparar(sqlite3 *db, sqlite3_stmt **st, const char *sql) {
    return sqlite3_prepare_v2(db, sql, -1, st, NULL) == SQLITE_OK;
}
static void bind_texto(sqlite3_stmt *st, int coluna, const char *valor) {
    sqlite3_bind_text(st, coluna, valor, -1, SQLITE_TRANSIENT);
}
static const char *coluna(sqlite3_stmt *st, int i) {
    const unsigned char *v = sqlite3_column_text(st, i);
    return v ? (const char *)v : "-";
}
static int existe_material(sqlite3 *db, const char *id) {
    sqlite3_stmt *st = NULL;
    if (!preparar(db, &st, "SELECT 1 FROM materiais WHERE id=?")) return 0;
    bind_texto(st, 1, id);
    int existe = sqlite3_step(st) == SQLITE_ROW;
    sqlite3_finalize(st);
    return existe;
}
static int registrar_evento(sqlite3 *db, const char *id,
                            const char *evento, const char *detalhe) {
    sqlite3_stmt *st = NULL;
    if (!preparar(db, &st,
        "INSERT INTO movimentacoes(material_id,evento,detalhes) VALUES (?,?,?)")) return 0;
    bind_texto(st, 1, id); bind_texto(st, 2, evento); bind_texto(st, 3, detalhe);
    int ok = sqlite3_step(st) == SQLITE_DONE;
    sqlite3_finalize(st);
    return ok;
}

static void cadastrar(sqlite3 *db, char **p, int n, Resposta *r) {
    if (n != 7 || !campo_valido(p[1], 30) ||
        !na_lista(p[2], CATEGORIAS, CONTAGEM(CATEGORIAS)) ||
        !campo_valido(p[3], 150) || !campo_valido(p[5], 120) ||
        !data_valida(p[6])) {
        acrescentar(r, "ERRO: Dados do cadastro invalidos ou incompletos.\n"); return;
    }
    double massa;
    if (!massa_valida(p[4], &massa)) {
        acrescentar(r, "ERRO: Massa deve ser numero nao negativo (use ponto decimal).\n"); return;
    }
    if (existe_material(db, p[1])) {
        acrescentar(r, "ERRO: Identificador ja cadastrado.\n"); return;
    }
    sqlite3_stmt *st = NULL;
    if (!exec_sql(db, "BEGIN IMMEDIATE")) {
        acrescentar(r, "ERRO: Banco ocupado.\n"); return;
    }
    int ok = preparar(db, &st,
        "INSERT INTO materiais(id,categoria_id,descricao,massa_kg,procedencia,data_recebimento)"
        " SELECT ?,id,?,?,?,? FROM categorias WHERE nome=?");
    if (ok) {
        bind_texto(st,1,p[1]); bind_texto(st,2,p[3]);
        sqlite3_bind_double(st,3,massa); bind_texto(st,4,p[5]);
        bind_texto(st,5,p[6]); bind_texto(st,6,p[2]);
        ok = sqlite3_step(st) == SQLITE_DONE;
    }
    sqlite3_finalize(st);
    if (ok) ok=registrar_evento(db, p[1], "Cadastro", "Material recebido e registrado");
    if (ok && exec_sql(db,"COMMIT"))
        acrescentar(r, "OK: Material %s cadastrado com sucesso.\n", p[1]);
    else {
        exec_sql(db,"ROLLBACK");
        acrescentar(r,"ERRO: Nao foi possivel salvar o material.\n");
    }
}
static void listar(sqlite3 *db, Resposta *r) {
    sqlite3_stmt *st = NULL;
    if (!preparar(db,&st,"SELECT m.id,c.nome,m.massa_kg,m.situacao "
        "FROM materiais m JOIN categorias c ON c.id=m.categoria_id ORDER BY m.id")) {
        acrescentar(r,"ERRO: Falha na consulta.\n"); return;
    }
    acrescentar(r,"%-17s | %-26s | %-12s | %s\n", "ID", "CATEGORIA", "MASSA (kg)", "SITUACAO");
    acrescentar(r,"-------------------------------------------------------------------------------\n");
    int total=0;
    while (sqlite3_step(st)==SQLITE_ROW) {
        acrescentar(r,"%-17.17s | %-26.26s | %12.3f | %s\n",
                  coluna(st,0), coluna(st,1),sqlite3_column_double(st,2),coluna(st,3));
        ++total;
    }
    sqlite3_finalize(st);
    acrescentar(r,"Total: %d material(is).\n",total);
}
static void buscar(sqlite3 *db, const char *id, Resposta *r) {
    if (!campo_valido(id,30)) { acrescentar(r,"ERRO: ID invalido.\n"); return; }
    sqlite3_stmt *st=NULL;
    if (!preparar(db,&st,
        "SELECT m.id,c.nome,m.descricao,m.massa_kg,m.procedencia,"
        "m.data_recebimento,m.classificacao,m.situacao,d.destino,d.data_destinacao "
        "FROM materiais m JOIN categorias c ON c.id=m.categoria_id "
        "LEFT JOIN destinacoes d ON d.material_id=m.id WHERE m.id=?")) {
        acrescentar(r,"ERRO: Consulta indisponivel.\n"); return;
    }
    bind_texto(st,1,id);
    if (sqlite3_step(st)==SQLITE_ROW) {
        acrescentar(r,"ID: %s\nCategoria: %s\nDescricao: %s\nMassa: %.3f kg\n"
            "Procedencia declarada: %s\nData recebimento: %s\nClassificacao: %s\n"
            "Situacao: %s\nDestino: %s\nData encaminhamento: %s\n",
            coluna(st,0),coluna(st,1),coluna(st,2),sqlite3_column_double(st,3),
            coluna(st,4),coluna(st,5),coluna(st,6),coluna(st,7),coluna(st,8),coluna(st,9));
    } else acrescentar(r,"ERRO: Material nao encontrado.\n");
    sqlite3_finalize(st);
}
static void classificar(sqlite3 *db, char **p, int n, Resposta *r) {
    if (n!=3 || !campo_valido(p[1],30) ||
        !na_lista(p[2],CLASSIFICACOES,CONTAGEM(CLASSIFICACOES))) {
        acrescentar(r,"ERRO: Classificacao invalida.\n"); return;
    }
    sqlite3_stmt *st=NULL;
    if (!preparar(db,&st,"SELECT situacao FROM materiais WHERE id=?")) {
        acrescentar(r,"ERRO: Consulta falhou.\n"); return;
    }
    bind_texto(st,1,p[1]);
    int res=sqlite3_step(st);
    int encaminhado=res==SQLITE_ROW && strcmp(coluna(st,0),"Encaminhado")==0;
    sqlite3_finalize(st);
    if (res!=SQLITE_ROW) { acrescentar(r,"ERRO: Material nao encontrado.\n"); return; }
    if (encaminhado) { acrescentar(r,"ERRO: Material ja encaminhado.\n"); return; }
    if (!exec_sql(db,"BEGIN IMMEDIATE")) { acrescentar(r,"ERRO: Banco ocupado.\n"); return; }
    int ok=preparar(db,&st,
        "UPDATE materiais SET classificacao=?,situacao='Classificado' WHERE id=? AND situacao!='Encaminhado'");
    if (ok) { bind_texto(st,1,p[2]); bind_texto(st,2,p[1]);
        ok=sqlite3_step(st)==SQLITE_DONE && sqlite3_changes(db)==1; }
    sqlite3_finalize(st);
    if (ok) ok=registrar_evento(db,p[1],"Classificacao",p[2]);
    if (ok && exec_sql(db,"COMMIT")) acrescentar(r,"OK: Material classificado.\n");
    else { exec_sql(db,"ROLLBACK"); acrescentar(r,"ERRO: Nao foi possivel classificar.\n"); }
}
static void mudar_situacao(sqlite3 *db,char **p,int n,Resposta *r) {
    if (n!=3 || !campo_valido(p[1],30) ||
       (strcmp(p[2],"Em triagem")!=0 && strcmp(p[2],"Aguardando destinacao")!=0)) {
        acrescentar(r,"ERRO: Situacao invalida.\n"); return;
    }
    sqlite3_stmt *st=NULL;
    if (!preparar(db,&st,"SELECT situacao,classificacao FROM materiais WHERE id=?")) {
        acrescentar(r,"ERRO: Consulta falhou.\n"); return;
    }
    bind_texto(st,1,p[1]); int res=sqlite3_step(st);
    int encaminhado=res==SQLITE_ROW && strcmp(coluna(st,0),"Encaminhado")==0;
    int sem_classe=res==SQLITE_ROW && sqlite3_column_type(st,1)==SQLITE_NULL;
    sqlite3_finalize(st);
    if (res!=SQLITE_ROW) { acrescentar(r,"ERRO: Material nao encontrado.\n"); return; }
    if (encaminhado) { acrescentar(r,"ERRO: Material ja encaminhado.\n"); return; }
    if (strcmp(p[2],"Aguardando destinacao")==0 && sem_classe) {
        acrescentar(r,"ERRO: Classifique o material antes dessa etapa.\n"); return;
    }
    if (!exec_sql(db,"BEGIN IMMEDIATE")) { acrescentar(r,"ERRO: Banco ocupado.\n"); return; }
    int ok=preparar(db,&st,"UPDATE materiais SET situacao=? WHERE id=? AND situacao!='Encaminhado'");
    if (ok) { bind_texto(st,1,p[2]); bind_texto(st,2,p[1]);
        ok=sqlite3_step(st)==SQLITE_DONE && sqlite3_changes(db)==1; }
    sqlite3_finalize(st);
    if (ok) ok=registrar_evento(db,p[1],"Situacao",p[2]);
    if (ok && exec_sql(db,"COMMIT")) acrescentar(r,"OK: Situacao atualizada.\n");
    else { exec_sql(db,"ROLLBACK"); acrescentar(r,"ERRO: Nao foi possivel atualizar.\n"); }
}
static void destinar(sqlite3 *db,char **p,int n,Resposta *r) {
    if (n!=4 || !campo_valido(p[1],30) || !campo_valido(p[2],120) || !data_valida(p[3])) {
        acrescentar(r,"ERRO: Destino/data invalidos.\n"); return;
    }
    sqlite3_stmt *st=NULL;
    if (!preparar(db,&st,"SELECT classificacao,situacao,data_recebimento FROM materiais WHERE id=?")) {
        acrescentar(r,"ERRO: Consulta falhou.\n"); return;
    }
    bind_texto(st,1,p[1]); int res=sqlite3_step(st);
    int sem_classe=res==SQLITE_ROW && sqlite3_column_type(st,0)==SQLITE_NULL;
    int encaminhado=res==SQLITE_ROW && strcmp(coluna(st,1),"Encaminhado")==0;
    int data_anterior=res==SQLITE_ROW && strcmp(p[3],coluna(st,2))<0;
    sqlite3_finalize(st);
    if (res!=SQLITE_ROW) { acrescentar(r,"ERRO: Material nao encontrado.\n"); return; }
    if (sem_classe) { acrescentar(r,"ERRO: Classifique antes de encaminhar.\n"); return; }
    if (encaminhado) { acrescentar(r,"ERRO: Material ja encaminhado.\n"); return; }
    if (data_anterior) { acrescentar(r,"ERRO: Data do encaminhamento anterior ao recebimento.\n"); return; }
    if (!exec_sql(db,"BEGIN IMMEDIATE")) { acrescentar(r,"ERRO: Banco ocupado.\n"); return; }
    int ok=preparar(db,&st,
        "INSERT INTO destinacoes(material_id,destino,data_destinacao) VALUES(?,?,?)");
    if (ok) { bind_texto(st,1,p[1]); bind_texto(st,2,p[2]); bind_texto(st,3,p[3]);
        ok=sqlite3_step(st)==SQLITE_DONE; }
    sqlite3_finalize(st);
    if (ok) {
        ok=preparar(db,&st,"UPDATE materiais SET situacao='Encaminhado' WHERE id=?");
        if (ok) { bind_texto(st,1,p[1]); ok=sqlite3_step(st)==SQLITE_DONE; }
        sqlite3_finalize(st);
    }
    if (ok) ok=registrar_evento(db,p[1],"Encaminhamento",p[2]);
    if (ok && exec_sql(db,"COMMIT")) acrescentar(r,"OK: Encaminhamento registrado.\n");
    else { exec_sql(db,"ROLLBACK"); acrescentar(r,"ERRO: Nao foi possivel encaminhar.\n"); }
}
static void relatorio(sqlite3 *db,const char *tipo,Resposta *r) {
    const char *col;
    if (strcmp(tipo,"CATEGORIA")==0) col="c.nome";
    else if (strcmp(tipo,"SITUACAO")==0) col="situacao";
    else { acrescentar(r,"ERRO: Relatorio invalido.\n"); return; }
    char sql[512];
    snprintf(sql,sizeof sql,
        "SELECT %s,COUNT(*),COALESCE(SUM(m.massa_kg),0) FROM materiais m "
        "%s GROUP BY %s ORDER BY %s",col,
        strcmp(tipo,"CATEGORIA")==0 ? "JOIN categorias c ON c.id=m.categoria_id" : "",
        col,col);
    sqlite3_stmt *st=NULL;
    if (!preparar(db,&st,sql)) { acrescentar(r,"ERRO: Relatorio indisponivel.\n"); return; }
    acrescentar(r,"RELATORIO POR %s\n%-30s | %10s | %14s\n",
        tipo,tipo,"REGISTROS","MASSA (kg)");
    acrescentar(r,"-----------------------------------------------------------------\n");
    int qtd=0,registros=0; double massa=0;
    while (sqlite3_step(st)==SQLITE_ROW) {
        int n=sqlite3_column_int(st,1); double m=sqlite3_column_double(st,2);
        acrescentar(r,"%-30.30s | %10d | %14.3f\n",coluna(st,0),n,m);
        qtd++; registros+=n; massa+=m;
    }
    sqlite3_finalize(st);
    acrescentar(r,"-----------------------------------------------------------------\n"
                  "Grupos: %d | Materiais: %d | Massa total: %.3f kg\n",qtd,registros,massa);
}
static void historico(sqlite3 *db,const char *id,Resposta *r) {
    if (!campo_valido(id,30)) { acrescentar(r,"ERRO: ID invalido.\n"); return; }
    if (!existe_material(db,id)) { acrescentar(r,"ERRO: Material nao encontrado.\n"); return; }
    sqlite3_stmt *st=NULL;
    if (!preparar(db,&st,
        "SELECT registrado_em,evento,detalhes FROM movimentacoes WHERE material_id=? ORDER BY id")) {
        acrescentar(r,"ERRO: Historico indisponivel.\n"); return;
    }
    bind_texto(st,1,id);
    acrescentar(r,"HISTORICO DO MATERIAL %s\n",id);
    while (sqlite3_step(st)==SQLITE_ROW)
        acrescentar(r,"%s | %s | %s\n",coluna(st,0),coluna(st,1),coluna(st,2));
    sqlite3_finalize(st);
}

static void executar_pedido(sqlite3 *db, const char *pedido, Resposta *r) {
    char tmp[REQ_MAX+1];
    if (!pedido || strlen(pedido)>REQ_MAX || strlen(pedido)==0) {
        acrescentar(r,"ERRO: Pedido vazio ou muito longo.\n"); return;
    }
    snprintf(tmp,sizeof tmp,"%s",pedido);
    char *partes[8]; int n=0;
    partes[n++]=tmp;
    size_t len = strlen(tmp);
    for (size_t i=0; i<len; ++i) if (tmp[i]=='|') {
        if (n>=8) { acrescentar(r,"ERRO: Excesso de campos.\n"); return; }
        tmp[i]='\0'; partes[n++]=tmp+i+1;
    }
    if (strcmp(partes[0],"CAD")==0) cadastrar(db,partes,n,r);
    else if (strcmp(partes[0],"LIST")==0 && n==1) listar(db,r);
    else if (strcmp(partes[0],"BUSCAR")==0 && n==2) buscar(db,partes[1],r);
    else if (strcmp(partes[0],"CLASS")==0) classificar(db,partes,n,r);
    else if (strcmp(partes[0],"STATUS")==0) mudar_situacao(db,partes,n,r);
    else if (strcmp(partes[0],"DEST")==0) destinar(db,partes,n,r);
    else if (strcmp(partes[0],"REL")==0 && n==2) relatorio(db,partes[1],r);
    else if (strcmp(partes[0],"HIST")==0 && n==2) historico(db,partes[1],r);
    else acrescentar(r,"ERRO: Comando desconhecido ou malformado.\n");
}
static sqlite3 *abrir_banco(const char *caminho) {
    sqlite3 *db=NULL;
    if (sqlite3_open(caminho,&db)!=SQLITE_OK) {
        fprintf(stderr,"Erro ao abrir banco: %s\n",db?sqlite3_errmsg(db):"erro");
        sqlite3_close(db); return NULL;
    }
    sqlite3_busy_timeout(db,5000);
    if (!exec_sql(db,DDL)) {
        fprintf(stderr,"Erro ao criar tabelas: %s\n",sqlite3_errmsg(db));
        sqlite3_close(db); return NULL;
    }
    return db;
}
static int inicializar_rede(void) {
#ifdef _WIN32
    WSADATA wsa;
    return WSAStartup(MAKEWORD(2,2),&wsa)==0;
#else
    return 1;
#endif
}
static void encerrar_rede(void) {
#ifdef _WIN32
    WSACleanup();
#endif
}
static int enviar_tudo(socket_t s,const char *msg,size_t tamanho) {
    size_t offset=0;
    while (offset<tamanho) {
        int parte=(int)((tamanho-offset)>4096?4096:(tamanho-offset));
        int n=send(s,msg+offset,parte,0);
        if (n<=0) return 0;
        offset+=(size_t)n;
    }
    return 1;
}
static int receber_pedido(socket_t s,char *destino,size_t capacidade) {
    size_t n=0;
    while (n+1<capacidade) {
        char ch;
        int x=recv(s,&ch,1,0);
        if (x<=0) return 0;
        if (ch=='\n') { destino[n]='\0'; return 1; }
        if (ch=='\r') continue;
        destino[n++]=ch;
    }
    return 0;
}
static int servidor(const char *ip,int porta,const char *arquivo) {
    sqlite3 *db=abrir_banco(arquivo);
    if (!db) return 1;
    if (!inicializar_rede()) { fprintf(stderr,"Erro na rede.\n");sqlite3_close(db);return 1; }
    socket_t socket_servidor=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if (socket_servidor==SOCKET_INVALID) { fprintf(stderr,"Erro no socket.\n");sqlite3_close(db);encerrar_rede();return 1; }
    int sim=1;
    setsockopt(socket_servidor,SOL_SOCKET,SO_REUSEADDR,(const char*)&sim,sizeof sim);
    struct sockaddr_in addr;
    memset(&addr,0,sizeof addr);
    addr.sin_family=AF_INET; addr.sin_port=htons((unsigned short)porta);
    if (inet_pton(AF_INET,ip,&addr.sin_addr)!=1 ||
        bind(socket_servidor,(struct sockaddr*)&addr,sizeof addr)!=0 ||
        listen(socket_servidor,8)!=0) {
        fprintf(stderr,"Erro ao abrir porta %d em %s.\n",porta,ip);
        close_socket(socket_servidor); sqlite3_close(db); encerrar_rede(); return 1;
    }
    printf("CicloRaro servidor em %s:%d | Banco: %s\n",ip,porta,arquivo);
    puts("Pressione Ctrl+C para encerrar. Use apenas rede de laboratorio.");
    fflush(stdout);
    for (;;) {
        socket_t cli=accept(socket_servidor,NULL,NULL);
        if (cli==SOCKET_INVALID) continue;
#ifdef _WIN32
        DWORD timeout=5000;
        setsockopt(cli,SOL_SOCKET,SO_RCVTIMEO,(const char*)&timeout,sizeof timeout);
        setsockopt(cli,SOL_SOCKET,SO_SNDTIMEO,(const char*)&timeout,sizeof timeout);
#else
        struct timeval timeout={5,0};
        setsockopt(cli,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout);
        setsockopt(cli,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof timeout);
#endif
        char pedido[REQ_MAX+1];
        char *buffer=(char *)malloc(RESP_MAX);
        if (buffer) {
            Resposta r={buffer,0,RESP_MAX}; buffer[0]='\0';
            if (receber_pedido(cli,pedido,sizeof pedido)) executar_pedido(db,pedido,&r);
            else acrescentar(&r,"ERRO: Requisicao incompleta.\n");
            enviar_tudo(cli,r.data,r.len);
            free(buffer);
        }
        close_socket(cli);
    }
    /* Codigo abaixo e inacessivel na execucao normal (Ctrl+C encerra processo). */
    close_socket(socket_servidor);sqlite3_close(db);encerrar_rede();
    return 0;
}
static void mostrar_menu(void) {
    puts("\n========== CICLORARO - GESTAO DE MATERIAIS ==========");
    puts(" 1 - Cadastrar recebimento     [RF01]");
    puts(" 2 - Listar materiais          [RF02]");
    puts(" 3 - Consultar material        [RF02]");
    puts(" 4 - Classificar material      [RF03]");
    puts(" 5 - Atualizar situacao        [RF03]");
    puts(" 6 - Registrar encaminhamento  [RF04]");
    puts(" 7 - Relatorio por categoria   [RF05]");
    puts(" 8 - Relatorio por situacao    [RF05]");
    puts(" 9 - Historico do material");
    puts(" 0 - Sair");
}
static int ler(const char *pergunta,char *buffer,size_t tamanho) {
    printf("%s",pergunta);fflush(stdout);
    if (!fgets(buffer,(int)tamanho,stdin)) return 0;
    size_t n=strlen(buffer);
    if (n && buffer[n-1]=='\n') buffer[n-1]='\0';
    else if (n && !feof(stdin)) {
        int ch; while ((ch=getchar())!='\n' && ch!=EOF) {}
        puts("Entrada longa demais. Tente novamente."); return -1;
    }
    n=strlen(buffer);if(n && buffer[n-1]=='\r') buffer[n-1]='\0';
    return 1;
}
static int pedir(const char *titulo,char *s,size_t cap) {
    int ret=ler(titulo,s,cap);
    return ret==1;
}
static int escolher(const char *titulo,const char *const *itens,size_t n,
                    char *destino,size_t capacidade) {
    char op[INPUT_MAX];
    printf("%s\n",titulo);
    for(size_t i=0;i<n;i++) printf(" %zu - %s\n",i+1,itens[i]);
    if (!pedir("Escolha: ",op,sizeof op)) return 0;
    char *end=NULL; long v=strtol(op,&end,10);
    if (end==op || *end || v<1 || (size_t)v>n) {
        puts("Opcao invalida."); return 0;
    }
    snprintf(destino,capacidade,"%s",itens[v-1]);return 1;
}
static int montar_pedido(int opcao,char *pedido,size_t tam) {
    char id[INPUT_MAX]="",cat[INPUT_MAX]="",descricao[INPUT_MAX]="";
    char massa[INPUT_MAX]="",origem[INPUT_MAX]="",data[INPUT_MAX]="";
    char valor[INPUT_MAX]="";
    if (opcao==2) { snprintf(pedido,tam,"LIST");return 1; }
    if (opcao==7 || opcao==8) {
        snprintf(pedido,tam,"REL|%s",opcao==7?"CATEGORIA":"SITUACAO");return 1;
    }
    if (opcao<1 || opcao>9) return 0;
    if (!pedir("Identificador do material: ",id,sizeof id)) return 0;
    if (opcao==3 || opcao==9) {
        snprintf(pedido,tam,"%s|%s",opcao==3?"BUSCAR":"HIST",id);return 1;
    }
    if (opcao==1) {
        if (!escolher("Categoria:",CATEGORIAS,CONTAGEM(CATEGORIAS),cat,sizeof cat) ||
            !pedir("Descricao: ",descricao,sizeof descricao) ||
            !pedir("Massa em kg (ex: 2.50): ",massa,sizeof massa) ||
            !pedir("Procedencia declarada: ",origem,sizeof origem) ||
            !pedir("Data de recebimento (AAAA-MM-DD): ",data,sizeof data)) return 0;
        snprintf(pedido,tam,"CAD|%s|%s|%s|%s|%s|%s",id,cat,descricao,massa,origem,data);
        return 1;
    }
    if (opcao==4) {
        if (!escolher("Classificacao:",CLASSIFICACOES,CONTAGEM(CLASSIFICACOES),valor,sizeof valor)) return 0;
        snprintf(pedido,tam,"CLASS|%s|%s",id,valor);return 1;
    }
    if (opcao==5) {
        const char *opcoes[]={"Em triagem","Aguardando destinacao"};
        if (!escolher("Nova situacao:",opcoes,CONTAGEM(opcoes),valor,sizeof valor)) return 0;
        snprintf(pedido,tam,"STATUS|%s|%s",id,valor);return 1;
    }
    if (opcao==6) {
        if (!pedir("Unidade/destino de encaminhamento: ",valor,sizeof valor) ||
            !pedir("Data de encaminhamento (AAAA-MM-DD): ",data,sizeof data)) return 0;
        snprintf(pedido,tam,"DEST|%s|%s|%s",id,valor,data);return 1;
    }
    return 0;
}
static int enviar_pedido_remoto(const char *ip,int porta,const char *pedido,Resposta *r) {
    socket_t s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if (s==SOCKET_INVALID) {acrescentar(r,"ERRO: Socket indisponivel.\n");return 0;}
    struct sockaddr_in addr;memset(&addr,0,sizeof addr);
    addr.sin_family=AF_INET;addr.sin_port=htons((unsigned short)porta);
    if(inet_pton(AF_INET,ip,&addr.sin_addr)!=1 ||
       connect(s,(struct sockaddr*)&addr,sizeof addr)!=0) {
        acrescentar(r,"ERRO: Nao foi possivel conectar a %s:%d.\n",ip,porta);
        close_socket(s);return 0;
    }
    if (!enviar_tudo(s,pedido,strlen(pedido)) || !enviar_tudo(s,"\n",1)) {
        acrescentar(r,"ERRO: Falha ao enviar.\n");close_socket(s);return 0;
    }
    char peda[2048];int n;
    while ((n=recv(s,peda,sizeof peda,0))>0) {
        if (r->capacity-r->len <= (size_t)n+1) {
            acrescentar(r,"\n[Resposta excedeu limite de exibicao]\n");break;
        }
        memcpy(r->data+r->len,peda,(size_t)n);
        r->len+=(size_t)n;r->data[r->len]='\0';
    }
    close_socket(s);return 1;
}
static int cliente(sqlite3 *local,const char *ip,int porta) {
    if (!local && !inicializar_rede()) {puts("ERRO: Rede indisponivel.");return 1;}
    for (;;) {
        mostrar_menu();
        char entrada[64];
        int e=ler("Opcao: ",entrada,sizeof entrada);
        if(e==0)break;
        if(e<0)continue;
        char *end;long op=strtol(entrada,&end,10);
        if(end==entrada || *end || op<0 || op>9) {puts("Opcao invalida.");continue;}
        if(op==0)break;
        char pedido[REQ_MAX+1];
        if(!montar_pedido((int)op,pedido,sizeof pedido)) {puts("Operacao cancelada/invalida.");continue;}
        char *buf=(char*)malloc(RESP_MAX);
        if(!buf) {puts("ERRO: Memoria insuficiente.");break;}
        Resposta r={buf,0,RESP_MAX};buf[0]='\0';
        if(local) executar_pedido(local,pedido,&r);
        else enviar_pedido_remoto(ip,porta,pedido,&r);
        printf("\n%s",r.data);
        free(buf);
    }
    if(!local)encerrar_rede();
    return 0;
}
static int porta_valida(const char *s) {
    char *end;long p=strtol(s,&end,10);
    if(end==s || *end || p<1024 || p>65535) return -1;
    return (int)p;
}
int main(int argc,char **argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    if(argc<2) {
        puts("Uso:\n  cicloraro local [banco.db]\n"
             "  cicloraro servidor [porta] [banco.db] [IP_de_escuta]\n"
             "  cicloraro cliente [IP_do_servidor] [porta]\n\n"
             "Exemplo: cicloraro local\n"
             "Exemplo: cicloraro servidor 5050 cicloraro.db 127.0.0.1\n"
             "Exemplo: cicloraro cliente 127.0.0.1 5050");
        return 0;
    }
    if(strcmp(argv[1],"local")==0) {
        sqlite3 *db=abrir_banco(argc>2?argv[2]:"cicloraro.db");
        if(!db)return 1;
        puts("Modo LOCAL - SQLite salvo em disco. Sem uso de rede.");
        int res=cliente(db,NULL,0);sqlite3_close(db);return res;
    }
    if(strcmp(argv[1],"servidor")==0) {
        int porta=argc>2?porta_valida(argv[2]):PORTA_PADRAO;
        if(porta<0) {puts("Porta invalida (1024-65535).");return 1;}
        return servidor(argc>4?argv[4]:"127.0.0.1",porta,
                        argc>3?argv[3]:"cicloraro.db");
    }
    if(strcmp(argv[1],"cliente")==0) {
        int porta=argc>3?porta_valida(argv[3]):PORTA_PADRAO;
        if(porta<0) {puts("Porta invalida (1024-65535).");return 1;}
        return cliente(NULL,argc>2?argv[2]:"127.0.0.1",porta);
    }
    puts("Modo desconhecido. Execute sem argumentos para ver a ajuda.");
    return 1;
}
