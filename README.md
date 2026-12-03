# Meliponário Inteligente

Sistema embarcado que monitora e protege uma colmeia de abelhas sem ferrão (meliponíneos). Trabalho final da disciplina de Microprocessadores e Microcontroladores, UFSC Araranguá.

![Esquemático do circuito no Proteus](Hardware/esquematico-proteus.png)

## O problema

As abelhas sem ferrão precisam manter o ninho entre **28 e 34 °C** para criar as larvas. Em noites frias no Sul, a colônia nem sempre consegue se aquecer sozinha, e o criador só sabe como está a colmeia abrindo a caixa, o que estressa as abelhas.

## O que o sistema faz

- Mede a temperatura **dentro e fora** da caixa, o **peso** da colmeia e a **carga da bateria**
- Liga um **aquecedor** quando o ninho esfria, se houver energia para isso
- Dispara um **alerta** (LED + buzzer) quando a temperatura passa de 34 °C ou a bateria está baixa
- Detecta a **abertura da tampa** (manejo), conta os dias desde a última revisão e calcula o **peso de mel retirado**
- Mostra tudo num **LCD 20x4** por 30 s ao apertar um botão
- Passa a maior parte do tempo em **sleep** para economizar bateria

## Hardware

Simulação no **Proteus 8**. O projeto também tem uma PCB de duas camadas (`Hardware/pcbMeliponario.pdf`), mas não foi montado fisicamente.

### Componentes

| Componente | Uso |
|---|---|
| PIC16F877A, cristal de 4 MHz (33 pF) | Microcontrolador |
| Gerador de 32768 Hz em RC0/T1CKI | Clock externo do Timer1 (DCLOCK no Proteus) |
| 2x LM35 | Temperatura interna e externa |
| Potenciômetro | Simula a balança (0 a 20,46 kg) |
| Potenciômetro | Simula a tensão da bateria (0 a 15,3 V) |
| LCD 20x4 LM044L (HD44780) | Display em modo 4 bits |
| Relé RL1 (bobina de 12 V, 240 Ω) + BC337 + diodo | Aciona o aquecedor (LED AQUECEDOR no Proteus) |
| LED + buzzer + BC337 | Alerta |
| 3 botões | Tampa (endstop), display e teste do watchdog |

### Mapa de pinos

| Pino | Função | Tipo |
|---|---|---|
| RA0/AN0 | LM35 interno | entrada analógica |
| RA1/AN1 | LM35 externo | entrada analógica |
| RA2/AN2 | Bateria | entrada analógica |
| RA5/AN4 | Balança | entrada analógica |
| RB0/INT | Endstop da tampa | interrupção externa |
| RB4 | Botão do display | interrupt-on-change |
| RB5 | Botão de teste do WDT | entrada |
| RC0/T1CKI | Clock de 32768 Hz | clock do Timer1 |
| RC2 | Aquecedor | saída (base do Q2, que aciona o relé) |
| RE0 | Enable dos sensores | saída (LED indicador) |
| RE1 | Enable do LCD | saída (LED indicador) |
| RE2 | Alerta | saída (LED + base do Q1, que aciona o buzzer) |
| RD0, RD1 | LCD RS, E | saída |
| RD4–RD7 | LCD D4–D7 | saída |
| MCLR | Pull-up de 10 kΩ + botão de reset | — |

Os botões usam os **pull-ups internos do PORTB**: solto = 1, apertado = 0.

### Por que transistores nas cargas

Um pino do PIC16F877A fornece no máximo **25 mA**. As duas cargas maiores passam por um transistor BC337, e o pino só fornece a corrente de base.

**Aquecedor (RC2 → R4 1 kΩ → Q2 → relé RL1)**

$$I_B = \frac{5 - 0{,}7}{1000} \approx 4{,}3\ \text{mA} \qquad I_C = \frac{12}{240} = 50\ \text{mA}$$

A bobina pede 50 mA, o dobro do limite do pino. Com I<sub>C</sub>/I<sub>B</sub> ≈ 12, bem abaixo do ganho do BC337, o transistor satura. O diodo D1 em paralelo com a bobina protege o transistor da tensão induzida quando o relé desliga.

**Alerta (RE2 → R3 220 Ω → LED, e RE2 → R2 1 kΩ → Q1 → buzzer)**

$$I_{LED} = \frac{5 - 2{,}2}{220} \approx 12{,}7\ \text{mA} \qquad I_{pino} = 12{,}7 + 4{,}3 \approx 17\ \text{mA}$$

$$I_{buzzer} = \frac{5}{150} \approx 33\ \text{mA}\ \text{(pelo transistor)}$$

