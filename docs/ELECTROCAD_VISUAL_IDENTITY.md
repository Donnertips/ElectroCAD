# ElectroCAD — Identidade visual e experiência de utilização

## Intenção

Criar uma linguagem visual própria para o ElectroCAD, seguindo como referência principal as duas imagens de interface aprovadas pelo utilizador: dashboard claro e workspace de layout do quadro. Usar os padrões de organização dessas referências como orientação de produto, mantendo identidade, componentes e implementação próprios do ElectroCAD. Não copiar marcas, logótipos ou recursos proprietários de terceiros.

A identidade deve comunicar engenharia, precisão, confiança e produtividade industrial. A aparência deve ser reconhecível sem sacrificar a legibilidade de esquemas, a densidade de informação ou a velocidade de utilização.

## Conceito: Engineering Workspace

A aplicação deve parecer uma bancada de engenharia digital: um espaço de trabalho organizado em torno do projeto e do desenho ativo, com contexto sempre visível e ferramentas que aparecem quando são relevantes.

### Princípios de diferenciação

1. **O projeto é o centro:** árvore de páginas, equipamentos, PLC, bornes, cabos e relatórios partilham a mesma navegação e os mesmos dados.
2. **Contexto em vez de excesso de barras:** comandos e propriedades mudam de acordo com o objeto selecionado; evitar barras permanentes cheias de botões.
3. **Esquema sem distrações:** o desenho ocupa a maior área útil e mantém contraste, espessuras, grelha e tipografia adequados a documentação técnica.
4. **Informação acionável:** erros, avisos e verificações indicam o objeto e a ação corretiva; não usar apenas ícones ou cores sem descrição.
5. **Uma só fonte de dados:** alterar um componente atualiza referências, bornes, listas e layout sem voltar a introduzir informação.
6. **Personalização controlada:** painéis redimensionáveis, espaços de trabalho guardáveis e atalhos configuráveis, sem fragmentar a experiência.
7. **Acessibilidade:** contraste suficiente, estados nunca comunicados apenas por cor, navegação por teclado e escalabilidade em ecrãs diferentes.

## Direção artística

### Paleta aprovada como direção visual

A referência visual fornecida pelo utilizador passa a ser a base cromática do ElectroCAD. O **tema claro é o padrão inicial**; o escuro é uma alternativa completa e o modo automático pode seguir a preferência do Windows.

| Token | Valor | Utilização |
|---|---|---|
| Navy | #102B57 | Navegação, cabeçalhos, barra superior e superfícies de marca |
| Navy Deep | #071D3B | Realces escuros, rodapé e estados de navegação selecionados |
| Paper | #F7F9FC | Fundo principal do tema claro |
| White | #FFFFFF | Cartões, painéis e área de trabalho |
| Steel Border | #CBD5E1 | Bordas, grelhas e separadores |
| Text | #172033 | Texto principal e referências técnicas |
| Text Secondary | #526176 | Texto secundário e metadados |
| Signal Yellow | #FFC400 | Ações primárias, seleção ativa e realces |
| Status Green | #21834A | Estado validado e sucesso |
| Safety Red | #C83B43 | Erros e condições críticas |
| Dark Graphite | #111820 | Fundo principal do tema escuro |
| Dark Surface | #202B34 | Cartões e painéis escuros |
| Dark Text | #EAF0F3 | Texto principal em tema escuro |

O tema claro usa superfícies de papel e cinza muito claro, texto grafite, bordas cinza-azuladas, ciano escurecido para texto e indicadores, e o mesmo amarelo de ação. Não usar ciano muito claro como texto sobre branco: garantir contraste legível.

As cores semânticas devem ser acompanhadas por texto, ícone ou padrão. Os valores finais de cada token claro/escuro devem ser centralizados num único sistema de temas, nunca espalhados por widgets individuais.

### Contraste entre aplicação e folha

- Preferência inicial: **Claro**.
- Opções de aparência: **Claro**, **Escuro** e **Automático (seguir Windows)**.
- A escolha do utilizador deve persistir entre sessões e ser alterável nas definições, sem reiniciar o projeto.
- A mudança de tema deve atualizar a aplicação inteira de forma consistente, incluindo menus, diálogos, bibliotecas, painéis, tabelas, estados, tooltips e janelas auxiliares.
- O tema da aplicação não deve mudar o conteúdo, as cores técnicas nem a saída de impressão do desenho.
- A aplicação pode ter tema escuro e claro.
- A folha de desenho deve ter fundo de papel branco ou configurável, com cores de impressão explícitas e independentes do tema da aplicação.
- A pré-visualização PDF deve representar o resultado real de impressão, não uma inversão automática do tema.
- Cores de condutores, estados de seleção e avisos não podem alterar silenciosamente as cores técnicas definidas no projeto.

