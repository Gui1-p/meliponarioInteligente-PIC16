# Meliponário Inteligente

Sistema embarcado para monitoramento e controle climático de uma colmeia de abelhas sem ferrão (meliponíneos), desenvolvido como trabalho final da disciplina de Microprocessadores e Microcontroladores (UFSC Araranguá).

## Objetivo

Manter a temperatura do ninho na faixa ideal (28–34 °C) acionando um aquecedor quando a temperatura cai, disparando um alerta em condições críticas, registrando eventos de manejo (abertura da tampa para retirada de mel) e exibindo todas as informações num display LCD quando solicitado.

## Hardware

Simulação em Proteus 8 (sem montagem física).

### Componentes
- Microcontrolador: **PIC16F877A** (4 MHz, cristal com capacitores de 33 pF)
- Clock externo para Timer1: **32768 Hz** em T1CKI/RC0 (fonte DCLOCK do Proteus)
- Display **LCD 20x4** (LM044L / HD44780) em modo 4 bits
- Sensores:
  - 2x **LM35** (temperatura interna e externa)
  - Potenciômetro simulando a bateria (0–15 V)
  - Potenciômetro simulando a balança (0–20,46 kg)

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
| RC0/T1CKI | Clock externo 32768 Hz | clock do Timer1 |
| RC2 | Aquecedor | saída (LED) |
| RE0 | Enable sensores | saída (LED) |
| RE1 | Enable LCD | saída (LED) |
| RE2 | Alerta | saída (LED + buzzer) |
| RD0, RD1 | LCD RS, E | saída |
| RD4–RD7 | LCD D4–D7 | saída |
| MCLR | Pull-up 10k + botão de reset | — |

## Estrutura do repositório

```
Firmware/melInteligente.X/
  main.c            pragmas, variáveis globais, ISR e main()
  config.h          defines de pinos, intervalos, _XTAL_FREQ, modo DEMO
  mainFunctions.c   inicialização do A/D e funções de leitura
  mainFunctions.h   protótipos
  lcd.h             biblioteca do LCD (electroSome, header-only)
  lcd.c             vazio

Hardware/
  Meliponario.pdsprj    esquemático do Proteus
```

## Como compilar e rodar

1. Abrir `Firmware/melInteligente.X/` no **MPLAB X IDE 5.35+**
2. Compilador: **XC8 v4.00**
3. Build → gera o `.hex` em `dist/default/production/`
4. Abrir `Hardware/Meliponario.pdsprj` no Proteus
5. Duplo clique no PIC e apontar o campo **Program File** para o `.hex` gerado
6. Confirmar **Processor Clock Frequency = 4 MHz**
7. Iniciar a simulação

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

### Unidades internas (sem ponto flutuante)
- Temperatura: **décimos de °C** (298 = 29,8 °C)
- Peso: **gramas**
- Bateria: **mV**

## Implementado

### Núcleo
- Clock de tempo via Timer1 assíncrono com cristal externo de 32768 Hz
- Sleep entre eventos (baixo consumo)
- Watchdog habilitado via pragma
- 3 interrupções: Timer1 overflow, INT (tampa), interrupt-on-change (botão)

### Medição
- 4 canais analógicos lidos periodicamente
- Temperatura em décimos de °C com cast para `long` evitando estouro de `int`
- Peso em gramas, bateria em mV, balança em passos calibrados

### Controle de aquecedor e alerta
Lógica por faixas em cascata:
- Bateria < 11800 mV → aquecedor desligado, alerta ligado
- Temperatura > 34 °C → aquecedor desligado, alerta ligado
- Temperatura < 29 °C e bateria ≥ 12400 mV → aquecedor ligado
- Temperatura < 28 °C com bateria média → aquecedor ligado
- Temperatura > 31 °C → aquecedor desligado (histerese)
- Fora dessas faixas → ambos desligados

### Manejo
- Interrupção na tampa (RB0) marca flag e registra instante
- Antes da medição seguinte, salva `pesoAnterior`
- Após `ESPERA_POS_MANEJO_S` segundos, calcula `pesoRetirado = pesoAnterior - peso` e trava (só reabre com nova tampa)

