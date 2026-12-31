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

### Inventário reproduzível QET

O PR #156 adicionou o gerador `ci/audit_element_library.py`, testes automatizados e o workflow `.github/workflows/qet-element-inventory.yml`. O inventário é calculado sobre o commit fixado acima, e cada registo contém caminho, SHA-256, categoria, estado inicial `draft`, nomes/locales, quantidade e UUIDs de terminais, metadados declarados de autor/licença e estado de parsing XML.

A execução de CI do inventário encontrou **9 028 elementos**, **9 028 XML válidos**, **0 erros de parsing** e **45 185 terminais**; os **3 testes** do gerador passaram. O relatório declara explicitamente `iec_conformity: not_assessed` e `redistribution_approval: not_assessed_per_element`. Este artefacto torna a auditoria rastreável, mas não valida tecnicamente nem juridicamente cada símbolo.

## Fonte de referência Siemens / Capital X Panel Designer

Em 2026-12-31 foi acrescentada como referência externa o catálogo [IEC Symbols — Capital X Panel Designer](https://symbols.radicasoftware.com/225/iec-symbols), disponibilizado pela plataforma Capital X Panel Designer, associada à Siemens. O catálogo é útil como referência de nomenclatura, famílias funcionais e comparação visual de símbolos elétricos (por exemplo, proteção, seccionamento, contactores, relés, motores, transformadores, PLC, sensores, botões e bornes).

**Classificação da fonte no ElectroCAD:**
- Tipo: catálogo externo de referência técnica/visual.
- Finalidade autorizada neste projeto: consultar a organização, comparar representações e identificar lacunas na biblioteca própria.
- Proveniência de ficheiros individuais: não recolhida nem arquivada.
- Licença de incorporação/redistribuição dos ficheiros: **não verificada**.
- Estado de conformidade IEC de qualquer símbolo copiado: **não avaliado**.
- Estado de integração de ativos Siemens/Radica no instalador: **não autorizado / não incluído** até existir evidência expressa dos direitos aplicáveis.

A descrição pública do catálogo e a disponibilização de formatos de exportação não são, por si só, uma licença para redistribuir os ficheiros em software de terceiros. Assim, o ElectroCAD usará o catálogo como referência para desenvolver símbolos originais, com geometria e semântica próprias, ou só incorporará ficheiros de origem se os termos/licença aplicáveis autorizarem expressamente esse uso e distribuição.

A referência Siemens/Radica não substitui a verificação contra a edição aplicável da IEC 60617. Uma designação comercial ou a presença num catálogo apresentado como IEC não constitui, isoladamente, prova de conformidade normativa.

## Próximos entregáveis técnicos

1. Acrescentar ao inventário um registo separado para cada fonte externa consultada, sem misturar referências visuais com ativos redistribuíveis.
2. Selecionar um conjunto inicial de símbolos prioritários (proteções, contactores, relés, motores, transformadores, PLC, sensores, botões e bornes).
3. Criar desenhos originais ElectroCAD para os símbolos cuja origem/licença não autorize redistribuição, com IDs de terminal estáveis e semântica elétrica explícita.
4. Rever cada símbolo contra documentação normativa aplicável e registar a edição/figura apenas quando efetivamente consultada.
5. Manter a biblioteca e os respetivos relatórios com estados distintos para revisão técnica, licença e aprovação para distribuição.
