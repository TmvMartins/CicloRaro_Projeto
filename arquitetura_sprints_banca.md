# CicloRaro — Arquitetura, integração de disciplinas e roteiro de apresentação

## 1. Problema e escopo

**Problema:** a CicloRaro fictícia registra manualmente informações de resíduos eletroeletrônicos; os dados ficam dispersos, dificultando identificar material recebido, classificação, saída e totais.

**Solução implementada:** protótipo de console em C com gestão de materiais, armazenamento local SQLite e modo opcional cliente-servidor TCP/IP. Controla **registros administrativos e logísticos**, não a recuperação física de elementos minerais. Cada registro é um lote recebido com massa em kg.

## 2. Arquitetura lógica

```mermaid
flowchart LR
  A[Recebimento / Triagem / Destinacao / Gestao] -->|Menu interativo em C| C[Cliente C]
  C -->|TCP 5050 - texto simples no laboratorio| S[Servidor C]
  S -->|SQL parametrizado| B[(SQLite: cicloraro.db)]
  B --> C[Categorias]
  B --> M[Materiais]
  B --> E[Destinacoes]
  B --> H[Movimentacoes]
```

**Modo local:** `C (menu + regras) → SQLite` no mesmo processo e máquina.

**Modo em rede:** `Clientes C → TCP/IP → Servidor C → SQLite`. O banco fica só no servidor. No laboratório, o cliente e o servidor podem rodar no mesmo computador, usando `127.0.0.1:5050`; em LAN fechada podem rodar em computadores diferentes.

**Aspectos de Redes:** endereço IPv4, loopback, porta 5050, transporte TCP com conexão orientada a sessão, aplicação cliente-servidor, envio de requisições e retorno de respostas; modelo lógico cliente-servidor.

**Limites demonstrados:** comunicação em texto puro, sem TLS; sem autenticação; servidor sequencial (não implementa concorrência/múltiplas instâncias/replicação). **Não afirmar que há sistema distribuído com replicação, tolerância a falhas ou nuvem em funcionamento.** Esses são itens de evolução planejada.

**Arquitetura futura, ainda não construída:** autenticação com papéis, TLS, serviço de aplicação concorrente, banco relacional central, backups e monitoramento, estações de setores na rede com segmentação e firewall; possível integração de serviços especializados.

## 3. Modelo de dados relacional — disciplina Banco de Dados

```mermaid
erDiagram
    CATEGORIAS ||--o{ MATERIAIS : classifica
    MATERIAIS ||--o{ MOVIMENTACOES : registra
    MATERIAIS ||--o| DESTINACOES : possui
    CATEGORIAS {
        INTEGER id PK
        TEXT nome UK
    }
    MATERIAIS {
        TEXT id PK
        INTEGER categoria_id FK
        TEXT descricao
        REAL massa_kg
        TEXT procedencia
        TEXT data_recebimento
        TEXT classificacao
        TEXT situacao
    }
    MOVIMENTACOES {
        INTEGER id PK
        TEXT material_id FK
        TEXT evento
        TEXT detalhes
        TEXT registrado_em
    }
    DESTINACOES {
        INTEGER id PK
        TEXT material_id FK_UNIQUE
        TEXT destino
        TEXT data_destinacao
    }
```

**SQL implementado:** criação das quatro entidades, `PRIMARY KEY`, `FOREIGN KEY`, `UNIQUE`, `CHECK`, `SELECT`, `INSERT`, `UPDATE`, `JOIN`, `GROUP BY`, `COUNT`, `SUM`, índices e transações `BEGIN`/`COMMIT`/`ROLLBACK`. A restrição de não encaminhar sem classificação é verificada pelo programa em C.

**NoSQL conceitual:** `exemplo_nosql.json` modela um material como documento JSON incorporando seu histórico. Vantagens potenciais: consultas de um material com todo seu histórico em uma leitura; desvantagens: repetição de dados e necessidade de planejar consistência e atualização. O sistema em execução **usa SQLite, não MongoDB**.

## 4. Engenharia de Software Ágil: backlog e três sprints

