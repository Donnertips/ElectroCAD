# Plano de distribuição comercial, atualizações e licenciamento

Estado: arquitetura recomendada para implementação futura; **não existe ainda um serviço de licenças, servidor de atualizações ou instalador ElectroCAD de produção**.

## Objetivos

- Distribuir o ElectroCAD para Windows x64 através de um instalador assinado.
- Publicar correções e novas versões sem reinstalação manual por cada cliente.
- Permitir que uma empresa compre e administre lugares de utilização.
- Manter os projetos locais utilizáveis quando a Internet ou o serviço central estiver temporariamente indisponível.
- Proteger a integridade das atualizações e impedir que uma licença seja falsificada apenas alterando ficheiros locais.

## Arquitetura proposta

Separar três responsabilidades:

1. **Distribuição e atualização**: repositório de versões, manifesto assinado, instalador e mecanismo de atualização.
2. **Licenciamento**: API e base de dados para organizações, contratos, lugares/dispositivos, ativações, renovações e revogações.
3. **Identidade e permissões**: contas individuais associadas a uma organização, com funções de administrador, projetista e leitura. A conta de utilizador não é a chave de licença.

O cliente Windows deve conter apenas a chave pública usada para verificar manifestos e licenças assinadas. As chaves privadas de assinatura ficam fora do repositório, em armazenamento de segredos controlado. Todas as comunicações de rede usam TLS.

## Atualizações do Windows

Avaliar o **Qt Installer Framework (IFW)** como primeira opção, por disponibilizar instaladores online/offline e uma ferramenta de manutenção para atualizar componentes a partir de um repositório. Confirmar a compatibilidade com a versão Qt efetivamente usada pelo ElectroCAD, os requisitos de distribuição e as licenças de todas as dependências antes de adotar a ferramenta.

Fluxo pretendido:

1. A CI produz o pacote a partir de um commit identificado e executa testes Windows x64.
2. O pipeline gera manifesto com versão, canal, arquitetura, SHA-256, assinatura e notas da versão.
3. O artefacto é assinado digitalmente (Authenticode, quando disponível) e publicado num canal de teste.
4. Depois da validação, o mesmo artefacto imutável é promovido para o canal estável.
5. O cliente consulta o manifesto, verifica a assinatura e apresenta a versão/notas ao utilizador.
6. A instalação só começa depois de fechar o projeto e confirmar cópia de segurança dos dados que possam ser migrados.
7. Após a atualização, executar uma verificação de arranque. Se falhar, oferecer recuperação para a versão anterior.

Não atualizar executáveis enquanto estão em execução. Não confiar apenas em HTTPS ou num hash descarregado junto do próprio pacote: a assinatura do manifesto deve ser verificada com uma chave pública incorporada no cliente. Nunca substituir um artefacto publicado com a mesma versão.

## Compatibilidade e recuperação de projetos

- Separar a versão da aplicação da versão do formato de projeto e dos schemas internos.
- Cada migração deve ser versionada, testada com projetos de referência e executada de forma atómica.
- Criar cópia de segurança antes de qualquer migração que altere dados.
- Preservar os originais e permitir recuperação se a migração ou atualização falhar.
- Definir uma política explícita de compatibilidade entre versões; nunca prometer downgrade de um projeto já migrado sem teste e mecanismo de reversão.

## Modelo comercial de licenças

Modelo inicial recomendado: **licença por organização com lugares nomeados ou dispositivos autorizados**, configurável por produto/edição.

Entidades mínimas:
- Organização e respetivos dados de faturação.
- Utilizadores individuais e funções/permissões.
- Plano/contrato, estado, início, fim e direitos de atualização/suporte.
- Lugares adquiridos, ativações e dispositivos.
- Eventos auditáveis de ativação, desativação, renovação e revogação.

A ativação online emite uma licença assinada, limitada à organização, edição, capacidades e período contratado. Prever ativação offline através de ficheiro de pedido/resposta assinado, com processo de renovação e revogação documentado. Uma indisponibilidade temporária do servidor não deve bloquear projetos locais: usar cache de licença validada e período de tolerância limitado, com política de segurança documentada.

