# Ambiente de compilação Windows

## Objetivo

Reproduzir de forma controlada a compilação do QElectroTech selecionado e integrar os módulos ElectroCAD na aplicação nativa.

## Baseline de referência

- Repositório upstream: https://github.com/qelectrotech/qelectrotech-source-mirror
- Commit: `b49ce16c42b99e458e38935f39b919d56582e54e`
- Toolchain: Windows x64, MSYS2 UCRT64, MinGW-w64 GCC, CMake, Ninja e Qt 6.
- Ver [baseline e evidência CI](../docs/UPSTREAM_BASELINE.md).

## Workflow de integração

O workflow [qelectrotech-upstream-build.yml](../.github/workflows/qelectrotech-upstream-build.yml):

1. obtém o commit upstream fixado e os submódulos recursivos;
2. instala dependências Qt/MSYS2;
3. aplica os patches de integração ElectroCAD;
4. configura e compila a aplicação integrada;
5. executa os testes CTest;
6. verifica o executável e instala o pacote Windows;
7. publica o artefacto `ElectroCAD-Windows-x64-preview` e os registos de versões dos pacotes.

A integração da reconciliação do snapshot persistido com a topologia nativa foi validada no workflow Windows x64 da PR #81 (run [49611354262](https://github.com/Donnertips/ElectroCAD/actions/runs/49611354262), conclusão `success`). O commit correspondente foi integrado na `main` como `44b4719b66802a1f44526481c032ea23f8a28011`. O workflow de `push` da main para esse commit (run [49631090634](https://github.com/Donnertips/ElectroCAD/actions/runs/49631090634)) estava ainda em execução na última consulta; não deve ser considerado aprovado até terminar.

## Toolchain de referência

A pipeline usa:
- Windows runner;
- MSYS2 UCRT64;
- MinGW-w64 GCC;
- Qt 6, incluindo QtPdf, Qt Declarative e Qt SVG;
- KF6 CoreAddons e WidgetsAddons;
- SQLite3;
- CMake e Ninja;
- hidapi.

O workflow regista as versões dos pacotes instalados em `msys2-packages.txt`. A toolchain continua a usar atualizações MSYS2 e ainda não está totalmente fixada para builds de release.

## O que está validado e o que falta

**Validado em CI Windows x64:** checkout do baseline, aplicação dos patches, configuração CMake, compilação, testes automatizados, verificação do executável e criação do pacote de pré-visualização.

**Ainda por validar antes de distribuição:** auditoria de todas as DLLs/runtime e plugins Qt efetivamente empacotados, arranque e operação numa instalação Windows limpa, hash/SBOM final, assinatura e instalador de produção.

O artefacto de pré-visualização é um pacote de integração para testes. Não é ainda um instalador de produção nem uma release estável do ElectroCAD. Consultar [política de releases](../docs/RELEASE_POLICY.md).