| Prioridade | Item do backlog | Critério de aceite | Sprint |
|---|---|---|---|
| P0 | RF01: cadastro | Campos completos, massa >= 0, id sem duplicata; registro no banco | 1 |
| P0 | RF02: consulta | Localizar por id e listar materiais | 1 |
| P0 | RF03: classificação e situação | Classificar e atualizar; impedir encaminhamento sem classificação | 2 |
| P0 | RF04: encaminhamento | Salvar destino/data e situação `Encaminhado` | 2 |
| P1 | RF05: relatório | Agrupar por categoria/situação, somar massas e contar registros | 3 |
| P0 | RF06 / RNF03: persistência | Dados recuperados após fechar/reiniciar | 3 |
| P1 | RNF01/RNF02: usabilidade e validação | Menu compreensível, mensagens para erro, datas consistentes | 1–3 |
| P1 | Demonstrar TCP/IP | Cliente consulta/cadastra via servidor e mesmo banco | 3 (extensão) |
| P2 | RNF04: controle de acesso, TLS, backup empresarial | **Somente futuro:** não alegar atendimento completo | futuro |

**Sprint 1:** requisitos, estrutura de dados, cadastro e consulta. **Sprint 2:** classificação, movimentação de estado e encaminhamento. **Sprint 3:** relatórios, histórico, persistência e testes. Esse planejamento deriva das três sprints presentes no material do projeto. Datas, equipe por tarefa, revisões e reuniões diárias não foram documentadas aqui: não inventar execuções do Scrum.

### Casos de uso por ator

- **Operador de recebimento:** cadastrar e consultar (opções 1, 2, 3).
- **Analista de triagem:** classificar e atualizar situação (opções 4, 5).
- **Responsável pela destinação:** encaminhar materiais (opção 6).
- **Gestor administrativo:** relatórios (opções 7, 8), consulta e histórico (opções 3, 9).

**Atenção:** associação de funções a papéis é lógica. Não existem contas nem senhas; todos veem as mesmas opções na versão de console. Isto mantém RNF04 como requisito de versão futura, em concordância com o documento.

## 5. Integração das disciplinas

| Disciplina | Demonstração ou documento |
|---|---|
| Programação Estruturada em C | Funções, seleção (`if`, `switch` lógico via comandos), laços, arrays, strings, ponteiros, structs e tratamento de entradas; código em `cicloraro.c`. |
| Engenharia de Software Ágil | RF01–RF06, RNF01–RNF04, casos de uso, backlog, sprints, testes de aceitação. |
| Modelagem de Banco de Dados e NoSQL | Diagrama conceitual, tabelas relacionais reais com SQLite, consultas SQL, documento JSON como alternativa NoSQL. |
| Redes de Computadores e Sistemas Distribuídos | Cliente/servidor via TCP e servidor de banco centralizado; proposta de rede corporativa e evolução para serviço distribuído. |
| Pesquisa, Tecnologia e Inovação | Problema fictício aplicado à mineração urbana e à gestão sustentável; sem alegar prova de impacto ambiental real. |
| Direitos Humanos | Proposta de usabilidade, privacidade, acesso responsável e acessibilidade futura; o protótipo **não é certificado acessível**. |

## 6. Evidências para a banca (executar de verdade)

1. Mostrar o menu `./cicloraro.exe local`.
2. Cadastrar um motor elétrico de 12.50 kg e um ímã industrial de 3.50 kg.
3. Provocar erro de cadastro duplicado e massa negativa.
4. Classificar o primeiro material e registrar encaminhamento.
5. Consultar relatórios: massa total **16.000 kg**, **se** foram usados apenas esses dois registros.
6. Mostrar o histórico, fechar o sistema, reabrir e demonstrar persistência.
7. Em dois terminais, mostrar servidor e cliente via `127.0.0.1:5050`.
8. Mostrar `schema.sql`, tabelas SQLite e `exemplo_nosql.json`.
9. Executar `python testes_integracao.py` e mostrar o resumo.

> O sistema registra a massa de materiais cadastrados e sua situação. Não calcula eficiência química real de recuperação, impacto ambiental mensurado, quantidade de minerais efetivamente extraídos ou taxa real de reciclagem.

## 7. Riscos, segurança e evolução

- **Dados:** usar apenas registros inventados; procedência é declarada, não verificada.
- **Disponibilidade:** SQLite armazena em disco no servidor; sem replicação e sem backups automáticos.
- **Segurança:** sem login/roles, sem criptografia na rede, sem auditoria de usuários; nunca colocar em rede aberta.
- **Escalabilidade:** servidor aceita uma solicitação por vez; não é adequado para produção empresarial.
- **Próximas versões:** controles reais de acesso, TLS, API validada e documentada, concorrência, backup e restauração, integração com banco de dados corporativo e política de retenção.
