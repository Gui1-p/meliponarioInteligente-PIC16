/*
 * File:   main.c
 * Author: Ísis Valois Sampaio e Guilherme Paiva Peres
 *
 * Created on 12 de Novembro de 2026, 19:18
 */

#define _XTAL_FREQ 4000000

#pragma config FOSC  = XT       // Cristal de 4 MHz
#pragma config WDTE  = ON       // Watchdog ligado (não pode ser desligado por software)
#pragma config PWRTE = ON       // Power-up timer
#pragma config BOREN = ON       // Brown-out reset
#pragma config LVP   = OFF      // Libera o RB3 como I/O comum
#pragma config CPD   = OFF      // Sem proteção da EEPROM de dados
#pragma config WRT   = OFF      // Sem proteção de escrita na flash
#pragma config CP    = OFF      // Sem proteção de código

#include <xc.h>
#include <stdint.h>
#include <mainFunctions.h>
#include <config.h>

#include "lcd.h" 

// tempo
int segundos = 0;
int instanteUltimaMedicao = 0;
int instanteUltimoManejo = 0;
int instanteUltimoBotaoDisplay = 0;

// peso
int pesoAnterior = 0;
int pesoPosterior = 0;
int pesoDiferenca = 0;
int pesoReal = 0;
int pesoBruto = 0;
int crescimentoDaColmeia = 0;

// temperaturas
int temperaturaInterna = 0;
int temperaturaExterna = 0;

// log de ultimo manejo em dias
int diasUltimoManejo = 0;

void __interrupt() relogio(void)
{
    if (PIR1bits.TMR1IF) {          // se foi o Timer 1
        PIR1bits.TMR1IF = 0;        // limpa flag
        segundos += 2;              // se passaram 2 segundos
    }
    
    if(INTCONbits.INTF){            // se foi a tampa
        INTCONbits.INTF = 0;        // limpa flag
        instanteUltimoManejo = segundos; // registra o momento do manejo
        pesoAnterior = lerPeso();
    }
    
    if(INTCONbits.RBIF){            // se foi o botao do display
        INTCONbits.RBIF = 0;        // limpa flag
        instanteUltimoBotaoDisplay = segundos;
    }
}

void main(void) {
    TRISA = 0xFF;           // RA0-RA5 entradas (analógicas)
    TRISB = 0xFF;           // RB0, RB4, RB5 entradas
    TRISC = 0b10000001;     // RC0 (T1CKI) e RC7 (RX) entradas, resto saída
    TRISD = 0x00;           // LCD
    TRISE = 0x00;           // enables e alerta
    
    PORTC = 0;
    PORTD = 0;
    PORTE = 0;
    
    OPTION_REGbits.RBPU = 0; // ativa pull-up
    OPTION_REGbits.PSA = 1; // prescaler do WDT
    
    // configura  prescaler do watchdog timer
    // 1:128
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
    INTCONbits.INTE = 1;        // habilita interrupcao do pino RB0/INT
    OPTION_REGbits.INTEDG = 0;  // borda de descida (botao pull-up)
    INTCONbits.INTF = 0;        // limpa flag antes
    
    // configurando interrupcao do botao do display
    INTCONbits.RBIE = 1;    // ativa interrupcaoo nos pinos RB4 a RB
    INTCONbits.RBIF = 0;    // limpa flag
    
    inicializarInputAnalogico();
    
    INTCONbits.GIE = 1;     // habilita a interrupcaoo global
    T1CONbits.ON = 1;       // liga timer 1
    
    
    Lcd_Init();             //necessario para o LCD iniciar
    Lcd_Clear();            // limpa LCD
    Lcd_Set_Cursor(1,1);    // poe cursor linha 1 coluna 1
     
    while(1){
        CLRWDT();
        
        // escrever no lcd se o botao foi pressionado
        if(!BOTAO){
            instanteUltimoBotaoDisplay = segundos;
            /*
             * deve mostrar:
             * 1. tempExt e tempInt
             * 2. peso
             * 3. crescimento nos ultimos 30 dias
             * 4. ha quantos dias houve o ultimo manejo + bateria
             */
            
            atualizarDisplay(temperaturaInterna, temperaturaExterna, pesoReal,
                             crescimentoDaColmeia, diasUltimoManejo);
        }
        
        // medicao
        if(segundos - instanteUltimaMedicao >= INTERVALO_MEDICAO_S){
            instanteUltimaMedicao = segundos;
            /*
             * le temperaturas, bateria e peso;
             * decidir se liga ou nao o aquecedor;
             * decidir se liga o alerta;
             */
            
            pesoBruto = lerPeso();
            pesoReal = pesoBruto + pesoDiferenca; // vai pra lcd e pro log dps
        }

        // pesagem pos-manejo
        if(segundos - instanteUltimoManejo >= ESPERA_POS_MANEJO_S){
            // instanteUltimoManejo = segundos;
            pesoPosterior = lerPeso();
            pesoDiferenca += pesoAnterior - pesoPosterior; // o quanto de peso foi perdido defido � retirada do mel
        }

        // ligar LCD por 30 segundos
        if(segundos - instanteUltimoBotaoDisplay >= 30){
            // desliga display se se passaram 30 segundos
            
            PORTD = 0; // o lcd est� no PORTD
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
