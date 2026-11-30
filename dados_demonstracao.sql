-- Dados ficticios para demonstracao do CicloRaro.
-- Execute depois do schema.sql, se quiser recriar a base de apresentacao.

BEGIN TRANSACTION;

INSERT OR REPLACE INTO materiais
    (id, categoria_id, descricao, massa_kg, procedencia, data_recebimento,
     classificacao, situacao, criado_em)
SELECT
    'CR-001', (SELECT id FROM categorias WHERE nome='Motor eletrico'), 'Motor usado com ima permanente', 12.5,
     'Empresa parceira ficticia', '2026-11-04',
     'Potencial para terras raras', 'Encaminhado', '2026-11-04 09:00:00'
UNION ALL SELECT
    'CR-002', (SELECT id FROM categorias WHERE nome='Ima industrial'), 'Ima industrial retirado de equipamento', 3.5,
     'Fornecedor ficticio B', '2026-11-04',
     'Potencial para minerais criticos', 'Aguardando destinacao', '2026-11-04 11:00:00'
UNION ALL SELECT
    'CR-003', (SELECT id FROM categorias WHERE nome='Equipamento eletronico'), 'Placa de controle para triagem', 1.8,
     'Laboratorio academico ficticio', '2026-11-03',
     NULL, 'Em triagem', '2026-11-03 15:00:00'
UNION ALL SELECT
    'CR-004', (SELECT id FROM categorias WHERE nome='Componente industrial'), 'Componente separado para reaproveitamento', 6.2,
     'Empresa ficticia C', '2026-11-02',
     'Reaproveitamento de componentes', 'Classificado', '2026-11-02 09:00:00'
UNION ALL SELECT
    'CR-005', (SELECT id FROM categorias WHERE nome='Outro'), 'Fonte de alimentacao para avaliacao', 2.4,
     'Ponto de coleta ficticio', '2026-11-01',
     NULL, 'Recebido', '2026-11-01 13:00:00'
UNION ALL SELECT
    'CR-006', (SELECT id FROM categorias WHERE nome='Motor eletrico'), 'Rotor separado para reciclagem especializada', 14.6,
     'Industria parceira ficticia', '2026-10-30',
     'Reciclagem especializada', 'Encaminhado', '2026-10-30 08:00:00';

INSERT OR REPLACE INTO destinacoes
    (material_id, destino, data_destinacao)
VALUES
    ('CR-001', 'Unidade especializada ficticia', '2026-11-05'),
    ('CR-006', 'Centro de triagem parceiro ficticio', '2026-11-01');

DELETE FROM movimentacoes
WHERE material_id IN ('CR-001', 'CR-002', 'CR-003', 'CR-004', 'CR-005', 'CR-006');

INSERT INTO movimentacoes (material_id, evento, detalhes, registrado_em) VALUES
    ('CR-001', 'Cadastro', 'Material recebido e registrado', '2026-11-04 09:00:00'),
    ('CR-001', 'Situacao', 'Em triagem', '2026-11-04 09:15:00'),
    ('CR-001', 'Classificacao', 'Potencial para terras raras', '2026-11-04 10:00:00'),
    ('CR-001', 'Situacao', 'Aguardando destinacao', '2026-11-04 10:30:00'),
    ('CR-001', 'Encaminhamento', 'Unidade especializada ficticia', '2026-11-05 14:00:00'),
    ('CR-002', 'Cadastro', 'Material recebido e registrado', '2026-11-04 11:00:00'),
    ('CR-002', 'Classificacao', 'Potencial para minerais criticos', '2026-11-04 11:30:00'),
    ('CR-002', 'Situacao', 'Aguardando destinacao', '2026-11-04 12:00:00'),
    ('CR-003', 'Cadastro', 'Material recebido e registrado', '2026-11-03 15:00:00'),
    ('CR-003', 'Situacao', 'Em triagem', '2026-11-03 15:30:00'),
    ('CR-004', 'Cadastro', 'Material recebido e registrado', '2026-11-02 09:00:00'),
    ('CR-004', 'Classificacao', 'Reaproveitamento de componentes', '2026-11-02 10:00:00'),
    ('CR-005', 'Cadastro', 'Material recebido e registrado', '2026-11-01 13:00:00'),
    ('CR-006', 'Cadastro', 'Material recebido e registrado', '2026-10-30 08:00:00'),
    ('CR-006', 'Classificacao', 'Reciclagem especializada', '2026-10-30 10:00:00'),
    ('CR-006', 'Encaminhamento', 'Centro de triagem parceiro ficticio', '2026-11-01 09:00:00');

COMMIT;
