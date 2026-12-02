/*
 * File:   main.c
 * Author: Isis Valois Sampaio e Guilherme Paiva Peres
 *
 * Created on 12 de Novembro de 2026, 19:18
 */

#pragma config FOSC  = XT       // Cristal de 4 MHz
#pragma config WDTE  = ON       // Watchdog ligado (nao pode ser desligado por software)
#pragma config PWRTE = ON       // Power-up timer
#pragma config BOREN = ON       // Brown-out reset
#pragma config LVP   = OFF      // Libera o RB3 como I/O comum
#pragma config CPD   = OFF      // Sem protecao da EEPROM de dados
#pragma config WRT   = OFF      // Sem protecao de escrita na flash
#pragma config CP    = OFF      // Sem protecao de codigo

#include <xc.h>
#include <stdint.h>
#include <stdio.h>
#include "mainFunctions.h"
#include "config.h"

#include "lcd.h"

//int 32 consegue guardar anos equanto o int guarda cerca de 9 a 10 horas
volatile uint32_t segundos = 0;                  
uint32_t instanteUltimaMedicao = 0;
uint32_t instanteUltimoManejo = 0;
uint32_t instanteUltimoBotaoDisplay = 0;
uint32_t instanteAlerta = 0;

volatile __bit flagTampa = 0;  //Se a tampa for aberta ele deve ir para 1

void __interrupt() relogio(void)
{
    if (PIR1bits.TMR1IF) {          // se foi o Timer 1
        PIR1bits.TMR1IF = 0;        // limpa flag
        segundos += 2;              // se passaram 2 segundos
    }
    
    if(INTCONbits.INTF){            // se foi a tampa
        INTCONbits.INTF = 0;        // limpa flag
        flagTampa = 1;
        instanteUltimoManejo = segundos; // registra o momento do manejo
    }
    
    if(INTCONbits.RBIF){            // se foi o botao do display
        (void)PORTB; //comando para o hardware nao travar na interrupcao
        
        INTCONbits.RBIF = 0;        // limpa flag
        instanteUltimoBotaoDisplay = segundos;
    }
}

