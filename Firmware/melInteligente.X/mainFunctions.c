#include <xc.h>
#include <mainFunctions.h>
#include <stdio.h> // sprintf

void atualizarDisplay(int tI, int tE, int peso, int cresc, int manejoDias){
    char buffer[20];     // variavel para a funcao sprintf
    
    sprintf(buffer, "Ti = %d C  Te = %d C", tI, tE);
    Lcd_Set_Cursor(1,1);
    Lcd_Write_String(buffer);
    
    sprintf(buffer, "Peso: %d kg", peso);
    Lcd_Set_Cursor(2,1);
    Lcd_Write_String(buffer);
    
    sprintf(buffer, "30d: + %d kg", cresc);
    Lcd_Set_Cursor(3,1);
    Lcd_Write_String(buffer);
    
    sprintf(buffer, "Manejo: %d dias | Bat %d %%", cresc, manejoDias);
    Lcd_Set_Cursor(4,1);
    Lcd_Write_String(buffer);
}

void inicializarInputAnalogico(void){
    T_INT_TRIS   = 1;
    T_EXT_TRIS   = 1;
    PESO_TRIS    = 1; 
    BATERIA_TRIS = 1;
    
    ADCON1bits.ADFM  = 1;     // Resultado justificado à direita
    ADCON1bits.PCFG1 = 1;     // Selecao de pinos
    
    ADCON0bits.ADCS1 = 0;     // velocidade do oscilador em 4Mhz
    ADCON0bits.ADCS0 = 1;       
}

int lerTemperatura(bit sensor){ // 1 = interno e 0 = externo
    ADCON0bits.CHS2 = 0;
    ADCON0bits.CHS1 = 0;
    
    if(sensor){ // lê o canal de temperatura interna no RA0/AN0
        ADCON0bits.CHS0 = 0;
    } 
    else{ // lê o canal de temperatura externa no RA1/AN1
        ADCON0bits.CHS0 = 1;       // canal 1 (001) = externa            
    }
    
    ADCON0bits.ADON  = 1; //liga o conversor
    
    int leitura = converter();  //leitura recebe a juncao das partes do valor
    
    return leitura * 49 / 10; //para evitar o estouro do int é usado uma aproximação com perda de 0,27% no lugar da REF / bits a/d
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
    ADCON0bits.CHS1 = 1; //selecao canal
    ADCON0bits.CHS0 = 0;
    
    ADCON0bits.ADON  = 1; //liga o conversor
    
    int leitura = converter();
    
    return leitura * BATERIA_PASSO;
}

int converter(void)
{
    __delay_us(100);
    ADCON0bits.GO_nDONE = 1; //começa a conversão
    while(ADCON0bits.GO_nDONE); //espera 
    
    return (ADRESH << 8) | ADRESL;
}
    