Na primeira versão o buzzer estava ligado direto no pino e pediria centenas de mA. A carga do modelo do buzzer foi ajustada para 150 Ω, o que se aproxima de um buzzer ativo real e permite que o BC337 sature com os 4,3 mA de base.

### PCB

![PCB do projeto](Hardware/pcb-meliponario.png)

Layout de duas camadas feito no Proteus ARES (`Hardware/MeliponarioPCB.pdsprj`).

## Firmware

### Arquitetura

- **Sleep entre eventos.** O PIC fica em `SLEEP()` e só acorda quando há algo a fazer. As saídas mantêm o estado durante o sono.
- **Timer1 como relógio.** No sleep o oscilador principal para, e com ele o Timer0 e o Timer2. O Timer1 em **modo assíncrono**, com clock próprio de 32768 Hz, continua contando: estoura a cada 65536 ÷ 32768 = **2 s**, acorda o PIC e a interrupção soma 2 à variável `segundos` (32 bits).
- **Interrupções curtas.** As interrupções só registram o que aconteceu. Ler sensores, decidir e escrever no LCD fica no laço principal.
- **Watchdog.** Ligado por pragma, com prescaler de 1:128 (~2,3 s). O laço zera o contador a cada volta.
- **Só inteiros.** Temperatura em décimos de °C, peso em gramas e bateria em mV. O PIC não tem ponto flutuante em hardware.

| Interrupção | O que faz |
|---|---|
| Timer1 (overflow) | `segundos += 2` |
| RB0/INT (tampa, borda de descida) | marca `flagTampa` e registra o instante do manejo |
| RB4 (botão, interrupt-on-change) | registra o instante do aperto (conta os 30 s do display) |

### Laço principal

A cada vez que o PIC acorda:

1. zera o watchdog;
2. se o botão foi apertado, liga o LCD e mostra os dados;
3. se a tampa foi aberta, guarda o peso anterior ao manejo;
4. a cada intervalo de medição, lê os sensores e decide aquecedor e alerta;
5. se há alerta, alterna o LED e o buzzer (2 s ligado, 2 s desligado);
6. depois da espera pós-manejo, calcula o peso retirado;
7. 30 s depois do último aperto, apaga o LCD;
8. verifica o botão de teste do watchdog;
9. volta a dormir.

### Medição

Conversor A/D de 10 bits, resultado justificado à direita, clock Fosc/8 (Tad = 2 µs). O pino `EN_SENSORES` (RE0) fica em 1 durante cada rodada de medição.

| Grandeza | Canal | Conta | Resolução |
|---|---|---|---|
| Temperatura interna | AN0 | `leitura × 49 / 10` (décimos de °C) | ~0,5 °C |
| Temperatura externa | AN1 | idem | ~0,5 °C |
| Bateria | AN2 | `leitura × 15` (mV) | 15 mV |
| Peso | AN4 | `leitura × 20` (g) | 20 g |

`49/10` aproxima 5000/1023 = 4,887 com erro de 0,27% e cabe nas contas de 16 bits.

### Controle do aquecedor e alerta

Decidido a cada medição, nesta ordem:

| Condição | Aquecedor | Alerta |
|---|---|---|
| Bateria < 11,8 V | desligado | **ligado** |
| T > 34,0 °C | desligado | **ligado** |
| T < 29,0 °C e bateria ≥ 12,4 V | **ligado** | desligado |
| T < 28,0 °C (bateria entre 11,8 e 12,4 V) | **ligado** | desligado |
| Demais casos | desligado | desligado |

O alerta pisca com **2 s ligado e 2 s desligado**, controlado pelo relógio `segundos`, sem laço de espera: o PIC continua dormindo e atendendo o botão e a tampa durante o alerta. Ele termina na primeira medição que encontrar tudo normal.

### Manejo

- A abertura da tampa (RB0) registra o instante e guarda o último peso medido.
- Depois de `ESPERA_POS_MANEJO_S`, calcula `pesoRetirado = pesoAnterior − peso`. Se der negativo, o display mostra 0,00 kg.
- O contador de dias no display é `(segundos − instanteUltimoManejo) / SEGUNDOS_POR_DIA`.

### Display

```
Ti:29.8C Te:14.8C
Peso: 12.34 kg
Retirado: 0.42 kg
Manejo:3d Bat:12.4V
```

O botão liga o LCD (`EN_LCD = 1`, `Lcd_Init()`) com os valores da última medição. Depois de 30 s, `Lcd_Clear()` e `EN_LCD = 0`.

### Teste do watchdog

Segurar o botão **WDT** (RB5) faz o programa entrar em `while(1)` sem zerar o watchdog. Cerca de 2,3 s depois o PIC reinicia, e o contador de dias volta a zero.

### Modo DEMO

Ativo por padrão em `config.h`, comprime os tempos para a apresentação:

