# ElectroCAD

Plataforma CAD elétrica para documentação, engenharia e projeto de quadros elétricos.

## Objetivo

O ElectroCAD será desenvolvido a partir de uma auditoria e adaptação do QElectroTech, complementado por módulos próprios. A reutilização fica condicionada à confirmação da licença da versão escolhida, das dependências e das coleções de elementos.

## Estado

**Integração inicial validada em CI Windows x64.** O núcleo C++ de terminais, ligações e redes, o adaptador de topologia do diagrama, a persistência XML e os testes de ciclo de vida compilam e passam na pipeline de integração. O executável QElectroTech integrado é verificado no CI; ainda não existe um instalador ElectroCAD pronto para distribuição. A integração de edição, sincronização bidirecional e migrações do modelo continua em desenvolvimento.

## Arquitetura prevista

- Motor CAD: QElectroTech (C++ / Qt), com commit fixado e estratégia de integração documentada.
- Módulos próprios: engenharia elétrica, equipamentos, bornes/cablagem, layout, documentação e gestão.
- Objetivo de produto: uma única aplicação integrada, não um conjunto de programas separados.
- Dados de projeto: preservar compatibilidade e definir migrações antes de alterar formatos existentes.
- Plataforma alvo inicial: Windows 64-bit.

## Pré-visualização Windows

O workflow de integração prepara um pacote Windows x64 portátil, com executável, bibliotecas Qt e recursos do QElectroTech. Quando a validação terminar com sucesso, o pacote ficará disponível no separador **Actions**, no artefacto `ElectroCAD-Windows-x64-preview` do workflow correspondente.

Esta pré-visualização permite testar o motor de desenho integrado. Ainda não representa a versão final da interface ElectroCAD nem um instalador de produção. Os módulos próprios de engenharia continuam em integração.

## Documentação

- [Auditoria técnica do QElectroTech](docs/QELECTROTECH_AUDIT.md)
- [Baseline upstream e commits fixados](docs/UPSTREAM_BASELINE.md)
- [Estratégia de integração](docs/INTEGRATION_STRATEGY.md)
- [Workflow de compilação de referência](.github/workflows/qelectrotech-upstream-build.yml)
- [Arquitetura](docs/ARCHITECTURE.md)
- [Plano de desenvolvimento](docs/ROADMAP.md)
- [Política de branches, versões e releases](docs/RELEASE_POLICY.md)
- [Avisos de terceiros e licenças](THIRD_PARTY_NOTICES.md)
- [Ambiente Windows](build-windows/README.md)
- [Plano de teste piloto no terreno — 4 de janeiro de 2027](docs/PILOT_FIELD_TEST_PLAN.md)

## Princípios

1. Não apresentar símbolos genéricos como símbolos IEC validados.
2. Não inventar dados técnicos de fabricantes.
3. Não declarar conformidade normativa automática sem validação técnica.
4. Preservar avisos de copyright e cumprir as licenças de todo o código e conteúdo reutilizado.
5. Marcar funcionalidades como concluídas apenas depois de testes reproduzíveis.

## Distribuição

As condições de distribuição dependem das licenças efetivamente incorporadas. Consultar os avisos de terceiros antes de distribuir binários ou código-fonte.
