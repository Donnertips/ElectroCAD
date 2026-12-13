# Benchmark funcional — SEE Electrical

## Objetivo

Usar funcionalidades publicamente documentadas do SEE Electrical como referência de produto para orientar o ElectroCAD. O objetivo é reproduzir capacidades e fluxos de trabalho através de implementação própria, não copiar código, interface, símbolos, bases de dados, documentação protegida ou conteúdo licenciado de terceiros.

O ElectroCAD deve manter uma única aplicação integrada baseada no motor QElectroTech, respeitar as licenças aplicáveis e validar tecnicamente cada funcionalidade antes de a apresentar como concluída.

## Princípios de produto

1. O esquema e o modelo elétrico devem manter-se coerentes; alterações gráficas não podem deixar listas, bornes ou relatórios desatualizados.
2. Os dados devem ser introduzidos uma vez e reutilizados em esquemas, layout, etiquetas, listas e documentação.
3. Automatização deve ser previsível, configurável e reversível; renumerações e operações em massa devem ter pré-visualização e undo seguro.
4. Cada componente deve ter identidade estável, fabricante, referência comercial, características, terminais, contactos e proveniência dos dados.
5. Regras IEC/EN e práticas portuguesas devem ser parametrizadas e verificadas; não declarar conformidade automática sem evidência.
6. Projetos antigos devem continuar a abrir através de migrações explícitas e testes de ida e volta.
7. Funcionalidades incompletas devem ser claramente identificadas, sem gerar documentação enganadora.

## Matriz de capacidades a desenvolver

| Área | Capacidade de referência | Resultado esperado no ElectroCAD | Prioridade |
|---|---|---|---|
| Editor | Esquemas multifilares e unifilares | Ferramentas de desenho, grelha, alinhamento, ligações ortogonais e edição consistente | P0 |
| Identificação | Numeração automática de componentes, fios, cabos e bornes | Regras configuráveis por projeto, página, função/localização e tipo de circuito; bloqueio de identificadores manuais | P0 |
| Referências cruzadas | Associação bobina/contactos e navegação entre representações | Atualização automática, validação de contactos disponíveis e navegação ida/volta | P0 |
| Conectividade | Verificação de ligações, terminais abertos e inconsistências | Diagnóstico em tempo real, erros acionáveis e validação topológica sem inferências não comprovadas | P0 |
| Relatórios | BOM, dispositivos, fios, cabos, contactos, PLC I/O e documentos | Listas filtráveis, ordenáveis, exportáveis para CSV/XLSX/PDF e ligadas ao modelo | P0 |
| Bornes | Réguas, níveis, pontes, acessórios e planos gráficos | Mapeamento lógico-físico, numeração, deteção de pontes e sincronização com esquema | P1 |
| Cabos | Cabos multicondutores, veias, cores, secções e ligações | Definição de cabos, reservas, origem/destino e listas de cablagem | P1 |
| PLC | Racks, cartões, canais, endereços e sinais | Editor de configuração, associação a símbolos e geração de folhas/listas I/O | P1 |
| Equipamentos | Catálogo multi-fabricante e seleção técnica | Base extensível com referências, características verificáveis, fichas técnicas e origem/licença | P1 |
| Layout 2D | Placa, calhas DIN, canaletas e equipamentos | Dimensões reais, encaixe, espaçamentos, colisões e ligação bidirecional ao esquema | P1 |
| Documentação | Modelos, capas, índices, revisões e PDF navegável | Dossier completo com marcadores, hiperligações, relatórios e histórico de revisão | P1 |
| Variantes | Opções e configurações alternativas | Gestão explícita de variantes sem duplicação descontrolada de projetos | P2 |
| Revisões | Comparação de versões e alterações | Comparação gráfica/dados, comentários e relatório de diferenças | P2 |
| Engenharia 3D | Montagem, encaminhamento e comprimentos de fios | 3D apenas depois de layout 2D e dados geométricos estarem validados | P3 |
| Fabrico | Listas de corte, montagem e preparação de cablagem | Saídas consistentes para produção e, futuramente, máquinas compatíveis | P3 |
| Colaboração | Multiutilizador, permissões e sincronização | Só depois de persistência local, migrações e controlo de conflitos estarem sólidos | P3 |