void main(void) {
    
    // tudo comeca em 0: NAO ler o A/D aqui, porque o conversor
    // so eh configurado em inicializarInputAnalogico(), mais abaixo.
    int tempInterna = 0;
    int tempExterna = 0;
    int peso = 0;
    int pesoAnterior = 0;
    int cargaBateria = 0;
    int pesoRetirado = 0;
    
    int displayLigado = 0;
    int primeiraMedicao = 1;    // forca uma medicao logo no boot (sem esperar o intervalo)
    int alertaAtivo = 0;
    
    TRISA = 0xFF;           // RA0-RA5 entradas (analogicas)
    TRISB = 0xFF;           // RB0, RB4, RB5 entradas
    TRISC = 0b10000001;     // RC0 (T1CKI) e RC7 (RX) entradas, resto saida
    TRISD = 0x00;           // LCD
    TRISE = 0x00;           // enables e alerta
    
    PORTC = 0;
    PORTD = 0;
    PORTE = 0;
    
    OPTION_REGbits.nRBPU = 0; // ativa pull-up
    OPTION_REGbits.PSA = 1; // prescaler para o WDT
    // prescaler 1:128 -> WDT ~2.3s
    OPTION_REGbits.PS0 = 1;
    OPTION_REGbits.PS1 = 1;
    OPTION_REGbits.PS2 = 1;
    
    // configurando o Timer 1 e interrupcoes
    T1CONbits.TMR1CS = 1;   // clock externo
    T1CONbits.T1SYNC = 1;   // assincrono
    PIE1bits.TMR1IE = 1;    // habilito interrupcao do timer 1
    INTCONbits.PEIE = 1;    // habilita perifericos (timer 1)
    PIR1bits.TMR1IF = 0;    // limpa flag
    
    T1CONbits.T1CKPS0 = 0;  // prescaler 1:1
    T1CONbits.T1CKPS1 = 0;
    
    // configurando interrupcao da tampa
    INTCONbits.INTE = 1;        // habilita interrupao do pino RB0/INT
    OPTION_REGbits.INTEDG = 0;  // borda de descida (botao pull-up)
    INTCONbits.INTF = 0;        // limpa flag antes
    
    // configurando interrupcao do botao do display
    INTCONbits.RBIE = 1;    // ativa interrupcao nos pinos RB4 a RB
    INTCONbits.RBIF = 0;    // limpa flag
    
    INTCONbits.GIE = 1;     // habilita a interrupcao global
    T1CONbits.TMR1ON = 1;       // liga timer 1
    
    
    Lcd_Init();             //necessario para o LCD iniciar
    Lcd_Clear();            // limpa LCD
    Lcd_Set_Cursor(1,1);    // poe cursor linha 1 coluna 1
    
    inicializarInputAnalogico(); //configura o necessario para conversor A/D (antes de qualquer leitura!)
    __delay_ms(500);    // deixa os sensores estabilizarem antes da primeira medicao
    
    while(1){
        CLRWDT();

        // escrever no lcd se o botao foi pressionado
        if(!BOTAO && !displayLigado){
            EN_LCD = 1;
            Lcd_Init();           // reinicializa se estava desligado
            displayLigado = 1;
            
            if(pesoRetirado < 0) pesoRetirado = 0;
            
            atualizarDisplay(tempInterna, tempExterna, peso, pesoRetirado,
                   cargaBateria, (segundos - instanteUltimoManejo) / SEGUNDOS_POR_DIA);
        }
        
        // medicao
        if(flagTampa){
            pesoAnterior = peso; //salva o peso antes do manejo
            flagTampa = 0;
        }
        
        if(primeiraMedicao || segundos - instanteUltimaMedicao >= INTERVALO_MEDICAO_S){
            EN_SENSORES = 1;
            primeiraMedicao = 0;
            instanteUltimaMedicao = segundos;
            /*
             * le temperaturas, bateria e peso;
             * decidir se liga ou nao o aquecedor;
             * decidir se liga o alerta;
             */
            tempInterna = lerTemperatura(1);
            tempExterna = lerTemperatura(0);
            peso = lerPeso();
            cargaBateria = lerBateria();
            
            int situacaoAlerta = 0;
                    
            if(cargaBateria < 11800){
                AQUECEDOR = 0;
                situacaoAlerta = 1;
            }
            else if (tempInterna > 340){
                AQUECEDOR = 0;
                situacaoAlerta = 1;
            }
            else if(tempInterna < 290 && cargaBateria >= 12400){
                AQUECEDOR = 1;
                situacaoAlerta = 0;
            }
            else if(tempInterna < 280){  // bateria media mas situacao critica
                AQUECEDOR = 1;
                situacaoAlerta = 0;
            }
            else if(tempInterna > 310){  // histerese
                AQUECEDOR = 0;
                situacaoAlerta = 0;
            }
            else{
                AQUECEDOR = 0;
                situacaoAlerta = 0;
            }
            
            if(situacaoAlerta && !alertaAtivo){
                ALERTA = 1;
                instanteAlerta = segundos;
            }
            alertaAtivo = situacaoAlerta;
            EN_SENSORES = 0;
        }
        
        if(alertaAtivo){
            if(ALERTA && segundos - instanteAlerta >= 1){
                ALERTA = 0;
                instanteAlerta = segundos;
            }
            else if(!ALERTA && segundos - instanteAlerta >= 2){
                ALERTA = 1;
                instanteAlerta = segundos;
            }
        }
        else{
            ALERTA = 0;
        }

        // pesagem pos manejo
        if(pesoAnterior > 0 && segundos - instanteUltimoManejo >= ESPERA_POS_MANEJO_S){
            pesoRetirado = pesoAnterior - peso;
            pesoAnterior = 0;  // trava so dispara de novo quando abrir a tampa
        }

        // ligar LCD por 30 segundos
        if(segundos - instanteUltimoBotaoDisplay >= 30){
            if(displayLigado){
                Lcd_Clear();
                EN_LCD = 0;
                displayLigado = 0;
            }

        }
        
        // botao para testar WDT
        if (!BTN_TESTE_WDT) {   // botao de teste: trava sem CLRWDT
            while (1);
        }
        
        SLEEP();    // entra no modo sleep
        NOP();      // um ciclo de maquina sem fazer nada

        // limpar flags de interrupcao que podem ter acordado o pic
        PIR1bits.TMR1IF = 0;
        INTCONbits.INTF = 0;
        INTCONbits.RBIF = 0;
    }
    return;
}