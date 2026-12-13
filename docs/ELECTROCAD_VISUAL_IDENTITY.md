# ElectroCAD — Identidade visual e experiência de utilização

## Intenção

Criar uma linguagem visual própria para o ElectroCAD. Não reproduzir o layout, os ícones, a organização de menus, a identidade ou os elementos gráficos de SEE Electrical, EPLAN ou QElectroTech. Estudar padrões funcionais do mercado e implementar uma experiência original.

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

### Paleta proposta

| Token | Valor | Utilização |
|---|---|---|
| Graphite 950 | #111820 | Fundo principal da aplicação |
| Graphite 900 | #18232D | Painéis e barras de navegação |
| Graphite 800 | #243442 | Superfícies elevadas e separadores |
| Mist 100 | #E9EFF3 | Texto principal em superfícies escuras |
| Mist 400 | #A8B6C2 | Texto secundário e metadados |
| Electric Cyan | #27C2D1 | Seleção, foco e ações principais |
| Signal Amber | #F2B544 | Atenção, estado pendente e avisos |
| Safety Red | #E45B62 | Erros e condições críticas |
| Confirm Green | #55B88A | Estado validado e sucesso |

A paleta é uma hipótese de identidade e deve ser validada com protótipos e testes de contraste. As cores semânticas devem ser acompanhadas por texto, ícone ou padrão.

### Contraste entre aplicação e folha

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

1. **Barra superior de projeto:** nome do projeto, estado de gravação, revisão, pesquisa global e ações principais.
2. **Navegação de projeto à esquerda:** páginas, folhas, dispositivos, PLC, bornes, cabos, relatórios e revisões. Conteúdo hierárquico e filtrável.
3. **Área central:** documentos em separadores, folha de desenho como elemento dominante, zoom e navegação de páginas.
4. **Painel contextual à direita:** propriedades do objeto, ligações, referências cruzadas, dados do fabricante e verificações.
5. **Faixa inferior de diagnóstico:** estado do projeto, erros, avisos, validação, coordenadas, escala e progresso de operações.

Os painéis devem poder ser recolhidos e redimensionados. O desenho deve recuperar automaticamente o espaço libertado.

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
