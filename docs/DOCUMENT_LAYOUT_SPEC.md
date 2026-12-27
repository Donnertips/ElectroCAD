# Especificação de composição dos documentos ElectroCAD

Estado: especificação funcional para orientar a implementação dos layouts por tipo documental. Não declara que os layouts finais estejam implementados.

## Princípios comuns

- A emissão parte sempre de um `DocumentSnapshot` imutável: identidade da empresa, modelo/revisão, conteúdo e data de emissão ficam congelados.
- O perfil da empresa fornece identidade (logótipo, nome, dados legais, contactos e cores); o tipo documental controla estrutura, campos, tabelas e paginação.
- A identidade visual comum usa azul-marinho, branco e amarelo, mas não força o mesmo desenho de página em documentos comerciais e técnicos.
- Não inventar campos, preços, características, referências normativas ou resultados de cálculo. Dados em falta ficam assinalados como não fornecidos ou são omitidos conforme a regra do campo.
- PDFs devem manter texto pesquisável, vetores sempre que possível, fontes legíveis e margens de impressão.
- Cabeçalho/rodapé e identificação da empresa não podem ocultar avisos técnicos, limitações, revisões ou informação obrigatória.
- Cada página deve ter identificação documental e paginação. Tabelas não devem dividir uma linha entre páginas; cabeçalhos de tabela repetem-se após quebra.
- A exportação deve falhar de forma explícita perante dados inválidos, imagem de logótipo ilegível ou configuração de página inválida, sem deixar um PDF parcial apresentado como concluído.

## 1. Orçamento comercial

Objetivo: proposta comercial clara, destinada ao cliente, sem misturar detalhes internos de engenharia.

**Hierarquia da página**
1. Identidade da empresa e título ORÇAMENTO.
2. Número, data de emissão, validade e estado/revisão.
3. Identificação do cliente e morada de faturação/obra, quando fornecidas.
4. Tabela comercial: referência, descrição, quantidade, unidade, preço unitário, desconto, IVA e total.
5. Resumo financeiro: subtotal, descontos, base tributável por taxa, IVA e total a pagar.
6. Condições de pagamento, prazo/validade, exclusões e observações.
7. Assinatura/aceitação, quando configurada.

**Regras**
- Distinguir custo interno de aquisição e preço de venda; nunca exportar custo/margem interna no orçamento do cliente.
- Valores em EUR com duas casas decimais; quantidades seguem a precisão do modelo.
- Não agregar linhas com taxas de IVA ou condições diferentes.
- Linhas longas podem continuar noutra página, mas a linha deve permanecer inteira.
- O resumo financeiro e condições finais devem ficar juntos; se não couberem, começar uma página final própria.

## 2. Esquema elétrico

Objetivo: documento técnico de desenho, não uma proposta comercial.

**Hierarquia**
1. Folha de rosto/identificação do projeto, máquina/quadro, cliente, autor, revisão e data.
2. Área de desenho com moldura, grelha, coordenadas e legenda técnica.
3. Identificação de folha, número de página e referências cruzadas.
4. Legenda de símbolos, convenções e notas específicas do projeto.

**Regras**
- O desenho deve conservar proporções, espessuras, alinhamento e legibilidade; não reduzir automaticamente abaixo de um limite legível para caber numa página.
- Suportar A4/A3 e orientação escolhida, com mosaico de páginas quando a escala exigir.
- Não substituir símbolos, designações, referências cruzadas ou avisos do projeto por texto genérico.
- A capa e o índice são folhas próprias; não devem ser simulados como campos no corpo do esquema.
- Multifilar e unifilar são representações distintas e devem manter a topologia e identificadores do projeto.

## 3. Capa de projeto

- Identificação da empresa e cliente.
- Nome do projeto/máquina/quadro, código, revisão e data.
- Fotografia/ilustração do equipamento apenas quando fornecida e autorizada.
- Autor, verificador e aprovador quando preenchidos.
- Sem valores comerciais ou cálculos não solicitados.

## 4. Lista de materiais (BOM)

- Tabela técnica com categoria, referência, fabricante, descrição, quantidade, unidade e circuitos associados, quando existirem.
- Separar materiais, cabos, proteções, cargas e acessórios por categoria.
- Preços só aparecem numa versão explicitamente comercial e com proveniência/data; a BOM técnica não inventa preços.
- Repetir cabeçalho da tabela e preservar linhas em quebras de página.

## 5. Relatório técnico

- Objetivo/âmbito, projeto e revisão.
- Dados de entrada, hipóteses, métodos e referências normativas com edição identificada.
- Resultados com unidades, limites e avisos.
- Distinguir claramente verificações executadas, não verificadas e dados em falta.
- Não afirmar conformidade ou certificação automática quando o cálculo ou validação não a suporta.

## 6. Layout do quadro

- Vista física com escala, dimensões, calhas DIN, canaletas e referências dos equipamentos.
- Legenda de componentes e notas de montagem.
- Mostrar avisos de colisão, espaço, ventilação ou temperatura apenas quando calculados por regras validadas.
- Não converter automaticamente o esquema elétrico em layout físico sem mapeamento confirmado.

## Critérios de aceitação da implementação

- Testes separados por tipo documental: orçamento, esquema, capa, BOM, relatório e layout.
- Testes de PDF multipágina com repetição de cabeçalhos/rodapés e sem cortar linhas de tabelas.
- Testes de A4/A3, vertical/horizontal, logótipo opcional e campos opcionais ausentes.
- Teste de snapshot: alterar o perfil depois da emissão não altera o PDF reexportado a partir do snapshot.
- Teste de conteúdo: texto essencial é pesquisável e os campos comerciais/técnicos aparecem apenas no documento correto.
- Testes com textos longos, caracteres portugueses, valores monetários, tabelas vazias e dados inválidos.
- Comparação visual de PDFs de referência antes de declarar um layout aprovado.

## Sequência recomendada

1. Separar renderizadores por tipo mantendo um ponto de entrada comum.
2. Corrigir paginação, cabeçalhos repetidos e tabelas.
3. Implementar primeiro o orçamento comercial, ligado ao modelo de orçamento e às revisões.
4. Implementar dossier técnico: capa, índice e folhas de esquema.
5. Implementar BOM, relatório e layout físico, cada um com dados e validações próprios.
