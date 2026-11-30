-- CicloRaro - modelo relacional da versao implementada (SQLite 3)
-- Categoria 1:N Material; Material 1:N Movimentacao; Material 1:0..1 Destinacao.
PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS categorias (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    nome TEXT NOT NULL UNIQUE
);

INSERT OR IGNORE INTO categorias (nome) VALUES
    ('Motor eletrico'),
    ('Ima industrial'),
    ('Equipamento eletronico'),
    ('Componente industrial'),
    ('Outro');

CREATE TABLE IF NOT EXISTS materiais (
    id TEXT PRIMARY KEY NOT NULL,
    categoria_id INTEGER NOT NULL REFERENCES categorias(id),
    descricao TEXT NOT NULL,
    massa_kg REAL NOT NULL CHECK(massa_kg >= 0),
    procedencia TEXT NOT NULL,
    data_recebimento TEXT NOT NULL,
    classificacao TEXT,
    situacao TEXT NOT NULL DEFAULT 'Recebido',
    criado_em TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS movimentacoes (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    material_id TEXT NOT NULL REFERENCES materiais(id),
    evento TEXT NOT NULL,
    detalhes TEXT NOT NULL,
    registrado_em TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS destinacoes (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    material_id TEXT NOT NULL UNIQUE REFERENCES materiais(id),
    destino TEXT NOT NULL,
    data_destinacao TEXT NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_materiais_categoria ON materiais(categoria_id);
CREATE INDEX IF NOT EXISTS idx_materiais_situacao ON materiais(situacao);
CREATE INDEX IF NOT EXISTS idx_movimentacoes_material ON movimentacoes(material_id);

-- Consultas demonstrativas para Modelagem de Banco de Dados:
-- SELECT m.id, c.nome AS categoria, m.descricao, m.massa_kg, m.situacao
-- FROM materiais m JOIN categorias c ON c.id=m.categoria_id;
-- SELECT c.nome AS categoria, COUNT(*) AS registros, SUM(m.massa_kg) AS massa_total
-- FROM materiais m JOIN categorias c ON c.id=m.categoria_id GROUP BY c.id, c.nome;
-- SELECT m.id, m.situacao, d.destino, d.data_destinacao
-- FROM materiais m LEFT JOIN destinacoes d ON d.material_id=m.id;
-- SELECT material_id, evento, detalhes, registrado_em
-- FROM movimentacoes ORDER BY id;
