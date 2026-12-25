# Auditoria de branches da Fase 1 — 2026-12-24

Base da auditoria: `main` em `95b5d8f4b4491e5ee81e279def7711a620506124`.

## Resultado confirmado na main

- PR #94 integrada em 2026-12-24; CI Windows x64 run `51520451394` passou em 332/332 testes, instalação do pacote e auditoria dos imports DLL diretos.
- PR #96 fechada sem merge: a normalização lazy/eager foi incorporada pela PR #94.
- PR #97 integrada.
- PR #90 integrada anteriormente.
- Não reimplementar Undo/Redo nativo nem a persistência já coberta por estas integrações.

## Branches de funcionalidades comparadas com main

| Branch | HEAD | Ahead | Behind | Ficheiros alterados no diff | Decisão |
|---|---|---:|---:|---|---|
| `feature/phase1-bidirectional-model-sync` | `ec2b63cddf8ab6976a79473a109bd1377a67f228` | 3 | 130 | `electricalmodel.cpp/.h`, testes | Não integrar diretamente; branch antiga e divergente. Rever semanticamente contra o modelo já integrado antes de aproveitar algo. |
| `feature/phase1-editor-model-commands` | `0831aaa9eed0d3d35de9fd33749a05023cb68e9f` | 24 | 125 | workflow, README, patches e `editorcommandbridge.cpp/.h` | Não integrar diretamente; pode conter implementação anterior à ponte/sessão já integrada. Comparar por função e portar apenas lacunas comprovadas. |
| `feature/phase1-usable-windows-build` | `6adf215f86c2b48b6590bfaeff4c83df5318178b` | 8 | 129 | workflow, patches e ponte de comandos | Não integrar diretamente; o seu trabalho de build antecede a integração de persistência e a CI atual. |

Os valores ahead/behind foram obtidos por comparação direta de cada HEAD com a main, não por estimativa. Uma branch muito atrás pode conter alterações úteis, mas não constitui trabalho atual pronto para merge.

## PRs antigas de CI reavaliadas

- #85 — fechada sem merge em 2026-12-24. A proteção de descoberta CTest já está presente no workflow da main e foi validada com 332/332 testes no run `51542636857`. A branch antiga estava 77 commits atrás.
- #86 — fechada sem merge em 2026-12-24. O smoke test não chegou a executar na branch antiga porque CTest falhou antes. A lógica de smoke test foi portada para a PR #99, sobre a linha atual, e será validada no mesmo run que a auditoria recursiva.
- #99 — aberta; o run `51567955518` passou build, 332/332 testes, instalação e auditoria recursiva (60 PE, 59 DLLs, zero missing/duplicates/scan errors), mas antecede o smoke test. O run `51568704121` passou build, testes e instalação, mas foi cancelado no passo de smoke test; o job foi reexecutado. O arranque isolado ainda não está validado.
- #89 — documentação antiga: o comentário mais recente indica que o conteúdo ficou obsoleto após a PR #94; não usar como fonte do estado atual.

## Próximas tarefas independentes recomendadas

1. Concluir a validação do pacote Windows com auditoria recursiva de DLLs e execução real do binário fora do PATH MSYS2 (PR #99).
2. Criar/validar fixtures de projetos QET de referência com proveniência/licença e testes de abrir, guardar, reabrir e exportar.
3. Fechar os casos de sincronização ainda não cobertos: movimentos/alterações de terminais, Undo/Redo externo, operações concorrentes de cena e estabilidade de identidade em projetos legados.
4. Só depois avançar com editor unifilar/multifilar, numeração, potenciais e biblioteca IEC.

## Critério de segurança

Nenhuma branch antiga foi merged ou cherry-picked nesta auditoria. Qualquer código portado deve ser revisto contra a main atual, ter testes específicos e passar CI Windows x64 antes de merge.
