#include <xc.h>
#include "mainFunctions.h"




void inicializarInputAnalogico(void){
    T_INT_TRIS   = 1;
    T_EXT_TRIS   = 1;
    PESO_TRIS    = 1; 
    BATERIA_TRIS = 1;
    
    ADCON1bits.ADFM  = 1;     // Resultado justificado � direita
    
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
    
    if(sensor){ // l� o canal de temperatura interna no RA0/AN0
        ADCON0bits.CHS0 = 0;
    } 
    else{ // l� o canal de temperatura externa no RA1/AN1
        ADCON0bits.CHS0 = 1;       // canal 1 (001) = externa            
    }
    
    ADCON0bits.ADON  = 1; //liga o conversor
    
    int leitura = converter();  //leitura recebe a juncao das partes do valor
    
    return (int)((long)leitura * 49 / 10); //para evitar o estouro do int � usado uma aproxima��o com perda de 0,27% no lugar da REF / bits a/d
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
    ADCON0bits.GO_nDONE = 1; //come�a a convers�o
    while(ADCON0bits.GO_nDONE); //espera 
    
    return (ADRESH << 8) | ADRESL;
}
    
