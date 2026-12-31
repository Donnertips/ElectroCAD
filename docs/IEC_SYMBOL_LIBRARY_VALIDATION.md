# Validação da biblioteca de símbolos IEC — Fase 1

## Objetivo e limite

Definir um processo verificável para aceitar símbolos elétricos na biblioteca ElectroCAD. A presença de um símbolo visualmente semelhante a uma representação IEC não demonstra, por si só, conformidade normativa nem autorização para redistribuição.

Esta especificação é um critério de engenharia e proveniência. Não declara a biblioteca atual conforme, não substitui a consulta das edições aplicáveis das normas IEC/EN e não concede direitos de reprodução de símbolos, desenhos ou documentação de terceiros.

## Registo obrigatório por símbolo

Cada símbolo integrado ou distribuído deve ter um registo de proveniência associado, com os campos seguintes:

| Campo | Obrigatório | Regra |
|---|---|---|
| `symbol_id` | Sim | Identificador interno estável e único; não reutilizar após remoção. |
| `display_name` | Sim | Designação funcional inequívoca em PT e, quando disponível, EN. |
| `category` | Sim | Aparelho, proteção, comando, sensor, borne, ligação ou outra categoria controlada. |
| `standard_reference` | Sim | Norma e parte/cláusula/figura relevantes, quando efetivamente verificadas; nunca inferir uma referência. |
| `standard_edition` | Sim | Edição/ano consultado ou estado explícito `not_verified`. |
| `source_name` | Sim | Autor, organização, fabricante ou biblioteca de origem. |
| `source_uri` | Sim | URL ou referência documental rastreável; usar `internal_original` apenas para desenho original ElectroCAD. |
| `license_expression` | Sim | Identificador SPDX válido, `LicenseRef-...` com texto incluído, ou `NOASSERTION` enquanto não estiver verificado. |
| `permission_evidence` | Condicional | Referência à autorização/licença quando a redistribuição não estiver coberta por licença aberta identificável. |
| `source_sha256` | Sim | SHA-256 do ficheiro de origem arquivado ou do artefacto original controlado. |
| `reviewed_on` | Sim | Data da última revisão de proveniência e técnica. |
| `reviewer` | Sim | Responsável pela revisão técnica/documental. |
| `transformation_notes` | Sim | Alterações feitas ao desenho de origem; usar `none` se não existirem. |

Um símbolo sem licença confirmada pode ser usado apenas em ambiente de desenvolvimento quando permitido pelos termos de origem; não pode ser marcado como redistribuível. `NOASSERTION` não equivale a licença aberta nem a autorização.

## Verificação técnica mínima

A revisão de cada símbolo deve confirmar e registar:

1. **Identidade funcional:** a representação corresponde ao aparelho/função descritos; nomes e variantes não são confundidos.
2. **Terminais:** quantidade, identificadores, polaridade e função de cada terminal são explícitos e coerentes com a definição.
3. **Conectividade:** pontos de ligação estão exatamente nas coordenadas previstas; cruzamentos gráficos não criam ligações implícitas.
4. **Orientação:** rotação e espelhamento preservam a identidade e a semântica dos terminais.
5. **Atributos:** designação, referência, fabricante e propriedades elétricas são dados separados da geometria do símbolo.
6. **Variantes:** contactos, bobinas, polos e acessórios relacionados mantêm referências cruzadas consistentes.
7. **Apresentação:** escala, grelha, alinhamento, espessuras e legibilidade são revistos em impressão e no editor.
8. **Idioma:** designações PT/EN não alteram a identidade técnica do símbolo.

A verificação normativa deve ser feita contra a edição aplicável da fonte normativa licenciada/consultável. Uma revisão visual ou um teste de conectividade não autoriza declarar conformidade IEC.

## Testes automatizáveis da biblioteca

O conjunto de testes deve evoluir para verificar, pelo menos:

- unicidade e estabilidade de `symbol_id`;
- presença dos campos de proveniência obrigatórios;
- validade sintática da expressão SPDX e existência de todos os `LicenseRef` referenciados;
- rejeição de símbolos distribuíveis com licença `NOASSERTION` ou evidência de permissão em falta;
- terminais únicos por símbolo e identificadores não vazios;
- coordenadas de conexão válidas e pontos de ligação sobre a geometria de terminal esperada;
- round-trip de carregar/guardar sem perda de IDs, terminais ou atributos;
- rotação/espelhamento sem troca de identidade dos terminais;
- renderização de preview e exportação em escala de impressão;
- comparação de fixtures aprovadas com hashes e proveniência registados.