### Tipografia e geometria

- Usar uma família sans-serif técnica e legível para interface, com pesos e tamanhos limitados.
- Usar números tabulares para referências, endereços, secções e medidas.
- Usar tipografia própria e controlada para identificadores e anotações técnicas.
- Grelha de espaçamento consistente; cantos discretos; divisórias subtis; sem excesso de sombras, gradientes ou transparências.
- Ícones vetoriais coerentes, com significado estável e rótulos em comandos críticos.

## Estrutura da janela principal

1. **Barra superior global:** Novo Projeto, Abrir, Guardar, Editor de Esquemas, Layout do Quadro, Biblioteca IEC, Materiais (BOM), Relatórios e controlo de aparência.
2. **Navegação lateral esquerda:** Início, Projetos, Editor, Biblioteca IEC, Materiais, Layout do Quadro, Relatórios e Definições; permitir expandir, recolher para ícones ou ocultar no editor.
3. **Área central de trabalho:** dashboard com projetos recentes e progresso; ou, nos editores, folha/espaço de layout como elemento dominante.
4. **Painéis de contexto:** no layout do quadro, biblioteca de componentes à esquerda, área de desenho ao centro e propriedades/verificações à direita. Nos esquemas, manter a folha ampla e propriedades contextuais.
5. **Faixa inferior de estado:** validação, avisos, ocupação, escala, coordenadas e progresso real das operações.

Os painéis devem poder ser recolhidos e redimensionados. O desenho deve recuperar automaticamente o espaço libertado.

## Referência de interface aprovada

As imagens aprovadas definem a organização visual de referência, sem declarar funcionalidades concluídas:

- **Início:** dashboard com ações Novo/Abrir/Modelos, lista de projetos recentes, projeto em andamento com progresso e pré-visualizações de esquema e layout.
- **Layout do Quadro:** barra de ferramentas contextual; biblioteca pesquisável e agrupada por famílias à esquerda; vistas frontal/lateral/interna e opção 3D; quadro central cotado; propriedades e verificações à direita; indicadores inferiores de ocupação, calhas e avisos.
- **Esquemas:** folha técnica com grelha e título, árvore de projeto/páginas, ferramentas de desenho e propriedades contextuais; suportar modos multifilar e unifilar.
- **Materiais (BOM):** tabela técnica com referência, fabricante, descrição, quantidade e ligação aos objetos do projeto.
- **Orçamentos e relatórios:** documentos próprios, com identidade comercial/técnica separada, totais e IVA explícitos quando aplicável, pré-visualização e exportação PDF.

A captura visual de uma funcionalidade não é prova de que a mesma esteja implementada. Cada módulo só pode ser marcado como concluído após implementação funcional e testes.

## Workspaces especializados

- **Esquema:** ferramentas de desenho e ligação; foco na folha e nas propriedades do elemento.
- **PLC:** rack/cartões/canais sincronizados com as folhas e a tabela I/O.
- **Bornes e cabos:** régua gráfica, origem/destino, pontes e lista de veias.
- **Layout:** placa, calhas DIN, canaletas, equipamentos e verificações geométricas.
- **Documentação:** árvore de documentos, pré-visualização de páginas e exportação PDF.
- **Revisão:** diferenças entre versões, comentários e lista de alterações.

Os workspaces não devem criar aplicações ou modelos de dados separados. São diferentes vistas do mesmo projeto.

## Interações que devem distinguir o ElectroCAD

- Selecionar um símbolo mostra no painel contextual os seus dados, terminais, contactos e referências cruzadas.
- Selecionar um fio evidencia a rede elétrica e apresenta propriedades, origem/destino, secção e identificação.
- Selecionar um borne realça todas as ligações associadas e abre a régua correspondente.
- Selecionar um canal PLC navega para o símbolo associado e mostra o sinal e o endereço.
- Um diagnóstico permite saltar diretamente para o objeto e oferece uma explicação técnica.
- Uma operação em massa apresenta pré-visualização das alterações antes de as aplicar.
- A pesquisa global encontra páginas, referências, componentes, bornes, cabos e sinais, com navegação direta.
- Um painel de estado de engenharia mostra o que está validado, incompleto ou por verificar, sem confundir avisos com certificação.

## Motion e feedback

- Transições curtas e discretas apenas para abrir/fechar painéis, mudar workspace e confirmar seleção.
- Sem animações decorativas durante desenho, zoom, arrasto ou edição.
- Feedback imediato e não intrusivo para gravação, validação, importação e exportação.
- Operações demoradas apresentam progresso real e permitem cancelamento quando tecnicamente seguro.

