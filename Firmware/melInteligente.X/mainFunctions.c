#include <xc.h>
#include <stdio.h>          // sprintf
#include "mainFunctions.h"
#include "lcd.h"            // Lcd_Set_Cursor, Lcd_Write_String

void atualizarDisplay(int tempInt, int tempExt, int peso, int pesoRet, int bat, uint32_t dias){
   char buffer[21];     //variavel para a funcao sprintf, 20 caracteres +  /0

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

void inicializarInputAnalogico(void){
    T_INT_TRIS   = 1;
    T_EXT_TRIS   = 1;
    PESO_TRIS    = 1; 
    BATERIA_TRIS = 1;
    
    ADCON1bits.ADFM  = 1;     // Resultado justificado a direita
    
    ADCON1bits.PCFG3 = 0;     // Selecao de pinos, inicio
    ADCON1bits.PCFG2 = 0;
    ADCON1bits.PCFG1 = 1;
    ADCON1bits.PCFG0 = 0;     //fim da selecao
    
    ADCON0bits.ADCS1 = 0;     // velocidade do oscilador em 4Mhz
    ADCON0bits.ADCS0 = 1;       
}

int lerTemperatura(int sensor){ // 1 = interno e 0 = externo
    ADCON0bits.CHS2 = 0;
    ADCON0bits.CHS1 = 0;
    
    if(sensor){ // le o canal de temperatura interna no RA0/AN0
        ADCON0bits.CHS0 = 0;
    } 
    else{ // le o canal de temperatura externa no RA1/AN1
        ADCON0bits.CHS0 = 1;       // canal 1 (001) = externa            
    }
    
    ADCON0bits.ADON  = 1; //liga o conversor
    
    int leitura = converter();  //leitura recebe a juncao das partes do valor
    
    return (int)((long)leitura * 49 / 10); //para evitar o estouro do int eh usado uma aproximacao com perda de 0,27% no lugar da REF / bits a/d
    /*
     * 5000 / 1023 ~~ 5000 / 1000 ~~ 5
    */
}

int lerPeso(void)
{
    ADCON0bits.CHS2 = 1; //selecao canal
    ADCON0bits.CHS1 = 0;
    ADCON0bits.CHS0 = 0;
    
    ADCON0bits.ADON  = 1; //liga o conversor
    
    int leitura = converter(); 
    
    return leitura * PESO_PASSO;
}

int lerBateria(void)
{
    ADCON0bits.CHS2 = 0;
    ADCON0bits.CHS1 = 1; //selecao canal
    ADCON0bits.CHS0 = 0;
    
    ADCON0bits.ADON  = 1; //liga o conversor
    
    int leitura = converter();
    
    return leitura * BATERIA_PASSO;
}

int converter(void)
{
    __delay_us(100);
    ADCON0bits.GO_nDONE = 1; //comecaa a conversao
    while(ADCON0bits.GO_nDONE); //espera 
    
    return (ADRESH << 8) | ADRESL;
}