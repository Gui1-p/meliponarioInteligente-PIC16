/*
 * File:   mainFunctions.c
 * Author: Isis Valois Sampaio e Guilherme Paiva Peres
 *
 * Created on 12 de Novembro de 2026, 19:43
 */

#ifndef MAINFUCNTIONS_H
#define MAINFUCNTIONS_H


#include <xc.h>
#include <stdint.h>     // uint32_t usado no prototipo de atualizarDisplay
#include "config.h"

void atualizarDisplay(int tempInt, int tempExt, int peso, int pesoRet, int bat, uint32_t dias);
void inicializarInputAnalogico(void);
int lerTemperatura(int sensor);
int lerPeso(void);
int lerBateria(void);
int converter(void);

/*
 funcoes:
 *      - leitura da balanca
 *      - temperatura interna
 *      - temperatura externa
 *      - logs
 *      - ajustes de temperatura
 *      - leitura da bateria
 */

#endif