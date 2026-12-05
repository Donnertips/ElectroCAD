# Fase 2: sincronização topológica com o editor

## Objetivo

Ligar o snapshot topológico ElectroCAD ao ciclo de vida do editor QElectroTech, mantendo o modelo como uma projeção read-only do estado do diagrama.

## Contrato

- O editor é a fonte de verdade para elementos, terminais e condutores.
- `ElectricalModel` é reconstruído ou atualizado apenas na fronteira de sincronização.
- Nenhuma operação de sincronização pode alterar o diagrama ou os itens do editor.
- O snapshot deve ser determinístico para o mesmo estado do diagrama.

## Eventos a sincronizar

- Criação, edição e remoção de condutores.
- Alterações de terminais e da sua associação a elementos.
- Movimentos de terminais que alterem a topologia.
- Undo e redo de operações topológicas.
- Operações de seleção apenas quando afetem o estado topológico relevante.

## Estratégia

1. Observar os eventos do editor que afetam a topologia.
2. Invalidar o snapshot anterior.
3. Reconstruir o modelo a partir do estado atual do diagrama.
4. Publicar o novo snapshot apenas depois de a reconstrução terminar.
5. Garantir que undo e redo devolvem o modelo ao estado topológico correspondente.

## Critérios de aceitação

- Criação, remoção e movimentação de condutores atualizam o modelo.
- Undo e redo produzem o estado topológico esperado.
- Nenhuma mutação lateral é aplicada ao diagrama.
- Testes de regressão cobrem as operações anteriores.
- O CI Windows x64 compila, executa os testes e verifica o executável integrado.
