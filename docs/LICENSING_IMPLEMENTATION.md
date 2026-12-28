# Implementação inicial do licenciamento offline

Estado: núcleo de assinatura e ferramenta privada de emissão implementados nesta branch. A integração da validação no arranque da aplicação, ativação/transferência de dispositivos e interface gráfica de administração são etapas seguintes; não declarar estas capacidades como concluídas.

## Modelo de segurança

- Licenças em envelope JSON versionado (`electrocad-license`, versão 1).
- Claims em JSON compacto e canónico, codificado em Base64.
- Assinatura Ed25519 sobre os bytes exatos do payload.
- O cliente necessita apenas da chave pública; a chave privada permanece exclusivamente com o operador.
- Uma assinatura inválida, payload adulterado, formato desconhecido ou claims inválidos são rejeitados.
- A validade temporal usa datas ISO 8601 sem hora: a data de expiração é inclusiva.
- `expiresOn: never` representa uma licença perpétua.
- O número máximo de dispositivos e a lista de funcionalidades são claims assinados. A aplicação ainda não executa o controlo de ativações nesta etapa.

## Gerador privado

O executável `electrocad-license-tool` é uma ferramenta administrativa local. Não deve ser distribuído aos clientes.

Antes de usar os comandos, define a variável de ambiente `ELECTROCAD_LICENSE_KEY_PASSPHRASE` numa sessão administrativa segura, com uma frase-passe forte de pelo menos 12 caracteres. Não a passes como argumento da linha de comandos nem a guardes em scripts ou no histórico do terminal. A chave privada é guardada em PEM PKCS#8 cifrado, usando PBKDF2 com 600 000 iterações e AES-256-CBC. O número de iterações é definido explicitamente no código, evitando depender do valor predefinido mais baixo das rotinas PEM de conveniência do OpenSSL. A leitura usa um callback não interativo: uma palavra-passe ausente ou incorreta falha imediatamente, sem abrir prompts no terminal.

Gerar um par de chaves uma única vez:

```powershell
electrocad-license-tool --keygen --private-key electrocad-signing-private.pem --public-key electrocad-verification-public.pem
```

A chave privada cifrada deve ser guardada offline, com cópia de segurança protegida e acesso restrito. Nunca a colocar no Git, instalador, repositório de atualizações ou computador do cliente. A chave pública pode ser incorporada na aplicação cliente numa etapa posterior.

Emitir licença anual ou de avaliação (exemplo de 30 dias):

```powershell
electrocad-license-tool --issue --private-key electrocad-signing-private.pem --output cliente.eclic --license-id ECAD-000001 --customer "Empresa Exemplo" --edition professional --expires 2027-01-26 --devices 2 --features schematics,pdf-export,bom
```

Emitir licença perpétua:

```powershell
electrocad-license-tool --issue --private-key electrocad-signing-private.pem --output cliente-perpetua.eclic --license-id ECAD-000002 --customer "Empresa Exemplo" --edition professional --expires never --devices 3 --features schematics,pdf-export,bom
```

O gerador cria ficheiros com semântica exclusiva (`QIODevice::NewOnly`): a verificação de existência e a criação são uma única operação do sistema de ficheiros, evitando a janela TOCTOU que existiria entre `exists()` e `commit()`. Nunca substitui chaves, licenças ou outros ficheiros já existentes. O CI testa a preservação de ficheiros preexistentes tanto na geração de chaves como na emissão de licenças. Cada licença recebe a data de emissão do computador emissor. O identificador deve ser único no registo administrativo do operador.

## Limites desta etapa

- Ainda não há interface gráfica do gerador nem base de dados de clientes/licenças.
- Ainda não há ativação, desativação, transferência ou contagem efetiva de dispositivos.
- Ainda não há chave pública de produção embutida no ElectroCAD nem bloqueio de funcionalidades na aplicação.
- Ainda não há mecanismo de renovação ou revogação distribuída.
- A expiração deve afetar apenas direitos/licenciamento futuro; a abertura, edição, exportação e recuperação de projetos locais existentes não podem ficar bloqueadas por indisponibilidade de rede ou renovação.

## Próxima sequência

1. Validar o núcleo Ed25519 em CI Windows x64 e testar o executável administrativo.
2. Integrar a chave pública de produção e a validação no arranque/área de licença do ElectroCAD, sem bloquear operações de recuperação de projetos.
3. Criar registo local de ativações por dispositivo, com desativação/transferência explícita e proteção contra corrupção.
4. Criar interface administrativa para clientes, emissão, validade, edição, lugares e histórico.
5. Implementar ativação offline por pedido/resposta assinado e documentar o procedimento operacional.
