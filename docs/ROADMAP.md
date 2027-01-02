# Plano de desenvolvimento

As fases são sequenciais. Uma fase só fecha depois de implementação, testes reproduzíveis e revisão técnica.

## Fase 0 — Fundação e auditoria

- [x] Repositório, baseline upstream e estratégia de branches identificados.
- [x] Auditoria documental inicial do projeto, dependências e principais famílias de licenças.
- [x] Build upstream limpo reproduzido em CI Windows.
- [x] Auditar recursivamente as dependências DLL do pacote Windows x64 e validar o arranque isolado da aplicação (PR #99; run 51753586520). [x] Gerar inventário SPDX 2.3 determinístico do ambiente MSYS2 (PR #140; runs 52635792586 e 52635861294). [ ] Fixar versões de build e gerar SBOM final do conteúdo efetivamente distribuído, com mapeamento de DLLs/plugins, licenças e avisos.

## Fase 1 — Integração do motor CAD elétrico

Estado: **a integração nativa, gestão de atribuições, edição de ligações entre terminais reais, persistência do modelo, round-trip de projeto não vazio e ciclo de vida do serviço de identificação estão integrados na main. A PR #94 foi integrada em 2026-12-24; o run Windows x64 51520451394 concluiu com sucesso, incluindo 332/332 testes, instalação do pacote e auditoria dos imports DLL diretos. A PR #102 foi integrada em 2026-12-25; o run Windows x64 51836523270 concluiu com sucesso, incluindo 334/334 testes e o teste dedicado de guardar/fechar/reabrir com continuidade dos contadores. A PR #104 foi integrada em 2026-12-26 pelo commit `58cb2d3d`; o run Windows x64 51863310920 concluiu com sucesso, incluindo build, 334/334 testes, instalação, smoke test isolado e auditoria recursiva de DLLs. A geração automática de identificadores de circuitos/ proteções/cargas suporta modos Predefinido (`C`/`Q`/`M`) e Personalizado, com prefixos e contadores persistidos por projeto; os campos continuam editáveis e os IDs existentes não são renumerados. A PR #105 atualizou este roadmap; a PR #106 reutiliza a designação nativa QET do dispositivo ao criar atribuições quando essa designação é única; a PR #107 foi integrada em 2026-12-26 e acrescenta o número inicial configurável no modo Personalizado, sem recuar contadores nem reutilizar IDs. A PR #96 foi fechada sem merge porque a correção lazy/eager já entrou pela PR #94. O refresh adiado da topologia da PR #90 e o roadmap da PR #97 também estão integrados. A PR #117 foi integrada em 2026-12-27 pelo commit `7dff9312`, acrescentando deteção de continuidade por caminhos com vários segmentos entre terminais reais; a CI pós-merge Windows x64 run `52135333209` passou build, suites de testes, instalação, smoke test e auditoria recursiva de DLLs. Isto valida a pesquisa de caminho transitivo, mas não substitui a validação de potenciais e comportamento elétrico dos aparelhos. Isto não fecha a Fase 1: sincronização determinística em todos os ciclos, migração/compatibilidade em projetos reais, projetos de referência, editor unifilar/multifilar, potenciais/continuidade, numeração/referências cruzadas e biblioteca IEC continuam por validar. A base upstream Qt6/KF6 permanece experimental. A PR #143 foi integrada em 2026-12-29 (commit `e95c094f`); a especificação de potenciais e comportamento de aparelhos distingue grupos nativos, condutores, bonds e contactos NA/NF, sem inferir continuidade interna de dispositivos sem dados técnicos. As PRs #149, #150 e #153 foram consolidadas na PR #154, integrada por squash em 2026-12-31 (commit `87748b5b1c64490fae812e08cdc7fab172edb7c9`). A CI Windows x64 da PR #154 (run `52903352769`) passou 335/335 testes upstream e 26/26 testes ElectroCAD, compilação, instalação, smoke test isolado e auditoria recursiva de 61 PE files, sem dependências em falta, DLLs duplicadas ou erros. A integração acrescenta proteção de fecho do projeto com retry de snapshots pendentes, projeção read-only dos grupos/tipos de potencial nativos QET e round-trip de substituição de definição embebida com verificação dos endpoints reais dos condutores. A PR #164 foi integrada em 2027-01-01 pelo commit `8153af5281f05843982cf435c8b9a88e378d48ff`; a CI Windows x64 run `53113246514` aplicou efetivamente os patches 0024/0025/0026 e passou 335/335 testes upstream, 26/26 testes ElectroCAD, instalação, smoke test isolado e auditoria recursiva de 61 PE files (0 dependências em falta, 0 DLLs duplicadas, 0 erros). A PR #170 foi integrada em 2027-01-02 pelo commit `0177f3e0a686728fbd620431802a86ea5ccbe83f`; a CI Windows x64 run `53210915038` aplicou o patch 0029 e passou build, suites de testes, instalação, smoke test isolado e auditoria recursiva de DLLs. O teste cobre falha SQLite com um fólio removido via `RemoveDiagramCommand`, bloqueio do flush enquanto a sessão está detached, Undo/reativação, retry e save/close/reopen. O inventário QET run `53210915068` passou. A issue #72 permanece aberta apenas para os caminhos restantes de remoção definitiva, shutdown global e apresentação do estado pendente. A issue #77 permanece aberta para os casos adicionais de migração e identidade de terminais.**

**Validação Windows x64 atualizada em 2026-12-25 (PR #99 integrada na main pelo commit `77e546b0164f931afb80bd225fa48635fe3606e5`):**
- PR #94 integrada. Run `51520451394`, commit `65ac77cee08f246d0c6fc12e9bfd922f28e01469`: aplicação dos patches, configuração, build, traduções, CTest (332/332), verificação do executável, instalação, auditoria dos imports DLL diretos e publicação do artefacto concluídos com sucesso.
- PR #96 fechada sem merge: a normalização lazy/eager foi incorporada na PR #94; a branch antiga não deve ser integrada, para evitar duplicação.
- PR #97 integrada; a documentação que antecedia a integração da PR #94 ficou desatualizada e é substituída por este estado.
- Runs da main `51542121628` e `51542636857` concluíram com sucesso; a execução `51542636857` confirmou a suite Windows atual.
- PR #85 foi fechada sem merge: a proteção de descoberta CTest que propunha já está no workflow da main (diretório `build/qelectrotech`, ficheiro `CTestTestfile.cmake`, descoberta não vazia e execução com timeout).
- PR #86 foi fechada sem merge porque a sua branch estava desatualizada; o smoke test do executável instalado foi portado para a PR #99.
- PR #99 integrada após revisão do diff e CI Windows x64 verde. Run `51753586520`, commit `20c6725f`: build e instalação concluídos; CTest 332/332 (100%); smoke test `qelectrotech.exe --help` passou com PATH limitado à pasta instalada e diretórios Windows, incluindo carregamento do plugin Qt `offscreen`; auditoria recursiva passou com 61 PE files (60 DLLs), 176 dependências entre ficheiros empacotados, 156 imports Windows, 459 contratos API-set, 0 dependências em falta, 0 DLLs duplicadas e 0 erros de análise. Artefacto Windows x64 de preview publicado. A PR foi integrada por squash em `77e546b0`.
- As branches antigas de sincronização/commands/Windows foram comparadas com a main e estão significativamente divergentes (125–130 commits atrás). Não fazer merge direto nem cherry-pick sem rebase, revisão e CI Windows.

A integração do round-trip não vazio está validada pela suite da PR #94. O pacote Windows x64, o arranque isolado e a auditoria recursiva de DLLs estão agora validados pela PR #99. A validação de projetos de referência completos (fixtures com proveniência/licença, exportações e cenários multifilar) continua pendente. A base upstream Qt6/KF6 permanece experimental.**

- [x] Preferências de aparência ElectroCAD integradas na aplicação nativa: Claro (predefinido), Escuro e Automático/Windows, com persistência em QSettings; CI Windows x64 constrói, testa e empacota a aplicação (PR #66).
- [ ] Consolidar a identidade visual aprovada: interface clara profissional em azul-marinho/branco/amarelo, barra superior, navegação lateral consistente e painéis de trabalho coerentes em todos os módulos.
- [ ] Navegação lateral recolhível (expandida, apenas ícones e ocultação no editor), com tooltips, atalho de teclado e preferência guardada por utilizador; maximizar área útil do desenho.
- [x] Integração CMake hierárquica e alvo único QElectroTech validados.
- [x] Núcleo de terminais, ligações, redes e derivações.
- [x] Testes do modelo próprio e testes upstream executados em CI Windows.
- [x] Adaptador read-only da topologia nativa Diagram/Element/Terminal/Conductor integrado na main e validado nos runs 45901278849 e 45901297058.
- [x] Teste de integração de alterações gráficas reais com símbolo e condutor, incluindo undo/redo e preservação dos UUIDs dos terminais (PR #27; CI Windows x64 run 48304903969).
- [x] Ponte de comandos endereçada por TerminalRef/UUID para ligar/desligar terminais através do QUndoStack nativo, com teste de undo/redo (PR #29; o modelo continua a ser atualizado como snapshot da topologia gráfica).
- [x] Editor de atribuições de circuitos com validação de topologia e operações adicionar/atualizar/remover (PR #31; lógica de domínio, ainda sem integração com a interface).
- [x] Validar `CircuitAssignmentCommandBridge` com o `Diagram::undoStack()` real do QElectroTech, incluindo undo/redo e ausência de um segundo histórico (teste de integração upstream; PR seguinte).
- [x] Guardar e recuperar atribuições de circuitos no próprio ficheiro QET, incluindo undo/redo e roundtrip de fechar/reabrir (PR #40; CI Windows x64 run 48904300286).
- [x] Ligar o editor de atribuições à interface nativa do QElectroTech, com sessão persistente por Diagram (PR #45; CI Windows x64 aprovado).
- [x] Expor na interface operações de ligar/desligar terminais reais através da ponte nativa e do QUndoStack, com validação Windows x64.
- [x] Assinalar atribuições de circuitos cujos terminais deixaram de estar ligados e bloquear edição quando o modelo persistido está corrompido, preservando as atribuições para recuperação (PR #55; CI Windows x64 run 49038229135).
- [ ] Tornar o modelo elétrico uma fonte de verdade transacional, ou manter explicitamente o diagrama QET como fonte de verdade com sincronização determinística e sem divergências.
- [x] Serialização canónica do snapshot elétrico: normalizar a orientação e ordenar ligações e membros das redes, com teste de regressão para modelos equivalentes construídos em ordens diferentes (PR #73; CI Windows x64 run 49377456304). Isto estabiliza a representação JSON, mas não conclui a sincronização em todos os ciclos de edição.
- [ ] Sincronização segura e sem ciclos entre modelo elétrico e alterações gráficas em todos os ciclos, incluindo undo/redo externo, movimentos e alterações de terminais.
- [x] Não perder notificações assíncronas `QGraphicsScene::changed` recebidas durante comandos nativos agrupados; reagendar a atualização da projeção quando a suspensão termina (PR #83; CI Windows x64 run 49721333692). Este caso específico está validado, mas não conclui a sincronização em todos os ciclos.
- [x] Cobertura de integração para alterações diretas na cena (inserção, movimento e remoção sem comando no QUndoStack), validada em CI Windows x64 (PR #57; run 49079984248).
- [x] Reutilizar a ponte de comandos da sessão do documento em todas as vistas, evitando uma instância redundante por DiagramView (PR #59; run 49080939104).
- [x] Gerar lista de materiais do projeto a partir das atribuições de circuitos (PR #58; integrado na main e validado em CI Windows x64).
- [x] Persistência transacional de blocos estrangeiros, com propagação de erros SQL até ao editor e teste de rollback (PR #60; merge na main e CI Windows x64 aprovado, run 49115055605).
- [x] Manter o estado em memória alinhado com o índice do QUndoStack quando a persistência falha durante Undo/Redo, retendo o snapshot pendente e permitindo nova tentativa explícita sem criar um segundo histórico; o diálogo modal impede a sua saída enquanto a gravação estiver pendente (PR #75; CI Windows x64 run 49392747289). O fecho global do projeto e a recuperação após falha abrupta continuam fora do âmbito deste item.
- [x] Versionamento inicial do JSON do modelo elétrico (schema v1) e leitura retrocompatível do formato sem versão.
- [x] Validação estrita da versão do schema e rejeição atómica de JSON malformado (ligações duplicadas, tipos inválidos e redes inválidas), com testes de regressão.
- [x] Recuperação do modelo serializado a partir dos blocos estrangeiros da folha na base de dados do QElectroTech, com rejeição explícita de dados corrompidos e teste de integração.
- [x] Reconciliação imediata do snapshot persistido com a topologia nativa ao abrir a folha; snapshots divergentes são substituídos pela projeção atual do diagrama, sem bloquear o projeto nem ocultar blocos corrompidos (PR #81; CI Windows x64 da PR run 49611354262).
- [x] Teste real de guardar, fechar e reabrir em disco um projeto vazio, com recuperação do modelo serializado (PR #23).
- [x] Teste de round-trip em disco de projeto não vazio com símbolos, terminais e condutor reais, confirmando a recuperação da topologia e dos UUIDs (PR #94; Windows x64 run 51520451394, 332/332 testes aprovados).
- [x] Persistência dos prefixos e contadores de identificação ao nível do projeto QET, preservando blocos estrangeiros e validando guardar/fechar/reabrir em disco (PR #101; Windows x64 run 51786514084, teste `tst_electrocad_identification_roundtrip` aprovado e suite 333/333).
- [x] Serviço de identificação associado ao ciclo de vida do `QETProject`: restauração após carregar blocos do projeto, persistência antes de guardar e rejeição de estado corrompido/duplicado (PR #102; Windows x64 run 51836523270, teste `tst_electrocad_identification_project_lifecycle` aprovado e suite 334/334).
- [x] Geração automática de identificadores para novas atribuições de circuitos, proteções e cargas, com modos Predefinido/Personalizado, prefixos persistidos por projeto, contadores monotónicos e campos editáveis (PR #104; Windows x64 run 51863310920, 334/334 testes, pacote instalado e smoke test aprovados). A atribuição automática a novos dispositivos e terminais nativos continua pendente.
- [x] Reutilizar a designação nativa QET de um dispositivo ao criar uma atribuição de circuito quando o identificador é único no projeto; não substituir edições manuais nem alterar atribuições existentes (PR #106; Windows x64 run 51921947275).
- [x] Configurar o número inicial dos identificadores no modo Personalizado para circuitos, proteções e cargas; o contador só avança, a configuração é persistida no estado do projeto e não renumera IDs existentes (PR #107; Windows x64 run 51946912992, 334/334 testes upstream e teste dedicado de identificação aprovado; build, instalação, smoke test e auditoria DLL aprovados).
- [ ] Migração/estabilidade dos IDs ElectroCAD em projetos reais existentes e compatibilidade entre versões; ligação da alocação automática à criação/edição de dispositivos e terminais continua pendente.
- [x] Deployment do pacote Windows x64 com Qt, recursos, traduções, elementos e modelos; smoke test isolado do executável instalado e auditoria recursiva das dependências (PR #99; run 51753586520, 332/332 testes, 61 PE files, zero dependências em falta/duplicadas/erros). O instalador final, atualização e distribuição assinada permanecem na Fase 7.
- [ ] Abrir, guardar e exportar projetos de referência não vazios com testes de ida e volta. Matriz de cenários e critérios: [PHASE1_REFERENCE_PROJECT_VALIDATION.md](PHASE1_REFERENCE_PROJECT_VALIDATION.md).
- [ ] Editor unifilar/multifilar e experiência de desenho.
- [x] Resolver continuidade elétrica transitiva através de caminhos com vários segmentos entre terminais reais (PR #117; CI Windows x64 pós-merge run `52135333209`). [ ] Validar potenciais, derivações e comportamento elétrico funcional dos aparelhos.
- [ ] Contrato de integração dos potenciais nativos QET e da continuidade interna dos aparelhos: [POTENTIAL_AND_DEVICE_SEMANTICS.md](POTENTIAL_AND_DEVICE_SEMANTICS.md). A especificação separa condutores, potenciais, bonds e estados de contactos; não declara a implementação concluída.
- [ ] Identificação/numeração de condutores, referências cruzadas e diagnóstico.
- [x] Exportação de etiquetas/identificadores de circuitos em CSV, com validação e tratamento seguro de campos (PR #61; merge na main e CI Windows x64 aprovado, run 49143915512).
- [x] Persistência da opção explícita de neutro e respetiva exposição na interface/CSV, mantendo compatibilidade com projetos antigos (PRs #62 e #63; merges na main e CI Windows x64 aprovados, runs 49144313644 e 49144268460).
- [ ] Biblioteca IEC com proveniência e licenças verificadas.
- [x] Definir critérios verificáveis de proveniência, licenciamento, revisão técnica e testes da biblioteca IEC: [IEC_SYMBOL_LIBRARY_VALIDATION.md](IEC_SYMBOL_LIBRARY_VALIDATION.md) (PR #142). A definição dos critérios não equivale à validação da biblioteca atual.



**Atualização de persistência, identidade e proveniência (2026-12-30):** as PRs #128, #131, #132, #134 e #135 permanecem integradas e reforçam os limites do round-trip JSON, a propagação de erros de persistência, a rejeição de blocos/XML inválidos e a gravação de fólios vazios. A PR #139 foi integrada após revisão e CI Windows x64 verde (run `52620348205`), cobrindo migração de UUIDs legados, preservação de identidades existentes, substituição de terminais e terminais coincidentes; a preservação dos endpoints de condutores durante o ciclo real de substituição continua pendente na issue #77. A PR #140 foi integrada com inventário SPDX 2.3 determinístico do ambiente MSYS2; não equivale ao SBOM final do pacote distribuído, que continua pendente. A PR #141 atualizou o registo de estado da Fase 1 e a PR #142 integrou os critérios verificáveis para proveniência, licenciamento e validação técnica da biblioteca IEC. Estes critérios não validam automaticamente a biblioteca existente: manifesto por símbolo, auditoria técnica e verificação de direitos de redistribuição continuam pendentes. A PR #143 integrou a semântica de potenciais e comportamento de aparelhos. A PR #154 integrou a projeção read-only dos potenciais nativos, proteção de fecho e primeiro teste de substituição de definição com round-trip de endpoints; a cobertura alargada das issues #72 e #77 continua pendente. A biblioteca IEC continua por validar símbolo a símbolo; os critérios estão definidos em `IEC_SYMBOL_LIBRARY_VALIDATION.md`.


**Validação de ciclo de vida e terminais (2027-01-01, PR #164):**
- [x] Aplicar, compilar e executar o patch 0024: repetição da substituição da definição embebida antes de guardar/reabrir, integrada no teste `tst_electrocad_topology_lifecycle`.
- [x] Aplicar, compilar e executar o patch 0025: retry de persistência pendente em dois fólios/sessões independentes.
- [x] Aplicar, compilar e executar o patch 0026: dois comandos nativos por fólio (add/update), undo/redo após falha SQLite e retry, com restauração do valor revisto de 3300 W.
- [x] CI Windows x64 run `53113246514`, head `30f0cd6774e7e3dd78ede4d66970ffb47e4745db`: 335/335 testes upstream, 26/26 testes ElectroCAD, build, instalação, smoke test isolado e auditoria recursiva de DLLs passaram. Auditoria: 61 PE files, 60 DLLs, 176 dependências empacotadas, 0 dependências em falta, 0 DLLs duplicadas e 0 erros.
- [ ] Issue #72: restantes caminhos de remoção/encerramento de folhas, shutdown global e apresentação inequívoca de persistência pendente.
- [ ] Issue #77: terminais coincidentes/múltiplas ocorrências, UUIDs duplicados/malformados no fluxo real de substituição, casos ambíguos de geometria/orientação/ordem e round-trip de cada cenário.

**Auditoria estrutural da coleção QET e round-trip de terminais (2027-01-01, PRs #166 e #167):**

- [x] Validar substituição real de definições embebidas com terminais coincidentes: dois terminais de geometria/orientação coincidente em cada símbolo, dois condutores, UUIDs novos, guardar/fechar/reabrir e verificação de endpoints por ocorrência (PR #166; CI Windows x64 run `53129704274`).
- [x] Auditar estruturalmente os UUIDs dos terminais da coleção QET fixada: 9.028 elementos XML válidos, 45.185 terminais, zero UUIDs em falta, malformados ou duplicados (PR #167; inventário run `53140027336`; 5/5 testes Python).
- [x] CI Windows x64 da PR #167 run `53140027415`: build, testes upstream e ElectroCAD, instalação, smoke test isolado e auditoria recursiva de DLLs passaram.
- [ ] A auditoria de UUIDs da coleção upstream não substitui a validação de projetos legados, nem cobre a substituição real com UUIDs duplicados/malformados; manter aberta a issue #77 até concluir estes cenários.
- [ ] Issue #72: testar os caminhos de remoção de fólio e shutdown global com persistência pendente, incluindo o caso em que um fólio é removido do conjunto ativo antes da persistência ser resolvida.

## Fase 2 — Documentação e manuais

- [x] Especificação funcional dos seis layouts documentais, com hierarquias próprias para orçamento comercial e documentos técnicos, regras de paginação, proveniência e critérios de aceitação: [DOCUMENT_LAYOUT_SPEC.md](DOCUMENT_LAYOUT_SPEC.md). A especificação não substitui a implementação nem os testes visuais dos PDFs.

Estado: **fundação documental integrada, mas a fase permanece aberta.** A PR #112 introduziu perfis de identidade por organização e armazenamento isolado; a PR #113 acrescentou snapshots imutáveis, editor nativo de perfis/modelos e exportador PDF genérico com texto pesquisável e elementos vetoriais. A PR #113 foi integrada em 2026-12-27 pelo commit `7022965e`; a CI Windows x64 run `52061361111` validou 334/334 testes upstream, 22/22 suites ElectroCAD, instalação, smoke test e auditoria recursiva de DLLs. A fundação ainda não equivale aos layouts comerciais/técnicos finais: faltam composição profissional específica por documento, editor visual de posicionamento/estilos, paginação e índice de dossiers completos e ligação direta dos módulos de esquema, BOM e orçamento à emissão dos snapshots.

- [x] Fundação do sistema documental central: perfis por organização, modelos tipados, snapshots imutáveis e exportação PDF genérica integrados (PRs #112 e #113). A composição final de cada tipo documental e a integração de todos os módulos continuam pendentes.
- [ ] Separar claramente os modelos de orçamento (comercial), esquema elétrico (técnico), capa de projeto, lista de materiais, relatório técnico e layout do quadro; cada tipo mantém hierarquia, tabelas, campos e paginação próprios.
- [x] Perfis de identidade documental por organização, isolados e validados, com logótipo, dados legais/comerciais, contactos, assinatura, cores e modelos (PR #112; integrado na main).
- [x] Editor nativo inicial de perfis e modelos dentro do ElectroCAD, com dados da empresa, logótipo, cores, seis tipos de modelo, cabeçalho/rodapé, opções e pré-visualização básica (PR #113). O editor visual completo de composição permanece pendente.
- [ ] Manter a estrutura técnica e a identidade-base ElectroCAD protegidas; permitir personalização de marca sem permitir que alterações visuais ocultem informação técnica, avisos ou campos obrigatórios.
- [x] Representação JSON versionada dos perfis/modelos e revisão dos modelos alterados; snapshots de emissão preservam o perfil/modelo usados (PRs #112 e #113). Duplicação, restauro e migração avançada de modelos continuam pendentes.
- [x] Exportador PDF genérico validado, com texto pesquisável, metadados, paginação básica, formatos A4/A3/Letter e desenho vetorial (PR #113). Fontes incorporadas, índices e composição multipágina específica por documento continuam pendentes.
- [x] Snapshots documentais append-only, com hash SHA-256, isolamento por organização e referência às revisões do perfil/modelo e conteúdo emitido (PR #113). A emissão real por cada módulo ainda está pendente.
- [ ] Prever exportação adicional para formatos editáveis externos (por exemplo DOCX para relatórios/orçamentos), sem substituir o modelo nativo ElectroCAD.
- [ ] Dossier técnico multipágina, capa, índice, legenda, revisões e templates.
- [ ] PDF exportado e validado.
- [ ] Relatórios ligados aos dados do projeto.

## Fase 3 — Equipamentos e fabricantes

- [ ] Base de equipamentos, referências comerciais, fichas técnicas e imagens com fontes.
- [ ] Lista de materiais gerada a partir do projeto.

## Fase 4 — Layout físico

- [ ] Placa, calhas DIN e canaletas em dimensões reais.
- [ ] Posicionamento, rotação, colisões, espaçamentos e avisos térmicos.
- [ ] 3D após validação geométrica 2D.

## Fase 5 — Engenharia e verificações

- [ ] Cálculos com entradas, hipóteses, fórmulas e unidades.
- [x] Corrigir a verificação básica da proteção instalada para testar Ib ≤ In ≤ Iz, distinguindo-a de uma sugestão teórica; explicitar no relatório que curto-circuito e tempos de desligamento não estão verificados.
- [ ] Substituir as tabelas provisórias de ampacidade e a queda de tensão resistiva simplificada por métodos completos validados; consultar docs/ENGINEERING_CALCULATION_LIMITS.md.
- [ ] Referência normativa e edição por verificação.
- [ ] Testes com casos de referência independentes.
- [ ] Avisos explícitos: apoio à engenharia, não certificação automática.

## Fase 6 — Plataforma central

- [ ] Manter a aplicação **offline-first e local-first**: as funções essenciais e os projetos locais não podem ficar bloqueados por falta de Internet, expiração de licença ou indisponibilidade do serviço; preparar pontos de extensão comerciais sem antecipar backend, pagamentos ou portal até decisão de lançamento.
- [ ] Arquitetura de distribuição comercial, atualizações assinadas e licenciamento por organização documentada; plano de implementação e critérios de aceitação: [COMMERCIAL_DISTRIBUTION_PLAN.md](COMMERCIAL_DISTRIBUTION_PLAN.md). Documento de arquitetura apenas; serviço, ativação e updater ainda não implementados.

- [ ] API, base de dados, autenticação, permissões e auditoria.
- [ ] Contas individuais por utilizador, associadas a uma organização/empresa, com perfis e permissões configuráveis (administrador, projetista, técnico/leitura, etc.).
- [ ] Arquitetura de licenciamento preparada para uso interno e eventual comercialização: licença atribuída à organização, lugares/utilizadores ou dispositivos autorizados, gestão de ativações e desativações, validade/renovação e painel administrativo.
- [ ] Chaves de licença únicas e verificáveis; credenciais de utilizador separadas da chave da licença. Prever ativação online e licença offline assinada, com período de tolerância e política de revogação segura.
- [ ] Separação entre dados/identidade da organização, utilizadores, licença e projetos; não bloquear o trabalho local por indisponibilidade temporária do serviço de licenças.
- [ ] Sincronização, conflitos e cópias de segurança.

## Fase 7 — Qualidade e distribuição

- [ ] Testes de regressão completos e build Windows reproduzível.
- [ ] Deployment, instalador e atualização.
- [ ] Inventário de licenças, avisos e SBOM do pacote.
- [ ] Assinatura e verificação do artefacto, quando disponível.

## Base transversal — Identidade da empresa e documentos

- [ ] Tratar a organização/empresa como proprietária do perfil de marca, dos modelos documentais, dos utilizadores e dos projetos; não guardar branding global partilhado entre clientes/licenças.
- [ ] Definir um tema documental-base ElectroCAD (tipografia, grelha, hierarquia, margens, cores institucionais e regras de legibilidade) e permitir apenas personalizações controladas por empresa.
- [ ] Distinguir modelo-base do produto, cópia personalizada da empresa e snapshot do modelo usado em cada emissão.
- [ ] Garantir que documentos comerciais e técnicos têm linguagens de página distintas, mantendo logótipo, identificação, tipografia e rodapé coerentes.
- [ ] Aplicar controlo de permissões à edição de dados da empresa e modelos; registar alterações relevantes e evitar fuga de dados entre organizações.

## Fase 8 — Orçamentação e operação comercial

Estado: **núcleo de cálculo e armazenamento de revisões integrados; interface e fluxo comercial completo ainda pendentes.** A PR #114 foi integrada em 2026-12-27 pelo commit `014891ba`. Inclui cálculos monetários determinísticos em unidades inteiras, quantidades em milésimos, descontos por linha e globais, IVA por linha, controlo de overflow, serialização JSON versionada e testes de arredondamento/distribuição. Inclui ainda dados do cliente, validade, condições de pagamento, exclusões, observações, estados comerciais e armazenamento append-only de revisões sequenciais, isolado por organização e protegido por SHA-256/QLockFile/QSaveFile. A CI Windows x64 da PR (run `52083279711`) passou; a validação pós-merge na main (run `52099610889`) está/ficou sujeita à execução própria da main.

- [ ] Criar interface do módulo de orçamentação, ligada ao projeto e à BOM, permitindo também orçamentos independentes. O modelo de domínio e o armazenamento de revisões estão integrados, mas ainda não existe o fluxo completo de edição na interface.
- [x] Sincronizar dados técnicos da BOM para linhas de orçamento de forma idempotente, preservando campos comerciais e linhas ausentes de BOM filtrada (PR #116; CI Windows x64 run `52135321426`). [ ] Completar a associação de referência, fabricante, custo/preço e proveniência/data dos preços, sem inventar dados ausentes.
- [ ] Distinguir custo de aquisição e preço de venda; configurar margens, descontos e arredondamentos sem alterar os dados técnicos do projeto.
- [ ] Adicionar mão de obra por função/tarefa ou horas, deslocações, serviços externos e outros custos.
- [ ] Configurar IVA e regras fiscais por orçamento, com totais líquidos, imposto e total final claramente discriminados.
- [x] Modelo e armazenamento append-only de revisões sequenciais, com estados rascunho/enviado/aprovado/recusado, dados do cliente e proteção de integridade por organização (PR #114). A interface de gestão e o bloqueio de transições comerciais inválidas ainda precisam de ser implementados.
- [ ] Gerar proposta PDF com identidade visual, dados da empresa/cliente, validade, condições de pagamento, exclusões e observações.
- [ ] Converter orçamento aprovado numa lista de trabalho e comparar valores previstos com custos reais, sem substituir a validação humana.

## Critério de fecho

Uma fase só é concluída quando todos os critérios aplicáveis têm implementação real, testes reproduzíveis, documentação e revisão de licenças. Itens por validar permanecem abertos.
