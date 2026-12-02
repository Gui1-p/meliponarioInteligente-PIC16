# Meliponário Inteligente

Sistema embarcado para monitoramento e controle climático de uma colmeia de abelhas sem ferrão (meliponíneos), desenvolvido como trabalho final da disciplina de Microprocessadores e Microcontroladores (UFSC Araranguá).

![Esquemático do circuito no Proteus](Hardware/esquematico-proteus.png)

*Esquemático no Proteus 8: PIC16F877A, 2x LM35, potenciômetros de bateria e balança, LCD 20x4, aquecedor acionado por relé, LEDs de enable e alerta sonoro com buzzer.*

## Objetivo

Manter a temperatura do ninho na faixa ideal (28–34 °C) acionando um aquecedor quando a temperatura cai, disparando um alerta em condições críticas, registrando eventos de manejo (abertura da tampa para retirada de mel) e exibindo todas as informações num display LCD quando solicitado.

## Visão geral do funcionamento

1. **Boot:** configura pinos, Timer1, interrupções, LCD e conversor A/D; espera 500 ms para os sensores estabilizarem e faz a primeira medição na hora.
2. **Laço principal**, executado cada vez que o PIC acorda:
   1. zera o watchdog (`CLRWDT()`);
   2. se o botão do display foi apertado, liga o LCD e mostra os dados;
   3. se a tampa foi aberta, guarda o peso anterior ao manejo;
   4. a cada intervalo de medição, lê os sensores e decide aquecedor e alerta;
   5. se há alerta ativo, liga ou desliga o buzzer conforme o tempo (ciclo de 2 s ligado / 2 s desligado);
   6. passado o tempo de espera pós-manejo, calcula o peso retirado;
   7. 30 s depois do último aperto do botão, apaga o LCD;
   8. verifica o botão de teste do watchdog;
   9. volta a dormir (`SLEEP()`).
3. **O que acorda o PIC:** overflow do Timer1 (a cada 2 s), abertura da tampa (RB0) e botão do display (RB4).

Nenhuma etapa usa laços de espera longos: o PIC dorme entre os eventos, inclusive durante um alerta.

## Hardware

Simulação em Proteus 8 (sem montagem física).

