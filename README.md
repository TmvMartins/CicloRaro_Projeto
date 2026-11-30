# CicloRaro — Sistema de Gestão de Resíduos Eletroeletrônicos

**Projeto acadêmico (UNIP, PIM 2026)** — protótipo implementado em **C11**, com banco de dados **SQLite** e comunicação **TCP/IP**. Todos os dados utilizados nas demonstrações e testes são fictícios.

O CicloRaro controla **registros de recebimento, classificação, situação e encaminhamento de materiais** que podem conter terras raras ou minerais críticos. **Não realiza reciclagem física, rastreamento por sensores nem recuperação química.**

## 1. Comece aqui — Windows 11

1. Instale o [MSYS2](https://www.msys2.org/).
2. Abra **MSYS2 UCRT64** (não o terminal chamado apenas `MSYS`).
3. Execute os comandos abaixo para instalar o compilador de C e a biblioteca SQLite:

   ```bash
   pacman -Syu
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sqlite3
   ```

   Se a atualização pedir para fechar o terminal, feche, abra **MSYS2 UCRT64** novamente e repita a instalação.
4. Extraia a pasta `CicloRaro_Projeto` do ZIP. Entre nela a partir do MSYS2 UCRT64. Exemplo, se estiver em `Downloads`:

   ```bash
   cd /c/Users/SEU_USUARIO/Downloads/CicloRaro_Projeto
   ```

   Altere `SEU_USUARIO` para o nome da pasta do Windows. O `cd` deve apontar para a pasta que contém `cicloraro.c`.
5. Compile:

   ```bash
   ./compilar_windows.sh
   ```

6. **Execute o sistema, sem precisar configurar um servidor:**

   ```bash
   ./cicloraro.exe local
   ```

O programa cria automaticamente `cicloraro.db`. Saia com a opção `0` e abra novamente com o mesmo comando para comprovar que os registros ficaram gravados.

> **Importante:** o programa Windows é compilado pelo usuário com o MSYS2. Este pacote inclui o código-fonte e um binário **Linux de teste**, não um `.exe` previamente compilado para Windows. Se um executável Windows não encontrar a DLL do SQLite, execute-o **dentro do terminal MSYS2 UCRT64**.

### Compilação manual (alternativa)

```bash
gcc -std=c11 -Wall -Wextra -O2 cicloraro.c -o cicloraro.exe -lsqlite3 -lws2_32
./cicloraro.exe local
```

## 2. Linux (alternativa)

Em uma distribuição com `gcc` e `libsqlite3-dev` instalados:

```bash
./compilar_linux.sh
./cicloraro local
```

## 3. Como usar — fluxo completo de demonstração

O menu é interativo: selecione um número e informe os campos solicitados. Para apresentar na banca, execute este exemplo de ponta a ponta:

| Etapa | Opção | Dados de demonstração |
|---|---|---|
| Receber | `1` | ID `CR-001`, categoria `Motor eletrico`, descrição `Motor usado com ima`, massa `12.50`, procedência `Empresa ficticia A`, recebimento `2026-11-04` |
| Consultar | `2` e `3` | Visualizar todos os materiais e o registro `CR-001` |
| Triagem | `5` | ID `CR-001`, situação `Em triagem` |
| Classificar | `4` | ID `CR-001`, classificação `Potencial para terras raras` |
| Atualizar | `5` | ID `CR-001`, situação `Aguardando destinacao` |
| Encaminhar | `6` | ID `CR-001`, destino `Unidade especializada ficticia`, data `2026-11-05` |
| Conferir | `7`, `8` e `9` | Relatórios agregados e histórico completo do ID `CR-001` |
| Testar persistência | `0`; reiniciar | Fechar e abrir de novo; consultar `CR-001` |

**Formato dos dados:** as datas são `AAAA-MM-DD`; a massa está em quilogramas e utiliza **ponto decimal** (`12.50`), não vírgula. Cada registro representa um lote/material recebido. O relatório conta registros/lotes e soma suas massas; não contabiliza automaticamente peças individuais.

## 4. Demonstrar Redes de Computadores — cliente-servidor

O **mesmo programa em C** pode funcionar como servidor (com acesso ao banco) ou como cliente (sem conexão direta com o arquivo do banco). Todos os clientes conversam com o servidor usando **TCP, porta 5050**. O servidor processa uma solicitação por vez.

**No mesmo computador (mais seguro e fácil para apresentação):**

Terminal 1:

```bash
./cicloraro.exe servidor 5050 cicloraro.db 127.0.0.1
```

Terminal 2:

```bash
./cicloraro.exe cliente 127.0.0.1 5050
```

No Linux, use `./cicloraro` em vez de `./cicloraro.exe`.

**Em dois computadores de laboratório na mesma rede privada:** execute no computador servidor com o IP local dele, por exemplo `192.168.1.10`, em vez de `127.0.0.1`. Em seguida conecte o cliente ao mesmo IP. Configure o firewall do servidor para permitir **apenas** os clientes previstos na rede do laboratório. O IP acima é ilustrativo: use o IP real da máquina. Evite `0.0.0.0` a menos que entenda as implicações da exposição da porta.

> **Limitação de segurança:** o protocolo desta versão de ensino não tem criptografia, autenticação nem perfis de acesso reais. **Não exponha esse servidor à internet nem use dados pessoais/reais.** A separação por papéis nos casos de uso ainda é conceitual e deve ser implementada na versão corporativa futura, juntamente com TLS, autorização, logs e backups.

## 5. Banco de dados e NoSQL

- **Banco SQL realmente utilizado:** SQLite3, arquivo `cicloraro.db` criado no primeiro uso.
- **Tabelas:** `categorias`, `materiais`, `movimentacoes`, `destinacoes`.
- **Relações:** `categorias` 1:N `materiais`; `materiais` 1:N `movimentacoes`; `materiais` 1:0..1 `destinacoes`.
- **Integridade:** chaves primárias impedem duplicidades; `categoria_id` é chave estrangeira; `UNIQUE` garante uma destinação por material; `CHECK` impede massa negativa; inserções relacionadas usam transações.
- **`schema.sql`:** versão legível do modelo relacional e exemplos de consultas SQL.
- **`exemplo_nosql.json`:** **modelo conceitual** de documento JSON com histórico incorporado. Não há MongoDB nem servidor NoSQL executando neste protótipo; esse documento permite demonstrar a alternativa de modelagem estudada na disciplina.

Para inspecionar o banco SQLite após executar o sistema, no terminal MSYS2 UCRT64:

```bash
sqlite3 cicloraro.db "SELECT m.id, c.nome AS categoria, m.situacao, m.massa_kg FROM materiais m JOIN categorias c ON c.id=m.categoria_id;"
sqlite3 cicloraro.db "SELECT * FROM destinacoes;"
sqlite3 cicloraro.db "SELECT * FROM movimentacoes;"
```

## 6. Correspondência exata com os requisitos do documento

| Código | Implementação |
|---|---|
| RF01 | Cadastrar identificador, categoria, descrição, massa, procedência e data: menu `1`. |
| RF02 | Listar e consultar os materiais: menus `2` e `3`. |
| RF03 | Classificar e atualizar situação: menus `4` e `5`. |
| RF04 | Registrar destino e data, além de atualizar para `Encaminhado`: menu `6`. |
| RF05 | Quantidades de registros e somas de massas por categoria ou situação: menus `7` e `8`. |
| RF06 | SQLite persiste os registros e permite a recuperação após reiniciar. |
| RNF01 | Menu simples em português, instruções e mensagens de erro. |
| RNF02 | Validação de campos, data, massa não negativa e ID único. |
| RNF03 | Arquivo local de banco de dados mantido entre execuções. |
| RNF04 | **Planejado, não implementado:** autenticação, controle real de acesso, criptografia, backups corporativos. |

**Extras demonstráveis:** histórico completo do material, consistência transacional, separação cliente-servidor e testes de integração automatizados.

## 7. Executar os testes e guardar evidências

1. Compile o programa.
2. Com Python 3 instalado, execute:

   ```bash
   python testes_integracao.py
   ```

O teste inicia um servidor de laboratório em uma porta livre, cria um banco temporário, testa cadastro, validações, classificação, situações, encaminhamento, relatórios, histórico, persistência após reinicialização do servidor e SQL. Os dados de teste são removidos ao final. Um resultado de execução neste ambiente acompanha o pacote como `resultado_testes.txt`.

Para registrar evidências adicionais na sua própria máquina, mostre na banca o menu, um cadastro efetuado, o relatório, o histórico e o arquivo SQLite persistindo após o programa ser reiniciado. **Não apresente capturas de testes como se tivessem sido feitos no Windows sem executar novamente no Windows.**

## 8. Engenharia de Software Ágil

O arquivo `arquitetura_sprints_banca.md` traz:

- backlog com prioridades e critérios de aceite;
- planejamento das três sprints do material enviado;
- modelo de arquitetura para Redes e Sistemas Distribuídos;
- modelagem SQL/NoSQL e diagrama de relações;
- roteiro de demonstração e limitações para explicar na banca.

## 9. Organização dos arquivos

```text
CicloRaro_Projeto/
├── cicloraro.c                # Código-fonte completo em C
├── schema.sql                 # DDL relacional SQLite + consultas
├── exemplo_nosql.json        # Alternativa conceitual NoSQL
├── dados_demonstracao.sql     # Registros fictícios para popular o SQLite
├── dados_demonstracao.sql    # Registros fictícios para popular o SQLite
├── compilar_windows.sh       # Compila no MSYS2 UCRT64
├── compilar_windows.bat      # Alternativa para Prompt com GCC configurado
├── compilar_linux.sh         # Compila no Linux
├── testes_integracao.py      # Testes automatizados TCP + SQLite
├── resultado_testes.txt      # Saída dos testes executados aqui
├── arquitetura_sprints_banca.md
├── texto_para_pim_secao_programacao.md
├── index.html                 # Painel web visual do sistema
├── styles.css                 # Estilos responsivos do painel
├── app.js                     # Regras do painel web e persistência local
└── README.md
```

O arquivo `cicloraro` (sem extensão), quando incluído, é apenas um executável Linux gerado para validação deste material. O banco `cicloraro.db` é criado na primeira execução do programa. O arquivo `dados_demonstracao.sql` permite carregar uma base inicial com registros fictícios para facilitar a apresentação; os registros estão identificados como demonstração e podem ser removidos antes de uma execução limpa.

## 10. Painel web visual

Para apresentar o sistema em uma página, abra `index.html` no navegador. O painel web organiza todas as operações do menu de console:

- visão geral com indicadores e distribuição por situação;
- cadastro de materiais, com as mesmas categorias, limites e validações do C11;
- listagem, busca, filtro e consulta detalhada;
- classificação, atualização de situação e encaminhamento;
- relatórios por categoria ou situação, com contagem de lotes e massa total;
- histórico cronológico de cada material;
- documentação resumida, arquitetura e links para os arquivos do projeto.

Os registros do painel são persistidos no `localStorage` do navegador, para permitir uma demonstração sem terminal. Na primeira abertura, a interface carrega seis registros fictícios de demonstração, distribuídos entre recebimento, triagem, classificação, aguardando destinação e encaminhamento. A seção **Sobre o sistema** oferece exportação JSON para backup, exportação CSV para planilha e restauração da base demonstrativa. Essa camada visual não substitui o executável C: ela não acessa diretamente o SQLite nem o socket TCP, pois navegadores não abrem conexões TCP arbitrárias. O modo oficial local continua sendo `cicloraro local`, e o modo de rede continua sendo `cicloraro servidor` + `cicloraro cliente`. A página deixa essa diferença explícita na seção **Sobre o sistema**.

Para recriar o banco inicial pelo terminal SQLite:

```bash
sqlite3 cicloraro.db < schema.sql
sqlite3 cicloraro.db < dados_demonstracao.sql
```

### Fluxo sugerido para uso diário

1. No recebimento, crie um identificador único para cada lote e registre a massa, a procedência declarada e a data.
2. Na triagem, consulte o material, registre a situação `Em triagem` e depois aplique uma classificação.
3. Quando houver uma decisão, mude para `Aguardando destinacao`.
4. Ao sair do local, registre a unidade de destino e a data de encaminhamento. O histórico mantém a sequência das ações.
5. No fim do período, use os relatórios para conferir quantidade de lotes e massa por categoria ou situação.
6. Exporte o backup JSON antes de uma apresentação ou alteração importante. O CSV pode ser aberto em uma planilha para conferência.

Todos os nomes de empresas, unidades e materiais da base inicial são fictícios. Em uso real, seria necessário acrescentar autenticação, perfis, TLS, política de retenção e backup controlado.

## 11. Observações para revisar o PIM

- O arquivo acadêmico fornecido usa **CicloRaro** no corpo do desenvolvimento, mas o **sumário ainda contém títulos antigos do TerraTrace**, como seção 4 e apêndices. Padronizem antes da entrega.
- O diagrama de casos de uso apresenta quatro atores. Nesta entrega, os procedimentos de cada ator estão representados pelas opções do menu, **não por login e bloqueio de acesso**.
- O documento prevê, inicialmente, um **protótipo local em C** e uma infraestrutura de rede para expansão. O modo servidor/cliente que foi incluído aqui é um recurso **adicional de laboratório**, não uma implantação corporativa.
- Há compatibilidade com a proposta de **programação estruturada**: funções e `struct` simples para resposta; sem programação orientada a objetos.
