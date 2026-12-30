# Inventário SPDX e proveniência de dependências

## Estado

A CI Windows x64 gera um documento SPDX 2.3 determinístico com o inventário exato de pacotes instalados no ambiente MSYS2 (pacman -Q), as versões observadas, o commit ElectroCAD e o baseline QElectroTech usados na execução. O ficheiro é publicado juntamente com o artefacto de preview e os registos de dependências.

O inventário é deliberadamente identificado como **ambiente de compilação**. Não afirma que todos os pacotes listados estejam incluídos no pacote Windows final.

## Limites importantes

- Os campos de licença dos pacotes são NOASSERTION: a versão do pacote não prova, por si só, a licença aplicável ao conteúdo.
- O inventário inclui dependências e ferramentas instaladas no runner, incluindo componentes que podem não ser distribuídos.
- A auditoria recursiva de DLLs continua a identificar dependências binárias efetivamente empacotadas, mas ainda não as liga automaticamente ao pacote de origem nem valida avisos/licenças de cada componente.
- O SBOM de release completo exige mapear cada DLL, plugin Qt, recurso e ficheiro distribuído ao respetivo pacote/projeto de origem, licença, aviso de copyright e obrigações de redistribuição.

## Reprodutibilidade

O gerador ordena os pacotes, usa os commits completos como identificadores de origem e deriva o namespace SPDX do inventário e das revisões. O timestamp usa o epoch do commit da execução (equivalente a SOURCE_DATE_EPOCH), evitando uma data variável gerada pelo relógio do runner.

A suite Python verifica parsing, duplicados, inventário vazio, revisões inválidas e estabilidade determinística do documento.

## Critério para o SBOM final de distribuição

Antes de uma release comercial, gerar um SBOM SPDX para o conteúdo efetivamente instalado, com:
1. relação entre cada ficheiro binário distribuído e o pacote de origem;
2. versão exata e hash dos artefactos;
3. licença e avisos de copyright confirmados por fonte;
4. dependências transitivas e plugins incluídos;
5. revisão humana das obrigações de redistribuição Qt, QElectroTech e terceiros.

O inventário MSYS2 da CI é um primeiro registo verificável da cadeia de build, não substitui esta revisão.
