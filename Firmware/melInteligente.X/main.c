/*
 * File:   main.c
 * Author: �sis Valois Sampaio e Guilherme Paiva Peres
 *
 * Created on 12 de Novembro de 2026, 19:18
 */

#pragma config FOSC  = XT       // Cristal de 4 MHz
#pragma config WDTE  = ON       // Watchdog ligado (n�o pode ser desligado por software)
#pragma config PWRTE = ON       // Power-up timer
#pragma config BOREN = ON       // Brown-out reset
#pragma config LVP   = OFF      // Libera o RB3 como I/O comum
#pragma config CPD   = OFF      // Sem prote��o da EEPROM de dados
#pragma config WRT   = OFF      // Sem prote��o de escrita na flash
#pragma config CP    = OFF      // Sem prote��o de c�digo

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

void atualizarDisplay(int tempInt, int tempExt, int peso, int pesoRet, int bat, uint32_t dias){
   char buffer[21];     //vari�vel para a fun��o sprintf, 20 caracteres +  /0

    Lcd_Set_Cursor(1, 1);
    sprintf(buffer, "Ti:%d.%dC Te:%d.%dC", tempInt/10, tempInt%10, tempExt/10, tempExt%10);
    Lcd_Write_String(buffer);

    Lcd_Set_Cursor(2, 1);
    sprintf(buffer, "Peso: %d.%02d kg", peso/1000, (peso%1000)/10);
    Lcd_Write_String(buffer);

    Lcd_Set_Cursor(3, 1);
    sprintf(buffer, "Retirado: %d.%02d kg", pesoRet/1000, (pesoRet%1000)/10);
    Lcd_Write_String(buffer);

    Lcd_Set_Cursor(4, 1);
    sprintf(buffer, "Manejo:%ud Bat:%d.%dV", (unsigned int)dias, bat/1000, (bat%1000)/100);
    Lcd_Write_String(buffer);
}

void main(void) {
    
    int tempInterna;
    int tempExterna;
    int peso;
    int pesoAnterior;
    int cargaBateria;
    int pesoRetirado;
    
    int displayLigado = 0;
            
    
    TRISA = 0xFF;           // RA0-RA5 entradas (anal�gicas)
    TRISB = 0xFF;           // RB0, RB4, RB5 entradas
    TRISC = 0b10000001;     // RC0 (T1CKI) e RC7 (RX) entradas, resto sa�da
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
    
    // configurando o Timer 1 e interrup��es
    T1CONbits.TMR1CS = 1;   // clock externo
    T1CONbits.T1SYNC = 1;   // ass�ncrono
    PIE1bits.TMR1IE = 1;    // habilito interrup��o do timer 1
    INTCONbits.PEIE = 1;    // habilita perif�ricos (timer 1)
    PIR1bits.TMR1IF = 0;    // limpa flag
    
    T1CONbits.T1CKPS0 = 0;  // prescaler 1:1
    T1CONbits.T1CKPS1 = 0;
    
    // configurando interrup��o da tampa
    INTCONbits.INTE = 1;        // habilita interrup��o do pino RB0/INT
    OPTION_REGbits.INTEDG = 0;  // borda de descida (botao pull-up)
    INTCONbits.INTF = 0;        // limpa flag antes
    
    // configurando interrup��o do botao do display
    INTCONbits.RBIE = 1;    // ativa interrup��o nos pinos RB4 a RB
    INTCONbits.RBIF = 0;    // limpa flag
    
    INTCONbits.GIE = 1;     // habilita a interrup��o global
    T1CONbits.TMR1ON = 1;       // liga timer 1
    
    
    Lcd_Init();             //necess�rio para o LCD iniciar
    Lcd_Clear();            // limpa LCD
    Lcd_Set_Cursor(1,1);    // p�e cursor linha 1 coluna 1
    
    inicializarInputAnalogico(); //configura o necess�rio para conversor A/D
    while(1){
        CLRWDT();

        // escrever no lcd se o bot�o foi pressionado
        if(!BOTAO && !displayLigado){
            EN_LCD = 1;
            Lcd_Init();           // re-inicializa se estava desligado
            displayLigado = 1;
            
            atualizarDisplay(tempInterna, tempExterna, peso, pesoRetirado,
                   cargaBateria, (segundos - instanteUltimoManejo) / SEGUNDOS_POR_DIA);
        }
        
        // medi��o
        if(flagTampa){
            pesoAnterior = peso; //salva o peso antes do manejo
            flagTampa = 0;
        }
        
        if(segundos - instanteUltimaMedicao >= INTERVALO_MEDICAO_S){
            instanteUltimaMedicao = segundos;
            /*
             * l� temperaturas, bateria e peso;
             * decidir se liga ou n�o o aquecedor;
             * decidir se liga o alerta;
             */
            tempInterna = lerTemperatura(1);
            tempExterna = lerTemperatura(0);
            peso = lerPeso();
            cargaBateria = lerBateria();
            
            if(cargaBateria < 11800){
                AQUECEDOR = 0;
                ALERTA = 1;
            }
            else if(tempInterna > 340){
                AQUECEDOR = 0;
                ALERTA = 1;
            }
            else if(tempInterna < 290 && cargaBateria >= 12400){
                AQUECEDOR = 1;
                ALERTA = 0;
            }
            else if(tempInterna < 280){  // bateria media mas situacao critica
                AQUECEDOR = 1;
                ALERTA = 0;
            }
            else if(tempInterna > 310){  // histerese
                AQUECEDOR = 0;
                ALERTA = 0;
            }
            else{
                AQUECEDOR = 0;
                ALERTA = 0;
            }
        }

        // pesagem p�s manejo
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
        
        SLEEP();    // entra no modo sleep
        NOP();      // um ciclo de m�quina sem fazer nada

        // limpar flags de interrup��o que podem ter acordado o pic
        PIR1bits.TMR1IF = 0;
        INTCONbits.INTF = 0;
        INTCONbits.RBIF = 0;
    }
    return;
}