A chave de licença não deve ser a palavra-passe do utilizador nem conter segredos. A aplicação valida a assinatura e os direitos; decisões de faturação e gestão permanecem no serviço central.

## Política comercial a decidir antes da venda

Comparar e escolher formalmente:
- subscrição anual (inclui atualizações e suporte durante o período);
- licença perpétua com manutenção/atualizações opcionais;
- licença de avaliação com prazo e capacidades limitadas.

A licença de utilização, o direito a novas versões e o suporte devem ser conceitos distintos e descritos nos termos comerciais. Não impor um modelo de preços nesta fase técnica.

## Operação e segurança

- Ambientes separados de teste/staging e produção.
- Canais de atualização stable e beta; rollout gradual e capacidade de suspender uma publicação.
- Registo de versões, hashes, assinaturas, aprovações e resultados de CI.
- Assinatura de código e manifesto; rotação planeada de chaves e procedimento de emergência.
- Não recolher telemetria pessoal por defeito; qualquer diagnóstico opcional deve ser transparente e minimizado.
- Backups, controlo de acesso administrativo, auditoria e plano de resposta a incidentes.
- Rever obrigações de licenciamento Qt/QElectroTech e de terceiros antes de comercializar binários.

## Critérios de aceitação futuros

- Instalação limpa online e offline em Windows x64.
- Atualização de pelo menos duas versões suportadas, preservando projetos e configurações.
- Manifesto ou pacote adulterado é rejeitado.
- Atualização interrompida não deixa a instalação inutilizável e permite recuperação.
- Migrações e cópias de segurança passam testes com projetos reais de referência.
- Licença válida, expirada, revogada, em tolerância e offline são testadas.
- Utilizadores e organizações não conseguem aceder aos dados ou direitos de outra organização.
- CI, SBOM, avisos de terceiros, hashes e assinaturas acompanham cada release.

## Estratégia de produto: uso interno primeiro, comercialização preparada

A primeira instalação de produção deve servir a própria operação da empresa, sem depender de contas online, servidor central, pagamentos ou subscrição para as funções essenciais de desenho e edição local. A arquitetura deve permitir acrescentar esses serviços mais tarde, sem os tornar pré-requisitos para trabalhar.

Princípios obrigatórios:
- **Offline-first**: criar, abrir, editar, guardar e exportar projetos locais deve continuar disponível sem ligação à Internet.
- **Sem bloqueio de projetos**: expiração, falha de renovação, indisponibilidade do servidor ou desativação de um utilizador não podem apagar, cifrar, corromper ou tornar inacessíveis os projetos locais já criados. As limitações comerciais futuras devem ser transparentes e não destrutivas.
- **Separação de camadas**: o núcleo de engenharia e os formatos de projeto não dependem do serviço de licenças; a validação de direitos é uma camada independente.
- **Preparação sem antecipar custos**: nesta fase, implementar interfaces e limites arquiteturais necessários, mas adiar backend multiempresa, pagamentos, portal de clientes e operação comercial até existir decisão de lançamento.
- **Configuração por organização**: branding, modelos documentais, utilizadores, permissões e projetos pertencem à organização correspondente; dados de empresas diferentes nunca podem ser misturados.
- **Migração segura**: a adoção futura de contas, sincronização ou licenciamento não pode exigir a conversão irreversível dos projetos locais.
- **Saída e continuidade**: permitir exportar e salvaguardar projetos em formatos documentados; não criar dependência técnica que impeça o cliente de recuperar os seus próprios dados.

Sequência recomendada:
1. Consolidar a aplicação autónoma e o fluxo local de projetos para uso interno.
2. Tornar o instalador Windows, atualização, backup, recuperação e migrações reproduzíveis e testados.
3. Preparar os pontos de extensão para organização, utilizadores, permissões e licença, sem exigir servidor.
4. Só após decisão comercial implementar o serviço central, o portal administrativo, pagamentos e suporte operacional.
5. Antes da primeira venda, concluir a revisão jurídica e de licenças, segurança, privacidade, suporte, recuperação e testes de instalação/atualização em máquinas limpas.

## Estado

Este documento regista a arquitetura recomendada. Não declara funcionalidades implementadas nem autoriza a venda antes da conclusão dos critérios, da revisão legal/licenças e dos testes de distribuição.
