# Matriz de validação de projetos de referência — Fase 1

## Objetivo

Definir evidência reproduzível para fechar os itens da Fase 1 relativos a abrir, guardar, reabrir e exportar projetos QET não vazios. Esta matriz não declara os testes concluídos: cada cenário só passa a concluído quando existir um ficheiro de referência versionado, um teste automatizado executado no workflow Windows x64 e um resultado verificável.

## Regras para os ficheiros de referência

- Usar projetos QET criados para testes ou disponibilizados com licença compatível.
- Não incluir dados de clientes, máquinas reais, nomes comerciais confidenciais ou informação pessoal.
- Preservar os ficheiros originais de referência; cada transformação deve produzir uma cópia temporária.
- Registar origem, licença, versão do formato e SHA-256 de cada fixture.
- Não usar imagens de símbolos ou elementos cuja licença/proveniência não esteja confirmada.
- Os fixtures devem ser pequenos, determinísticos e independentes de caminhos absolutos ou preferências locais.

## Conjunto mínimo de cenários

| ID | Projeto de referência | Conteúdo mínimo | Verificações obrigatórias |
|---|---|---|---|
| REF-01 | Multifilar simples | Alimentação, proteção, comando, bobina/contacto, bornes e condutores | Abrir sem avisos inesperados; preservar UUIDs; guardar e reabrir; comparar elementos, terminais e condutores. |
| REF-02 | Derivações e redes | Vários condutores ligados, pelo menos uma derivação e uma rede isolada | Topologia determinística; associação de terminais correta; nenhuma ligação criada por inferência geométrica não documentada. |
| REF-03 | Atribuições ElectroCAD | Projeto com atribuições persistidas a terminais reais | Recuperar atribuições; validar continuidade; editar, desfazer e refazer; fechar e reabrir sem duplicação ou perda. |
| REF-04 | Compatibilidade legada | Projeto sem bloco ElectroCAD e projeto com schema anterior suportado | Abrir sem corrupção; aplicar defaults documentados; guardar sem destruir dados QET desconhecidos; migração explícita quando aplicável. |
| REF-05 | Projeto com conteúdo não suportado | Elementos/foreign blocks válidos não interpretados pelo ElectroCAD | Preservar conteúdo desconhecido em round-trip; falhar de forma explícita perante dados ElectroCAD malformados. |
| REF-06 | Exportação | Projeto não vazio com folhas, símbolos, condutores e atribuições | Exportação PDF e relatórios; verificar que o output existe, não está vazio e mantém número/ordem de páginas e dados esperados. |

## Comparações determinísticas

A comparação após round-trip deve verificar, no mínimo:

1. Número e identidade das folhas.
2. UUIDs dos elementos e terminais.
3. Identidade e endpoints dos condutores.
4. Atribuições, identificadores e propriedades persistidas ElectroCAD.
5. Blocos estrangeiros desconhecidos e respetivo conteúdo.
6. Resultado de exportação e mensagens de erro.

Não comparar bytes integrais do ficheiro SQLite/QET como critério único: metadados internos, ordenação e timestamps podem mudar sem alteração semântica. Comparar a estrutura normalizada e os campos de domínio.

## Execução em CI Windows x64

Cada fixture deve ser testada no mesmo baseline upstream fixado em `UPSTREAM_BASELINE.md`. O job deve:

- validar o SHA-256 antes de abrir o projeto;
- copiar o fixture para uma pasta temporária;
- executar abrir → inspecionar → guardar → fechar → reabrir;
- executar as verificações de identidade/topologia e persistência;
- exportar PDF/relatórios quando o cenário o exigir;
- publicar logs e resultados JUnit/CTest como artefactos;
- falhar se houver perda de dados, corrupção, warnings inesperados ou output vazio.

## Critério de aceitação

Um cenário só é considerado validado quando:
- fixture, proveniência e licença estão registadas;
- teste automatizado reproduzível está no repositório;
- workflow Windows x64 passa a partir de checkout limpo;
- os resultados e logs permitem diagnosticar uma falha;
- a documentação e o roadmap apontam para o teste concreto.

Até lá, os itens correspondentes do roadmap permanecem abertos. Esta matriz é um plano de validação, não uma declaração de conformidade nem de conclusão da Fase 1.
