# Plano de teste piloto no terreno — 4 de janeiro de 2027

## Objetivo

Permitir o primeiro teste interno do pacote Windows x64 ElectroCAD/QElectroTech integrado, com projetos de ensaio e cópias de segurança. Este piloto serve para validar o fluxo de desenho e a estabilidade do motor; não é uma versão de produção nem uma ferramenta de certificação.

## O que esta versão permite testar

- Arranque da aplicação Windows x64 portátil, sem instalador.
- Criar e editar projetos e folhas QET.
- Inserir símbolos disponíveis na coleção QET fixada, posicionar e ligar terminais com condutores.
- Operações gráficas normais, incluindo Undo/Redo.
- Guardar, fechar e reabrir projetos de ensaio.
- Explorar os módulos ElectroCAD já integrados na interface e registar problemas de utilização.

## Limites conhecidos — não tratar como funcionalidades aprovadas

- A interface ainda é a aplicação QElectroTech integrada; não é ainda a interface final ElectroCAD aprovada.
- A biblioteca QET inventariada não é uma biblioteca IEC 60617 símbolo-a-símbolo validada. A referência Siemens/Radica é documental; os seus ficheiros não são redistribuídos sem prova de autorização.
- Os cálculos elétricos, seleção de proteções/cabos, verificações normativas e relatórios não estão validados para dimensionamento, execução ou certificação.
- Não existe ainda instalador de produção, assinatura de código nem mecanismo final de atualização.
- A sincronização completa diagrama/modelo, editor multifilar/unifilar e migração de projetos representativos continuam em desenvolvimento.

## Preparação do PC

1. Usar Windows 10/11 x64 atualizado.
2. Descarregar o artefacto `ElectroCAD-Windows-x64-preview` da execução Windows x64 que tenha concluído com sucesso.
3. Extrair todo o ZIP para uma pasta local com permissões de escrita (por exemplo, `C:\\ElectroCAD-Pilot`). Não executar diretamente dentro do ZIP.
4. Não misturar ficheiros de builds diferentes na mesma pasta.
5. Manter os projetos piloto numa pasta separada e fazer cópia do ficheiro antes de cada ensaio importante.
6. Iniciar `qelectrotech.exe`. Se o Windows apresentar um aviso de segurança, confirmar a origem do artefacto no repositório antes de permitir a execução.

## Roteiro de ensaio

### A. Arranque e ambiente
- [ ] A aplicação inicia sem DLLs em falta.
- [ ] A janela principal abre e os menus/painéis são utilizáveis.
- [ ] Registar versão do Windows, resolução e escala de ecrã.

### B. Projeto e folhas
- [ ] Criar um projeto novo e guardar com um nome de ensaio.
- [ ] Criar pelo menos duas folhas.
- [ ] Fechar e reabrir o projeto.
- [ ] Confirmar que as folhas, nomes e conteúdo permanecem iguais.

### C. Desenho elétrico
- [ ] Inserir símbolos de proteção, comando e carga adequados ao ensaio.
- [ ] Ligar terminais com condutores reais; testar ligações em segmentos e derivações.
- [ ] Mover e rodar símbolos; confirmar que as ligações continuam associadas aos terminais corretos.
- [ ] Testar Undo e Redo após inserção, movimento, ligação e remoção.
- [ ] Guardar, fechar e reabrir; confirmar que símbolos, condutores e identificadores permanecem.

### D. Integração ElectroCAD
- [ ] Abrir os comandos/painéis ElectroCAD disponíveis na versão.
- [ ] Se o editor de atribuições estiver disponível, criar uma atribuição apenas num projeto de ensaio e confirmar a associação aos terminais reais.
- [ ] Testar alterações e Undo/Redo.
- [ ] Guardar, fechar e reabrir; verificar se os dados continuam presentes.
- [ ] Se ocorrer um erro de persistência, não forçar o fecho nem apagar ficheiros; guardar o log e a cópia do projeto para análise.

### E. Exportação e impressão
- [ ] Testar pré-visualização de impressão.
- [ ] Exportar PDF de uma folha de ensaio, se a opção estiver disponível.
- [ ] Confirmar escala, legibilidade, margens e ausência de elementos cortados.

## Registo de cada problema

Para cada falha, registar:
- Data/hora e versão/build utilizado.
- Passos exatos para reproduzir.
- Resultado esperado e resultado observado.
- Se ocorreu antes ou depois de guardar/reabrir.
- Captura de ecrã e cópia do projeto de ensaio, removendo dados confidenciais.

## Critério para avançar além do piloto

Só promover uma função a utilizável em projetos reais depois de reproduzir o ensaio, corrigir os problemas, executar testes automatizados e validar o pacote Windows x64. Até lá, usar o piloto para desenho exploratório e avaliação de usabilidade; não usar as saídas para construir, energizar, aprovar ou certificar instalações elétricas.