## Fases de implementação visual

### V0 — Fundação e protótipo
- Definir tokens de cor, tipografia, espaçamento, ícones e estados.
- Criar protótipos de janela principal, folha de esquema e painel contextual.
- Testar legibilidade em monitores 1080p e 4K e escalas Windows de 100%, 125%, 150% e 200%.
- Validar tema claro/escuro e impressão PDF.

### V1 — Casca de aplicação integrada
- Integrar a estrutura de navegação e painéis no mesmo executável QElectroTech.
- Manter acessíveis as funções nativas enquanto os módulos ElectroCAD evoluem.
- Garantir atalhos, menus, foco, acessibilidade e comportamento consistente.

### V2 — Contexto e workspaces
- Painel contextual ligado a seleção real.
- Workspaces especializados para esquema, PLC, bornes, layout e documentação.
- Pesquisa global e navegação cruzada.

### V3 — Polimento
- Revisão de acessibilidade e contraste.
- Testes de desempenho com projetos grandes.
- Testes de interação e regressão visual.
- Verificação de consistência entre tema, folha, impressão e exportação.

## Critérios de aceitação

- O desenho tem prioridade espacial e permanece legível em todas as escalas suportadas.
- O tema da aplicação nunca modifica as cores técnicas ou o resultado de impressão sem ação explícita.
- Todos os estados críticos têm texto/ícone além da cor.
- Os painéis podem ser recolhidos, redimensionados e restaurados.
- Os mesmos objetos e identificadores são usados entre esquema, PLC, bornes, cabos, layout e relatórios.
- Não existem botões decorativos ou ações sem implementação.
- Os fluxos mais frequentes podem ser executados por rato e teclado.
- A interface é testada com projetos pequenos e grandes antes de ser declarada concluída.

## Limites de implementação

A interface atual está integrada através de patches sobre o upstream QElectroTech. A identidade visual deve ser implementada gradualmente nessa aplicação integrada, evitando criar um segundo editor, um wrapper independente ou uma camada visual que esconda funcionalidades nativas ainda necessárias.

Este documento define a direção de design; não declara que a nova interface já foi implementada.


## Especificação de temas e comportamento

### Tema claro — padrão

- Fundo de aplicação em cinza muito claro, com superfícies principais brancas.
- Texto principal em grafite escuro; texto secundário em azul acinzentado.
- Amarelo Signal para ações primárias e seleção ativa, sem o usar em grandes áreas de fundo.
- Ciano mais escuro para valores, ligações de navegação e indicadores que precisem de contraste sobre branco.
- Bordas discretas e divisórias frias; evitar cartões excessivos e sombras fortes.

### Tema escuro — alternativa

- Fundo Graphite #111820 e superfícies Graphite Surface #202B34.
- Texto Mist #EAF0F3 e texto secundário Steel Blue #91A6B5.
- Manter amarelo, ciano, verde e vermelho como cores de acento e estado.
- Evitar preto absoluto e grandes áreas de ciano luminoso.

### Tema automático e persistência

- A opção Automático acompanha o tema do sistema operativo quando a plataforma disponibiliza essa informação.
- A preferência escolhida (Claro, Escuro ou Automático) fica guardada nas definições do utilizador.
- A primeira execução usa Claro se ainda não existir preferência guardada.
- A alteração de tema não pode modificar dados do projeto, histórico undo/redo ou estado de gravação.

### Limites técnicos e de acessibilidade

- Criar tokens semânticos para fundo, superfície, texto, texto secundário, borda, foco, seleção, sucesso, aviso e erro.
- Os widgets devem consumir tokens; não introduzir cores literais isoladas em cada componente.
- Verificar contraste em texto normal, texto pequeno, ícones, foco e controlos desativados.
- A seleção e o estado de validação não podem depender exclusivamente da cor.
- Não forçar tema escuro na folha de desenho nem inverter automaticamente símbolos ou condutores.
- A impressão e a exportação PDF devem usar as definições explícitas do desenho e do template, independentemente do tema da janela.

### Critérios adicionais de aceitação

- O arranque limpo apresenta o tema Claro.
- Claro, Escuro e Automático podem ser selecionados e a escolha persiste após fechar e reabrir.
- Todos os diálogos e janelas auxiliares acompanham o tema ativo.
- Não existem controlos ilegíveis, ícones invisíveis ou texto de baixo contraste em nenhum tema.
- Alternar o tema durante a edição não altera o conteúdo nem marca o projeto como modificado.