### Componentes
- Microcontrolador: **PIC16F877A** (4 MHz, cristal com capacitores de 33 pF)
- Clock externo para Timer1: **32768 Hz** em T1CKI/RC0 (fonte DCLOCK do Proteus)
- Display **LCD 20x4** (LM044L / HD44780) em modo 4 bits
- Aquecedor: **relé** de 12 V (RL1) acionado por transistor NPN **BC337** (ver [Circuito do aquecedor](#circuito-do-aquecedor-rc2))
- Alerta sonoro: **buzzer** de 5 V acionado por transistor NPN **BC337** (ver [Circuito de alerta](#circuito-de-alerta-re2))
- Sensores:
  - 2x **LM35** (temperatura interna e externa)
  - Potenciômetro simulando a bateria (0–15,3 V)
  - Potenciômetro simulando a balança (0–20,46 kg)

### Mapa de pinos

| Pino | Função | Tipo |
|---|---|---|
| RA0/AN0 | LM35 interno | entrada analógica |
| RA1/AN1 | LM35 externo | entrada analógica |
| RA2/AN2 | Bateria | entrada analógica |
| RA5/AN4 | Balança | entrada analógica |
| RB0/INT | Endstop da tampa (ENDS_TAMPA) | interrupção externa |
| RB4 | Botão do display (BTN_DISPLAY) | interrupt-on-change |
| RB5 | Botão de teste do WDT | entrada |
| RC0/T1CKI | Clock externo 32768 Hz | clock do Timer1 |
| RC2 | Aquecedor | saída (base do Q2 BC337, que aciona o relé RL1) |
| RE0 | Enable sensores | saída (LED com resistor de 330 Ω) |
| RE1 | Enable LCD | saída (LED com resistor de 330 Ω) |
| RE2 | Alerta | saída (LED com R3 de 220 Ω + base do Q1 BC337 com R2 de 1 kΩ) |
| RD0, RD1 | LCD RS, E | saída |
| RD4–RD7 | LCD D4–D7 | saída |
| MCLR | Pull-up 10k + botão de reset | — |

### Circuito do aquecedor (RC2)

O aquecedor é uma carga que o pino do PIC não consegue acionar diretamente. A bobina do relé RL1 (12 V, 240 Ω) pede cerca de 50 mA, o dobro do que um pino do PIC16F877A fornece (25 mA). Por isso o RC2 comanda um transistor, e o transistor comanda o relé:

- **RC2 → R4 (1 kΩ) → base do Q2 (BC337).** Quando o RC2 vai a nível alto, o Q2 conduz e energiza a bobina do relé.
- **Diodo D1 (10A01)** em paralelo com a bobina, protegendo o transistor da tensão induzida quando o relé desliga.
- Os **contatos do relé** chaveiam a carga do aquecedor (no Proteus, o LED AQUECEDOR).

| Componente | Valor |
|---|---|
| R4 (base do Q2) | 1 kΩ |
| Q2 | BC337 (NPN) |
| RL1 | relé de 12 V, bobina de 240 Ω |
| D1 | 10A01 |

#### Dimensionamento

Corrente de base (resistor de 1 kΩ, V<sub>BE</sub> ≈ 0,7 V):

$$I_B = \frac{5 - 0{,}7}{1000} \approx 4{,}3\ \text{mA}$$

Corrente da bobina, com 12 V sobre os 240 Ω:

$$I_C = \frac{12}{240} = 50\ \text{mA} \qquad \frac{I_C}{I_B} = \frac{50}{4{,}3} \approx 12$$

A relação I<sub>C</sub>/I<sub>B</sub> ≈ 12 está bem abaixo do ganho típico do BC337 (h<sub>FE</sub> ≥ 100), então o transistor satura e a bobina recebe praticamente toda a tensão. A corrente no pino RC2 fica em ~4,3 mA, muito abaixo dos 25 mA permitidos.

### Circuito de alerta (RE2)

O pino RE2 comanda dois ramos em paralelo, cada um com seu resistor:

- **LED de alerta:** RE2 → R3 (220 Ω) → LED → GND
- **Buzzer:** RE2 → R2 (1 kΩ) → base do **Q1 (BC337)**. O buzzer fica entre +5 V e o coletor, e o emissor vai ao GND.

| Componente | Valor |
|---|---|
| R3 (LED) | 220 Ω |
| R2 (base do Q1) | 1 kΩ |
| Q1 | BC337 (NPN) |
| LED ALERTA | Forward Voltage 2,2 V, Full drive current 10 mA |
| BUZ_ALERTA | Operating Voltage 5 V, **Load Resistance 150 Ω**, 500 Hz |

#### Por que o buzzer não é ligado direto no pino

Na versão inicial, o buzzer (modelo de 12 Ω) e o LED (R de 330 Ω) eram alimentados diretamente pelo RE2. Cada pino do PIC16F877A fornece no máximo cerca de 25 mA, e a corrente pedida era muito maior:

$$I_{buzzer} = \frac{5}{12} \approx 417\ \text{mA} \qquad I_{LED} = \frac{5 - 2{,}2}{330} \approx 8{,}5\ \text{mA}$$

Ou seja, cerca de 425 mA no total. Numa montagem real o pino seria danificado, por isso o buzzer passou a ser acionado pelo transistor.

#### Dimensionamento

Corrente de base (resistor de 1 kΩ, V<sub>BE</sub> ≈ 0,7 V):

$$I_B = \frac{5 - 0{,}7}{1000} \approx 4{,}3\ \text{mA}$$

Corrente do LED com R3 = 220 Ω:

$$I_{LED} = \frac{5 - 2{,}2}{220} \approx 12{,}7\ \text{mA}$$

Corrente total no pino, dentro do limite de 25 mA:

$$I_{pino} = I_{LED} + I_B \approx 12{,}7 + 4{,}3 = 17\ \text{mA}$$

Corrente de coletor com a carga do buzzer ajustada para 150 Ω:

$$I_C = \frac{5}{150} \approx 33\ \text{mA} \qquad \frac{I_C}{I_B} = \frac{33}{4{,}3} \approx 7{,}7 < 10$$

Como a relação I<sub>C</sub>/I<sub>B</sub> fica abaixo de 10, o transistor satura e o buzzer recebe praticamente os 5 V.

#### Por que a carga do modelo foi alterada de 12 Ω para 150 Ω

Com 12 Ω o buzzer pediria cerca de 417 mA, e com apenas 4,3 mA de corrente de base o BC337 não satura. A tensão sobre o buzzer fica abaixo dos 5 V de operação e o modelo do Proteus não toca. Os 150 Ω se aproximam de um buzzer ativo real (algumas dezenas de mA) e resolvem a saturação sem mudar o resistor de base.

## Estrutura do repositório

```
Firmware/melInteligente.X/
  main.c            pragmas, variáveis globais, ISR e main()
  config.h          defines de pinos, intervalos, _XTAL_FREQ, modo DEMO
  mainFunctions.c   atualizarDisplay() e funções do conversor A/D
  mainFunctions.h   protótipos
  lcd.c             funções do LCD HD44780 em 4 bits (baseadas na electroSome)
  lcd.h             protótipos do LCD

Hardware/
  Meliponario.pdsprj          esquemático do Proteus
  esquematico-proteus.png     print do esquemático
```

## Como compilar e rodar

1. Abrir `Firmware/melInteligente.X/` no **MPLAB X IDE 5.35+**
2. Conferir que `main.c`, `mainFunctions.c` e `lcd.c` estão em *Source Files*
3. Compilador: **XC8 v4.00**
4. Build → gera o `.hex` em `dist/default/production/`
5. Abrir `Hardware/Meliponario.pdsprj` no Proteus
6. Duplo clique no PIC e apontar o campo **Program File** para o `.hex` gerado
7. Confirmar **Processor Clock Frequency = 4 MHz**
8. Iniciar a simulação

## Configuração do firmware

### Modo DEMO (ativo por padrão em `config.h`)
Tempos comprimidos para facilitar a demonstração:
- Medição a cada 10 s
- Pesagem pós-manejo 30 s após abrir a tampa
- 1 "dia" = 120 s

### Modo real
Comentando `#define DEMO`:
- Medição a cada 5 min
- Pesagem pós-manejo 10 min depois
- 1 dia = 24 h

O ciclo do alerta (2 s ligado / 2 s desligado) é o mesmo nos dois modos e está fixo em `main.c`.

### Unidades internas (sem ponto flutuante)
- Temperatura: **décimos de °C** (298 = 29,8 °C)
- Peso: **gramas**
- Bateria: **mV**

## Como o firmware funciona

### Tempo e baixo consumo
- O **Timer1** roda em modo assíncrono com o clock externo de 32768 Hz. Ele estoura a cada 2 s, e a interrupção soma 2 à variável `segundos`, que é o relógio de todo o sistema (32 bits).
- Entre um evento e outro o PIC fica em `SLEEP()`. Os pinos de saída mantêm o último valor durante o sono, então o buzzer e o aquecedor continuam no estado em que foram deixados.
- O **watchdog** está ligado por pragma, com prescaler 1:128 (cerca de 2,3 s). O laço principal zera o contador a cada volta.

### Interrupções
| Fonte | O que faz |
|---|---|
| Timer1 (overflow) | `segundos += 2` |
| INT / RB0 (tampa, borda de descida) | marca `flagTampa` e registra o instante do manejo |
| Interrupt-on-change / RB4 (botão) | registra o instante do aperto, usado para a contagem dos 30 s do display |

### Medição
- Conversor A/D de 10 bits, resultado justificado à direita, clock Fosc/8. O A/D é configurado **antes de qualquer leitura**.
- Antes de cada rodada de medições o pino `EN_SENSORES` (RE0) vai a 1, e volta a 0 quando ela termina.
- Cada grandeza é convertida em inteiro, sem ponto flutuante:

| Grandeza | Canal | Conta | Resolução |
|---|---|---|---|
| Temperatura interna | AN0 | `leitura × 49 / 10` (décimos de °C, com `long` para não estourar o `int`) | ~0,5 °C |
| Temperatura externa | AN1 | idem | ~0,5 °C |
| Bateria | AN2 | `leitura × 15` (mV) | 15 mV |
| Peso | AN4 | `leitura × 20` (g) | 20 g |

No fundo de escala (leitura 1023), a bateria vale 15,3 V e a balança, 20,46 kg.

### Controle do aquecedor
A decisão é tomada a cada medição, em cascata:

| Condição | Aquecedor | Alerta |
|---|---|---|
| Bateria < 11,8 V **ou** T > 34,0 °C | desligado | ligado (ver abaixo) |
| T < 29,0 °C e bateria ≥ 12,4 V | **ligado** | desligado |
| T < 28,0 °C (bateria entre 11,8 V e 12,4 V) | **ligado** | desligado |
| Demais casos (inclui T > 31,0 °C) | desligado | desligado |

Cada medição decide sozinha, sem memória do estado anterior: o aquecedor só fica ligado enquanto a medição mais recente estiver abaixo do limite de ligação.

### Alerta
Quando há bateria baixa ou temperatura acima de 34 °C, o aquecedor é desligado e o `ALERTA` (LED + buzzer) liga na hora e passa a alternar com **2 s ligado e 2 s desligado**.

- A medição só **marca** a condição de alerta. Quem liga e desliga o pino é o laço principal, comparando o relógio `segundos` com o instante da última troca.
- Como `segundos` avança de 2 em 2, o ciclo tem resolução de 2 s, e o PIC só precisa acordar nas interrupções do Timer1.
- Entre uma troca e outra o PIC dorme, e o botão do display e a tampa continuam sendo atendidos normalmente durante o alerta.
- O alerta termina na **medição seguinte** que encontrar tudo normal (até 10 s depois no modo DEMO, até 5 min no modo real). Nesse momento o `ALERTA` é desligado.

### Manejo
- A abertura da tampa (RB0) marca `flagTampa` e registra o instante.
- No laço, `pesoAnterior` recebe o último peso medido.
- Passado `ESPERA_POS_MANEJO_S`, calcula-se `pesoRetirado = pesoAnterior − peso` e a pesagem trava (só dispara de novo com nova abertura da tampa).
- Se a diferença for negativa, o display mostra 0.00 kg.

### Display
`atualizarDisplay()` escreve 4 linhas via `sprintf`:

```
Ti:29.8C Te:14.8C
Peso: 12.34 kg
Retirado: 0.42 kg
Manejo:3d Bat:12.4V
```

- `Manejo` são os dias desde a última abertura da tampa (ou desde a energização, se ainda não houve manejo).
- Pressionar `BTN_DISPLAY` (RB4) liga o LCD (`EN_LCD = 1`, `Lcd_Init()`) por 30 s. Depois disso, `Lcd_Clear()` é chamado e `EN_LCD` é desligado.
- O display mostra os valores da última medição e não se atualiza enquanto está ligado.
- A flag `displayLigado` evita reinicializar o LCD a cada volta do laço.

### Teste do watchdog
Segurar o botão **WDT** (RB5) faz o programa entrar em `while(1)` sem zerar o contador. Cerca de 2,3 s depois o watchdog reinicia o PIC.

## Roteiro de testes no Proteus (modo DEMO)

| # | Teste | Como fazer | Esperado |
|---|---|---|---|
| 1 | Leitura inicial | Dê Play e aperte BTN_DISPLAY nos primeiros 10 s | Valores iguais aos das sondas e potenciômetros, sem sinal negativo |
| 2 | Tempo do display | Solte o botão e aguarde | Cerca de 30 s depois o LCD apaga e RE1 desliga |
| 3 | Aquecedor, bateria boa | Bateria em 90 %, LM35 interno em 27 °C | RC2 liga em até 10 s e o relé fecha; com LM35 em 32 °C, desliga |
| 4 | Aquecedor, bateria média | Bateria em 79 % (~12,1 V), LM35 em 28,5 °C, depois 27,5 °C | RC2 desligado em 28,5 °C e ligado em 27,5 °C |
| 5 | Alerta por calor | LM35 interno em 35 °C | RC2 desliga e RE2 alterna 2 s ligado / 2 s desligado; com 30 °C, para na medição seguinte |
| 6 | Alerta por bateria | Bateria em 70 % (~10,7 V) | RE2 alterna 2 s / 2 s; com 90 %, para na medição seguinte |
| 7 | Botão durante o alerta | Com o alerta ativo, aperte BTN_DISPLAY | O LCD liga normalmente e apaga 30 s depois |
| 8 | Manejo | Anote o peso, aperte ENDS_TAMPA, reduza o pot da balança em ~10 %, aguarde 40 s e aperte BTN_DISPLAY | `Retirado` igual à diferença de peso |
| 9 | Contagem de dias | Aguarde cerca de 130 s depois do manejo | `Manejo:1d` |
| 10 | Watchdog | Segure o botão WDT por alguns segundos | O PIC reinicia (o contador de dias volta a 0) |

## Problemas conhecidos

- **Stack depth warning** — o XC8 estima profundidade 9, acima do limite de 8 do PIC16F877A. Causado pelo `sprintf`. Pode causar reset em caso raro de interrupção ocorrer no ponto mais profundo da cadeia.

- **`#include <stdio.h>` ocupa flash** — o `sprintf` do XC8 é pesado; se a flash apertar, substituir por conversão manual.

## Requisitos do trabalho atendidos

| # | Requisito | Como é atendido |
|---|-----------|-----------------|
| 1 | ≥ 4 entradas | 7 entradas (2 LM35, bateria, balança, tampa, botão display, botão WDT) |
| 2 | ≥ 1 analógica | 4 entradas analógicas (AN0, AN1, AN2, AN4) |
| 3 | ≥ 4 saídas | Aquecedor (relé acionado por BC337), EN sensores, EN LCD, alerta (LED + buzzer acionado por BC337) + pinos do LCD |
| 4 | Watchdog | `#pragma config WDTE = ON`, com botão de teste em RB5 |
| 5 | Timer | Timer1 em modo assíncrono com clock externo |
| 6 | LCD | LCD 20x4 em modo 4 bits |
| 7 | Interrupção | 3 interrupções implementadas |
| 8 | Originalidade | Monitoramento de meliponário com controle térmico, detecção de manejo e cálculo de peso retirado |

## Autores

Isis Valois Sampaio e Guilherme Paiva Peres