P0 = capacidades essenciais para um editor elétrico fiável; P1 = produtividade e documentação de produção; P2 = gestão avançada de projetos; P3 = fabrico e colaboração avançados.

## Sequência recomendada

### A. Fechar a fundação da Fase 1

- Garantir sincronização determinística entre diagrama QET e modelo ElectroCAD.
- Resolver a semântica de falhas de persistência no Undo/Redo sem quebrar o histórico nativo.
- Validar abrir, editar, guardar, fechar e reabrir projetos reais não vazios.
- Concluir deployment de recursos, traduções, elementos e modelos.
- Definir e testar o contrato de dados de terminais, condutores, potenciais e continuidade.
- Preparar biblioteca IEC com proveniência, direitos de utilização e estado de validação.

### B. Tornar o esquema verdadeiramente inteligente

- Identificadores automáticos e configuráveis para componentes, fios, cabos e bornes.
- Referências cruzadas entre bobinas, contactos e representações em folhas diferentes.
- Verificação de contactos disponíveis, ligações abertas, duplicados e inconsistências.
- Pesquisa global, substituir, edição em massa com pré-visualização e operações reversíveis.
- Atualização automática das listas sempre que o esquema muda.

### C. Construir documentação e dados de produção

- BOM e listas de equipamentos, fios, cabos, bornes, contactos e PLC.
- Etiquetas com modelos de impressão e exportação.
- Dossier PDF multipágina com capa, índice, revisões, marcadores e referências navegáveis.
- Importação/exportação de dados tabulares com validação e relatório de erros.

### D. Integrar PLC, bornes e layout

- PLC I/O e folhas automáticas de cartões/racks.
- Gestão física de réguas de bornes, pontes e cabos.
- Layout 2D associado aos equipamentos reais e às respetivas referências comerciais.
- Verificações geométricas e térmicas com hipóteses e limites documentados.

### E. Avançar para 3D e fabrico

- Converter layout 2D validado em montagem 3D.
- Verificar colisões, acessibilidade e ocupação.
- Encaminhar fios/cabos e calcular comprimentos apenas com geometria suficiente.
- Exportar documentação de montagem e dados de fabrico.

## Critérios de aceitação transversais

- Testes unitários e de integração para cada capacidade.
- Testes de ida e volta em projetos reais e projetos antigos.
- Verificação de que alterações no esquema atualizam todas as vistas e relatórios dependentes.
- Undo/Redo e falhas de gravação sem perda nem divergência de dados.
- Dados de fabricante e normas com fonte, edição, licença e data de verificação.
- CI Windows x64 verde antes de integrar alterações.
- Documentação e roadmap atualizados com o estado real, sem marcar itens apenas planeados como concluídos.

## Fontes públicas consultadas

- ETAP / SEE Electrical — visão geral de funcionalidades e níveis Launch, Grow e Scale: https://etap.com/en/product/see-electrical
- IGE+XAO — SEE Electrical Expert, funcionalidades de gestão de projeto, ligações, relatórios, PLC e bornes: https://www.ige-xao.com/wp-content/uploads/ENG-subscription-etap-SEE-Electrical-Expert-2024.pdf
- IGE+XAO — portefólio SEE 2027, incluindo SEE Electrical, SEE Electrical Expert e SEE Electrical 3D Panel: https://fde-etap-prod-c2ftc3a8cgeubmfx.z01.azurefd.net/product-releases/see-2027-release

Esta matriz é uma referência funcional. Não constitui uma promessa de equivalência comercial nem uma declaração de conformidade normativa.