Os testes geométricos não substituem a revisão normativa humana. Os testes de proveniência não constituem aconselhamento jurídico.

## Fluxo de aprovação

1. Adicionar o símbolo numa branch isolada e incluir o registo de proveniência.
2. Anexar a fonte original, hash e evidência da licença/permite redistribuição.
3. Fazer revisão técnica dos terminais, conectividade, variantes e orientação.
4. Executar testes automatizados e verificar a renderização no editor e no PDF.
5. Obter revisão de uma segunda pessoa para símbolos de proteção, comando, segurança ou medição.
6. Marcar o estado como `draft`, `technically_reviewed`, `license_verified` ou `approved_for_distribution`. Não saltar estados.
7. Registar no roadmap a evidência concreta (commit, teste e CI Windows x64).

## Estados e critério de aceitação

| Estado | Significado |
|---|---|
| `draft` | Registo incompleto; não usar em projetos de referência. |
| `technically_reviewed` | Geometria, terminais e semântica revistos; licença ainda pode estar pendente. |
| `license_verified` | Direitos de uso/redistribuição documentados; revisão técnica ainda pode estar pendente. |
| `approved_for_distribution` | Revisões técnica e de licença concluídas e testes aplicáveis aprovados. |

A biblioteca IEC só pode ser considerada validada para uma versão concreta quando todos os símbolos distribuídos tiverem proveniência, direitos de redistribuição verificados, revisão técnica registada e testes automatizados aprovados em CI Windows x64. Símbolos pendentes devem permanecer identificados e não podem ser apresentados como conformes ou aprovados.

## Relação com a Fase 1

Esta especificação cria os critérios de aceitação para a biblioteca IEC. A implementação do manifesto, a auditoria símbolo a símbolo, a verificação de licenças e a cobertura de testes continuam pendentes até serem entregues e validadas. Não fecha o item da biblioteca IEC no roadmap.
## Auditoria documental da coleção QET fixada — 2026-12-31

Foi consultada diretamente a árvore Git do submódulo `elements` no commit fixado `661f5e9ce5caa76277cafd3ebf0e0320fc4af229`, correspondente ao repositório [qelectrotech-elements](https://github.com/qelectrotech/qelectrotech-elements).

- Ficheiros `.elmt` encontrados na árvore: **9 028**.
- Ficheiros sob `10_electric/`: **7 192**. Este número identifica a família de diretórios elétricos, não a quantidade de símbolos IEC validados.
- `ELEMENTS.LICENSE`: blob Git `ed97f9c283ae6353c78e0cc5b3c798ea732f2d3b` (14 611 bytes).
- A licença declara que usar, editar e integrar os elementos em esquemas elétricos é permitido sem condição. A redistribuição da coleção, ou de parte dela, fora de um esquema elétrico fica sujeita à atribuição CC BY 3.0. O ficheiro também proíbe o uso dos elementos como dados de amostra para construir modelos de aprendizagem automática.
- A licença da coleção **não** demonstra conformidade com IEC 60617, nem concede direitos sobre conteúdo normativo IEC de terceiros.

Esta verificação confirma a proveniência e as condições gerais da coleção QET fixada. Não é uma auditoria símbolo a símbolo: não foram verificados individualmente os terminais, geometria, função, referências normativas, variantes ou hashes de cada elemento. Também não foi demonstrado que todos os elementos da pasta `10_electric/` correspondem a símbolos IEC. Por isso, a coleção QET não deve ser apresentada como biblioteca IEC validada.

### Próximo entregável técnico

Criar um manifesto de inventário reproduzível sobre o submódulo fixado, com caminho, hash SHA-256, categoria, estado de revisão e proveniência/licença herdada. Separar explicitamente:
- elementos QET de origem, cuja licença permite integração em esquemas;
- símbolos originais ElectroCAD, com autoria interna e registo próprio;
- símbolos de fabricantes, sujeitos às respetivas permissões;
- conteúdo normativo IEC, apenas quando exista evidência adequada de acesso e direitos.

A aprovação para distribuição deve continuar a ser atribuída por símbolo, nunca por extensão da licença da coleção inteira.