### Display
- Função `atualizarDisplay()` escreve 4 linhas via `sprintf`:
  ```
  Ti:29.8C Te:14.8C
  Peso: 12.34 kg
  Retirado: 0.42 kg
  Manejo:3d Bat:12.4V
  ```
- Pressionar `BTN_DISPLAY` liga o LCD por 30 s
- Após 30 s, `Lcd_Clear()` é chamado e `EN_LCD` é desligado
- Flag `displayLigado` evita re-inicialização do LCD a cada volta do laço

## Pendente

- **Inicializar as variáveis locais do `main` em 0** — `tempInterna`, `tempExterna`, `peso`, `pesoAnterior`, `cargaBateria` e `pesoRetirado` estão declaradas sem valor inicial. No boot pegam lixo de memória. Consequência prática: o "Retirado" pode aparecer com valor fantasma (ex: "Retirado: 23.45 kg") antes de qualquer manejo real, e se `pesoAnterior` vier como lixo positivo, 30 s após o boot a condição `pesoAnterior > 0 && segundos - instanteUltimoManejo >= 30` dispara espontaneamente. Corrigir com `int tempInterna = 0;` etc.
- **Proteger `sprintf` da linha "Retirado" contra `pesoRetirado` negativo** — se durante o manejo o peso aumentar (poeira, abelha, etc.), `pesoRetirado = pesoAnterior - peso` fica negativo e o `sprintf("%d.%02d", -200/1000, (-200%1000)/10)` produz `"0.-20 kg"`. Adicionar `if(pesoRet < 0) pesoRet = 0;` antes do sprintf da linha 3 em `atualizarDisplay()`.
- **Ciclo do alerta (30 s ligado / 60 s desligado)** — por enquanto o alerta liga e fica ligado enquanto a falha existir, sem ciclo
- **Buffer circular de crescimento** — a linha "Retirado" ocupa o lugar que originalmente seria "Cresc: +0.42 kg"; implementar o vetor circular de pesos para calcular o crescimento biológico
- **LEDs de aquecedor e alerta não respondem na simulação** — a lógica no firmware está correta (as condições disparam), mas no esquema do Proteus os LEDs de `AQUECEDOR` (RC2) e `ALERTA` (RE2) não acendem mesmo quando o pino do PIC está em nível alto. Pode ser falta de resistor em série (o `AQUECEDOR` parece estar sem resistor) ou polaridade invertida. Validar as conexões no esquema.
- **Validar no Proteus com evento real de tampa** — o fluxo com `flagTampa` → `pesoAnterior` → pesagem pós-manejo ainda não foi testado com o `ENDS_TAMPA` sendo acionado durante a simulação

## Problemas conhecidos

- **Stack depth warning** — o XC8 estima profundidade 9, acima do limite de 8 do PIC16F877A. Causado pelo `sprintf`. Pode causar reset em caso raro de interrupção ocorrer no ponto mais profundo da cadeia.
- **Potenciômetros no Proteus** — o `POT-LIN` básico tem incremento de clique minúsculo (variação de ~40 µV por clique no wiper). Usar `POT-HG` ou ajustar a `Position` diretamente nas propriedades do pot. Alimentação: terminal superior em +5V, inferior em GND (o Proteus exige essa ordem na simulação).
- **`#include <stdio.h>` ocupa flash** — o `sprintf` do XC8 é pesado; se a flash apertar, substituir por conversão manual.

## Requisitos do trabalho atendidos

| # | Requisito | Como é atendido |
|---|-----------|-----------------|
| 1 | ≥ 4 entradas | 7 entradas (2 LM35, bateria, balança, tampa, botão display, botão WDT) |
| 2 | ≥ 1 analógica | 4 entradas analógicas (AN0, AN1, AN2, AN4) |
| 3 | ≥ 4 saídas | Aquecedor, EN sensores, EN LCD, alerta + pinos do LCD |
| 4 | Watchdog | `#pragma config WDTE = ON` |
| 5 | Timer | Timer1 em modo assíncrono com clock externo |
| 6 | LCD | LCD 20x4 em modo 4 bits |
| 7 | Interrupção | 3 interrupções implementadas |
| 8 | Originalidade | Monitoramento de meliponário com controle térmico, detecção de manejo e cálculo de peso retirado |
