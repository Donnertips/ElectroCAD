# Plano de desenvolvimento

As fases são sequenciais. Uma fase só fecha depois de implementação, testes reproduzíveis e revisão técnica.

## Fase 0 — Fundação e auditoria

- [x] Repositório, baseline upstream e estratégia de branches identificados.
- [x] Auditoria documental inicial do projeto, dependências e principais famílias de licenças.
- [x] Build upstream limpo reproduzido em CI Windows.
- [ ] Na fase de distribuição, fixar versões MSYS2, auditar DLLs/runtime empacotados e gerar SBOM SPDX final.

## Fase 1 — Integração do motor CAD elétrico

Estado: **a integração nativa, a gestão de atribuições e a edição de ligações entre terminais reais estão integradas e validadas em CI Windows x64. O desenho QET continua a ser a fonte de verdade e o modelo ElectroCAD é uma projeção da topologia. A interface deteta atribuições que perderam continuidade e bloqueia operações quando os dados persistidos estão corrompidos (PR #55; run 49038229135). A reconciliação do snapshot persistido com a topologia nativa ao abrir a folha está integrada (PR #81; CI da PR run 49611354262, sucesso). O CI de integração da main para o commit 44b4719 terminou com sucesso (run 49631090634). Permanecem por implementar e validar a sincronização determinística em todos os ciclos de edição, migrações em projetos reais, deployment auditado, projetos reais de referência, ferramentas de desenho próprias e biblioteca IEC. A PR #83 acrescenta o adiamento determinístico das notificações de alteração da cena recebidas durante comandos nativos suspensos; a aplicação dos patches, compilação, testes, verificação do executável e auditoria direta de DLLs passaram no CI Windows x64 (run 49721333692; merge 6e74a8c). A PR #84 integrou a auditoria de imports DLL diretos no executável empacotado (run 49654998383; build da main run 49661798179).  A validação mais recente da PR #85 (Windows run 50375752996, commit c47c3c5) confirmou compilação concluída e descoberta de 332 testes. O CTest terminou com 4 suites falhadas: `tst_lazyfolios` (divergência no XML entre carregamento diferido e normal depois de editar), `tst_electrocad_model_roundtrip` (nó/modelo não recuperado em folhas vazias e round-trip não vazio divergente), `tst_duplicatelabels` (4 casos de tradução não encontram os `.qm`) e `tst_electrocad_topology_lifecycle` (notificação assíncrona verificada sem espera e UndoStack ainda não limpo no round-trip). Os outros 328 testes passaram. Os logs completos foram recuperados diretamente do job Windows; as correções da PR #88 cobrem a espera assíncrona, a inicialização de `DiagramView`, o UUID do fixture e a localização dos `.qm`, mas ainda não existe uma execução verde que as valide. A divergência `tst_lazyfolios` continua por diagnosticar. A PR #85 foi validada novamente no Windows no run 50474553151 (commit d6f4199): compilação concluída, mas CTest falhou em 3 executáveis de teste (modelo round-trip, traduções de `tst_duplicatelabels` e ciclo de vida da topologia); 310/313 testes passaram nesta execução. Os detalhes do log mostram que o round-trip falha ao não encontrar o nó `electrocad-model` em folha vazia, não recuperar o snapshot e divergir no modelo não vazio; os quatro casos de tradução falham ao carregar os `.qm`; o ciclo de vida falha na contagem de notificações e no estado limpo do QUndoStack. A PR #88 contém correções direcionadas a estes pontos (persistência antes do retorno de folha vazia, fixture/UUID, espera assíncrona, estado do undo stack e diretório de traduções), mas ainda não existe evidência de uma execução Windows com jobs e testes concluídos para o seu commit. O run 50528908572 associado ao commit `5407663` terminou com zero jobs, pelo que não conta como validação. A divergência `tst_lazyfolios` observada no run anterior 50375752996 continua por diagnosticar. A PR #86 acrescenta um smoke test do pacote fora do PATH MSYS2, mas o run `49908391863` falhou no passo de testes e saltou os passos de verificação do executável, instalação, smoke test e auditoria DLL; portanto não validou o arranque do pacote. Na PR #88, o HEAD `540766364ab18789aa1737d45df37a4688933043` não tem workflow run associado devolvido pela API de Actions; os runs anteriores da branch com zero jobs não contam como build/teste. Nenhuma destas PRs deve ser integrada antes de CI verde e revisão do diff.

- [x] Preferências de aparência ElectroCAD integradas na aplicação nativa: Claro (predefinido), Escuro e Automático/Windows, com persistência em QSettings; CI Windows x64 constrói, testa e empacota a aplicação (PR #66).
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
- [x] Teste de round-trip em disco de projeto não vazio com símbolos, terminais e condutor reais, confirmando a recuperação da topologia e dos UUIDs (PR #29, patch de integração 0006; CI Windows x64 aprovado).
- [ ] Migração/estabilidade dos IDs ElectroCAD em projetos reais existentes e compatibilidade entre versões.
- [ ] Deployment de Qt, recursos, traduções, elementos e modelos. O workflow instala o pacote e publica um artefacto de pré-visualização; a auditoria dos imports DLL diretos do executável está integrada (PR #84; run 49661798179), mas falta validação recursiva de dependências e arranque numa instalação Windows limpa.
- [ ] Abrir, guardar e exportar projetos de referência não vazios com testes de ida e volta. Matriz de cenários e critérios: [PHASE1_REFERENCE_PROJECT_VALIDATION.md](PHASE1_REFERENCE_PROJECT_VALIDATION.md).
- [ ] Editor unifilar/multifilar e experiência de desenho.
- [ ] Potenciais e continuidade elétrica, incluindo modelos funcionais validados de aparelhos.
- [ ] Identificação/numeração de condutores, referências cruzadas e diagnóstico.
- [x] Exportação de etiquetas/identificadores de circuitos em CSV, com validação e tratamento seguro de campos (PR #61; merge na main e CI Windows x64 aprovado, run 49143915512).
- [x] Persistência da opção explícita de neutro e respetiva exposição na interface/CSV, mantendo compatibilidade com projetos antigos (PRs #62 e #63; merges na main e CI Windows x64 aprovados, runs 49144313644 e 49144268460).
- [ ] Biblioteca IEC com proveniência e licenças verificadas.

## Fase 2 — Documentação e manuais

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

- [ ] API, base de dados, autenticação, permissões e auditoria.
- [ ] Sincronização, conflitos e cópias de segurança.

## Fase 7 — Qualidade e distribuição

- [ ] Testes de regressão completos e build Windows reproduzível.
- [ ] Deployment, instalador e atualização.
- [ ] Inventário de licenças, avisos e SBOM do pacote.
- [ ] Assinatura e verificação do artefacto, quando disponível.

## Critério de fecho

Uma fase só é concluída quando todos os critérios aplicáveis têm implementação real, testes reproduzíveis, documentação e revisão de licenças. Itens por validar permanecem abertos.
