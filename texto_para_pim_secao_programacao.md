# Sugestão de texto para o PIM — adaptar à numeração final do grupo

> Conteúdo baseado no protótipo entregue. Ajustar para a estrutura do trabalho e incluir capturas de execução produzidas pela equipe. Não atribuir ao grupo testes que ainda não executou.

## Programação Estruturada em C — papel do protótipo

Foi desenvolvido um protótipo acadêmico para o sistema de gestão CicloRaro, utilizando a linguagem de programação C e a abordagem de programação estruturada. A aplicação tem como finalidade organizar registros administrativos de materiais eletroeletrônicos, acompanhando o recebimento, a classificação, a atualização da situação e o encaminhamento para unidades especializadas. O programa não executa processos físicos ou químicos de recuperação de minerais, limitando-se à gestão das informações relacionadas a essas operações.

A interface foi implementada em modo texto, com menu de opções e mensagens para orientar o preenchimento dos dados. As funcionalidades foram organizadas em funções específicas, de maneira a separar as operações de cadastro, consulta, classificação, atualização, encaminhamento, relatório e histórico.

## Estruturas de dados e persistência

No código-fonte, foram utilizados tipos fundamentais de C, arrays de caracteres, ponteiros, estruturas (`struct`) e funções. A validação de entrada verifica campos obrigatórios, formato de datas e valores numéricos. A massa de cada material é registrada em quilogramas e não pode ser negativa; o identificador do material deve ser único.

Para a persistência dos registros, o protótipo utiliza a biblioteca SQLite3. Foram definidas quatro entidades relacionais: `categorias`, `materiais`, `movimentacoes` e `destinacoes`. A primeira mantém o catálogo de categorias; `materiais` concentra os dados cadastrais e o estado atual de cada material; `movimentacoes` registra os eventos ocorridos no processo; e `destinacoes` registra os encaminhamentos realizados. O relacionamento entre as entidades é estabelecido por identificadores e chaves estrangeiras, e as operações relacionadas são realizadas em transações de banco de dados.

## Redes de Computadores e Sistemas Distribuídos

Além do uso local, foi implementado um modo opcional cliente-servidor para demonstração acadêmica. Nessa modalidade, uma instância do programa em C atua como servidor TCP/IP e acessa o banco SQLite, enquanto uma instância cliente envia requisições para execução das operações. A comunicação utiliza IPv4 e, por padrão, a porta TCP 5050. No teste em um único computador, é utilizado o endereço de loopback `127.0.0.1`.

A implementação demonstra conceitos de endereçamento IP, portas, protocolo de transporte e centralização de dados em servidor. Ela não implementa, nesta etapa, replicação distribuída, processamento concorrente, autenticação nem criptografia de tráfego. Esses recursos são considerados possibilidades de evolução para uma arquitetura corporativa futura.

## Testes e resultados — preencher com evidências da equipe

O protótipo foi submetido, neste ambiente de validação Linux, a uma suíte automatizada composta por cinco testes integrados. Foram verificados o cadastro e a consulta dos registros, a rejeição de identificadores duplicados e massas negativas, a classificação e atualização de situação, o encaminhamento e o histórico de materiais, a emissão de relatórios e a persistência dos dados após reinicialização do servidor. Os cinco testes retornaram resultado satisfatório, conforme a saída registrada no arquivo `resultado_testes.txt`.

Para a avaliação final do trabalho, a equipe deverá também executar o programa no ambiente selecionado para apresentação, registrar capturas de tela dos resultados e confirmar se as funcionalidades se comportam da mesma forma no Windows 11.

## Limitações

A solução entregue representa um protótipo acadêmico com dados fictícios, não um sistema validado para operação real. A interface ainda não possui autenticação, controles de acesso por perfil ou criptografia nas comunicações. O recurso NoSQL é apresentado como modelo alternativo em JSON, sem implementação de um servidor documental. Recursos empresariais de segurança, cópias de segurança automatizadas, acessibilidade e escalabilidade permanecem como melhorias planejadas.
