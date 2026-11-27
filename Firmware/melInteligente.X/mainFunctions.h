/*
 * File:   mainFunctions.c
 * Author: Ísis Valois Sampaio e Guilherme Paiva Peres
 *
 * Created on 12 de Novembro de 2026, 19:43
 */

#ifndef MAINFUCNTIONS_H
#define MAINFUCNTIONS_H


#include <xc.h>
#include "config.h"

void inicializarInputAnalogico(void);
int lerTemperatura(bit sensor);
int lerPeso(void);
int lerBateria();
int converter(void);


/*
 funções:
 *      - leitura da balança
 *      - temperatura interna
 *      - temperatura externa
 *      - logs
 *      - ajustes de temperatura
 *      - leitura da bateria
 */
#endif