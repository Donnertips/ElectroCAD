# Semântica de potenciais e comportamento dos aparelhos

## Objetivo

Definir a fronteira técnica entre a topologia de condutores, os potenciais do projeto e a continuidade interna dos aparelhos. A implementação deve aproveitar o motor QElectroTech e não criar uma segunda interpretação incompatível do esquema.

Este documento especifica o contrato de integração; não declara que a análise de potenciais ou a simulação de aparelhos esteja implementada no ElectroCAD.

## 1. Camadas e fontes de verdade

1. **Diagrama QElectroTech:** fonte de verdade para símbolos colocados, terminais, condutores, folhas, relatórios e junções.
2. **Potenciais QElectroTech:** usar a configuração nativa PotentialTypes, as fontes por terminal e os grupos calculados pela base de dados do projeto. Não reconstruir estes grupos com uma heurística paralela.
3. **Projeção ElectroCAD:** ElectricalModel continua a representar terminais reais e arestas explícitas de condutores. A projeção de potenciais deve referenciar os mesmos TerminalRef estáveis.
4. **Comportamento dos aparelhos:** camada separada, baseada em metadados explícitos de terminais/contactos e estados. Nunca inferir continuidade interna apenas porque dois terminais pertencem ao mesmo símbolo.

## 2. Potenciais nativos do QElectroTech

O baseline upstream fixado já contém:

- PotentialTypes::Mode::Off: mantém o comportamento legado, sem aplicar tipos aos condutores.
- PotentialTypes::Mode::PerWire: usa o tipo indicado em cada condutor.
- PotentialTypes::Mode::AtSource: propaga o tipo definido numa fonte de potencial por terminal; um tipo explícito no condutor tem prioridade.
- PotentialBond: declara pares de tipos intencionalmente unidos, para que uma união prevista pelo projeto não seja diagnosticada como incompatibilidade.
- projectDataBase::potentialGroupsOf(...): fornece os grupos de condutores que pertencem ao mesmo potencial, incluindo os caminhos nativos suportados através de relatórios e junções.

A propagação nativa descrita pelo upstream atravessa blocos de terminais e relatórios de folha. O próprio código assinala que atravessar outros aparelhos depende de ligações internas de dispositivos e não deve ser presumido.

**Importante:** o nome, cor e estilo de um tipo de potencial são atributos de classificação/desenho. Não provam, por si só, tensão nominal, frequência, fase, polaridade, referência de terra ou capacidade de corrente. Esses dados só podem ser apresentados como grandezas elétricas quando existirem propriedades explícitas e validadas.

## 3. Projeção para o ElectroCAD

A integração futura deve:

- obter os grupos a partir da API nativa do projeto, no mesmo baseline QET usado pela CI;
- mapear cada terminal do grupo para TerminalRef por UUID estável do elemento e do terminal;
- manter separados o ID do grupo topológico, o identificador do potencial e o nome visual do tipo;
- preservar grupos sem tipo conhecido e tipos desconhecidos, sem os converter em valores por defeito;
- refletir alterações de condutores, fontes, tipos, bonds, relatórios e junções depois da fronteira transacional do editor;
- atualizar e desfazer a projeção no mesmo ciclo do QUndoStack nativo;
- manter a persistência ElectroCAD como snapshot verificável, nunca como autoridade concorrente sobre o diagrama.

Se a API nativa não conseguir resolver um grupo, o resultado deve ser marcado como desconhecido/incompleto. Não inventar uma ligação nem assumir que dois terminais têm o mesmo potencial.

## 4. Diagnóstico de potenciais

O diagnóstico deve distinguir:

- tipo não atribuído;
- tipo desconhecido ou removido da configuração;
- vários tipos no mesmo grupo;
- união explicitamente permitida por PotentialBond;
- união não declarada, potencialmente incompatível;
- grupo sem origem conhecida.

Um PotentialBond é uma declaração de intenção do projeto, não uma prova de que a ligação física é segura. O diagnóstico deve mostrar os nomes envolvidos e a origem da informação. Não pode transformar cores em valores de tensão nem declarar conformidade normativa.

## 5. Comportamento interno dos aparelhos

A continuidade através de um aparelho exige uma definição explícita por dispositivo e por estado. A camada futura deve suportar, pelo menos:

- **Passagem permanente:** terminais que a definição técnica declara internamente ligados em todos os estados.
- **Contacto normalmente aberto (NA):** aberto em repouso; só conduz quando o estado de comando válido o fecha.
- **Contacto normalmente fechado (NF):** fechado em repouso; abre quando o estado de comando válido o altera.
- **Contacto comutado:** relações mutuamente exclusivas entre comum, NA e NF.
- **Bobina/atuador:** identidade e relação explícita com os contactos comandados; a presença de uma bobina no desenho não significa que esteja energizada.
- **Dispositivo desconhecido:** sem inferência de continuidade interna.

Cada relação deve referenciar UUIDs de terminais, origem/licença do metadado, tipo de comportamento e estado aplicado. Um estado pode ser Desconhecido, Repouso ou Atuado; o estado desconhecido nunca deve conduzir por defeito.

A primeira entrega não deve simular corrente, tensão ou proteção. Deve apenas permitir determinar conectividade lógica quando a definição e o estado são conhecidos. Uma futura simulação elétrica exige modelos adicionais e validação independente.

## 6. Testes obrigatórios

### Potenciais

- modo Off mantém a compatibilidade de projetos antigos;
- modo PerWire respeita o tipo explícito de cada condutor;
- modo AtSource propaga fontes pelos grupos nativos;
- tipo explícito no condutor prevalece sobre a fonte, conforme QET;
- terminal block e relatório de folha preservam a propagação;
- bonds simétricos são reconhecidos e não geram falso conflito;
- tipos desconhecidos e grupos sem fonte permanecem explícitos;
- alterações, undo/redo e guardar/fechar/reabrir mantêm o mesmo resultado.

### Aparelhos

- passagem permanente só existe quando declarada;
- NA conduz apenas no estado Atuado;
- NF conduz apenas no estado Repouso;
- contacto comutado nunca fecha simultaneamente caminhos incompatíveis;
- bobina e contactos são associados por IDs estáveis, não por proximidade gráfica;
- aparelho sem metadados não cria continuidade;
- alteração de estado atualiza os diagnósticos e pode ser desfeita;
- substituir uma definição preserva a identidade dos terminais e invalida relações que deixaram de existir.

## 7. Critérios de aceitação

A integração só pode ser considerada concluída quando:

1. os grupos de potenciais ElectroCAD coincidem com os resultados da API nativa QET nos mesmos projetos de referência;
2. a projeção mantém UUIDs e é determinística após guardar/reabrir;
3. os diagnósticos respeitam bonds e distinguem desconhecido de incompatível;
4. nenhuma continuidade interna é inferida sem metadados explícitos;
5. os estados NA/NF/comutados têm testes unitários e de integração;
6. undo/redo, persistência e CI Windows x64 passam;
7. os projetos de referência incluem alimentação AC, circuitos 24 VDC, PE, neutro, fontes múltiplas e dispositivos com contactos.

Até existir essa evidência, potenciais e comportamento interno dos aparelhos permanecem por validar na Fase 1.