| Parâmetro | DEMO | Real (sem `#define DEMO`) |
|---|---|---|
| Intervalo de medição | 10 s | 5 min |
| Espera pós-manejo | 30 s | 10 min |
| 1 "dia" | 120 s | 24 h |

## Estrutura do repositório

```
Firmware/melInteligente.X/
  main.c            pragmas, variáveis globais, ISR e laço principal
  config.h          modo DEMO, intervalos, _XTAL_FREQ, pinos
  mainFunctions.c   conversor A/D e atualizarDisplay()
  mainFunctions.h   protótipos
  lcd.c / lcd.h     driver do LCD HD44780 em 4 bits (baseado na electroSome)

Hardware/
  Meliponario.pdsprj        esquemático (Proteus ISIS)
  MeliponarioPCB.pdsprj     layout da PCB (Proteus ARES)
  esquematico-proteus.png   print do esquemático
  pcbMeliponario.pdf        PCB exportada
  pcb-meliponario.png       imagem da PCB
```

## Como compilar e simular

1. Abrir `Firmware/melInteligente.X/` no **MPLAB X IDE** (5.35+)
2. Conferir `main.c`, `mainFunctions.c` e `lcd.c` em *Source Files*
3. Compilar com o **XC8** → o `.hex` sai em `dist/default/production/`
4. Abrir `Hardware/Meliponario.pdsprj` no Proteus
5. No PIC: **Program File** apontando para o `.hex` e **Processor Clock Frequency = 4 MHz**
6. Iniciar a simulação

## Roteiro de testes (modo DEMO)

| # | Teste | Como fazer | Esperado |
|---|---|---|---|
| 1 | Leitura inicial | Play e apertar o botão do display | Valores iguais aos dos sensores e potenciômetros |
| 2 | Tempo do display | Soltar o botão e esperar | LCD apaga ~30 s depois e RE1 desliga |
| 3 | Aquecedor | Bateria em 90%, LM35 interno em 27 °C, depois 30 °C | Relé fecha em até 10 s; abre na medição seguinte com 30 °C |
| 4 | Bateria média | Bateria ~12,1 V, LM35 em 28,5 °C, depois 27,5 °C | Aquecedor desligado em 28,5 °C e ligado em 27,5 °C |
| 5 | Alerta por calor | LM35 interno em 35 °C | Aquecedor desliga e RE2 pisca 2 s / 2 s; para com 30 °C |
| 6 | Alerta por bateria | Bateria ~10,7 V | RE2 pisca; para com a bateria em 90% |
| 7 | Botão durante alerta | Apertar o botão com o alerta ativo | LCD liga normalmente |
| 8 | Manejo | Anotar o peso, apertar a tampa, baixar a balança ~10%, esperar 40 s e ver o LCD | `Retirado` igual à diferença |
| 9 | Dias | Esperar ~130 s após o manejo | `Manejo:1d` |
| 10 | Watchdog | Segurar o botão WDT | PIC reinicia |

## Limitações conhecidas

- **Sem histerese real.** O aquecedor liga abaixo de 29 °C e desliga na medição seguinte que encontrar 29 °C ou mais. Se a temperatura ficar em torno de 29 °C, o relé pode alternar a cada medição (10 s no DEMO, 5 min no modo real). Uma faixa de histerese de 29 a 31 °C resolveria.
- **Stack depth warning.** O XC8 estima profundidade 9, acima do limite de 8 do PIC16F877A, por causa do `sprintf`. Pode reiniciar o PIC se uma interrupção chegar no ponto mais profundo da chamada.
- **`sprintf` ocupa flash.** Se a memória apertar, pode ser trocado por uma conversão manual.
- **Simulação apenas.** O Proteus não modela calor (o aquecedor não esquenta o LM35) nem o consumo em sleep.

## Requisitos do trabalho

| # | Requisito | Como é atendido |
|---|---|---|
| 1 | ≥ 4 entradas | 7 entradas: 2 LM35, bateria, balança, tampa, botão do display, botão do WDT |
| 2 | ≥ 1 analógica | 4 entradas analógicas (AN0, AN1, AN2, AN4) |
| 3 | ≥ 4 saídas | Aquecedor, enable dos sensores, enable do LCD, alerta, além dos pinos do LCD |
| 4 | Watchdog | `WDTE = ON`, com botão de teste em RB5 |
| 5 | Timer | Timer1 assíncrono com clock externo |
| 6 | LCD | LCD 20x4 em modo 4 bits |
| 7 | Interrupção | Timer1, RB0/INT e interrupt-on-change em RB4 |
| 8 | Originalidade | Controle térmico de meliponário, detecção de manejo e cálculo do mel retirado |

## Autores

Ísis Valois Sampaio e Guilherme Paiva Peres
