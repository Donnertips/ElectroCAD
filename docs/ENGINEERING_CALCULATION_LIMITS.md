# Limites atuais dos cálculos elétricos

## Estado

O motor de dimensionamento integrado nesta fase é uma ferramenta preliminar de apoio à engenharia. **Não está validado para dimensionamento final, certificação, declaração de conformidade ou utilização automática em obra.** Os valores das tabelas e as hipóteses abaixo têm de ser confirmados antes de qualquer utilização profissional.

## O que o cálculo faz atualmente

- Estima a corrente de projeto a partir da potência, fator de potência, rendimento e alimentação nominal selecionada (230 V monofásica ou 400 V trifásica).
- Estima a corrente de arranque de motores através de um fator introduzido pelo utilizador.
- Seleciona uma secção de uma tabela interna provisória de ampacidades para os métodos B1, B2 e C.
- Aplica fatores simplificados de temperatura ambiente e agrupamento.
- Calcula uma queda de tensão resistiva simplificada, usando cobre com condutividade fixa de 56 m/(Ω·mm²).
- Verifica a relação básica de correntes **Ib ≤ In ≤ Iz** entre corrente de projeto, corrente nominal da proteção instalada e ampacidade estimada do cabo.
- Sugere uma secção e uma corrente nominal padrão para comparação.

## O que não está verificado

O resultado atual não verifica:

- Tabelas definitivas de capacidade de condução, número de condutores carregados, tipo de isolamento, temperatura admissível e todas as condições de instalação.
- Impedância/reatância do cabo e o fator de potência na queda de tensão; a fórmula atual considera apenas a componente resistiva.
- Corrente de curto-circuito presumida, poder de corte efetivo do aparelho, energia passante I²t ou esforço térmico do condutor.
- Impedância do percurso de defeito, tempos de corte, proteção contra contactos indiretos ou coordenação seletiva.
- Curvas de disparo, comportamento magnético/térmico, arranque real de motores ou compatibilidade com variadores.
- Dimensionamento de condutor de proteção, neutro, harmónicas, paralelismos ou condições especiais.
- Requisitos particulares da máquina, do fabricante, do cliente ou da instalação.

O campo `protection_ok` representa apenas a verificação básica **Ib ≤ In ≤ Iz**. Não significa que a proteção esteja integralmente coordenada ou que o circuito esteja certificado. Os relatórios expõem separadamente a corrente instalada e a sugestão, e indicam explicitamente que a verificação de curto-circuito não foi realizada.

## Validação necessária antes de uso profissional

1. Confirmar as tabelas e fatores com as edições aplicáveis da IEC 60364-5-52, RTIEBT e documentação técnica dos fabricantes.
2. Implementar os métodos de cálculo completos para os diferentes sistemas de instalação, materiais, isolamentos, temperaturas e número de condutores carregados.
3. Incluir queda de tensão com resistência e reatância, fator de potência e condições de arranque.
4. Implementar curto-circuito mínimo/máximo, poder de corte, I²t, tempos de desligamento e proteção contra contactos indiretos.
5. Criar casos de referência independentes, revistos por um técnico qualificado, e testes de regressão para cada método.
6. Só depois de revisão técnica e normativa considerar os resultados aptos para apoiar dimensionamento final.

Até essa validação, todos os resultados devem ser tratados como estimativas preliminares e confirmados por cálculo independente.
