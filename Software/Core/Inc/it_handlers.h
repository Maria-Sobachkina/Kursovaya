#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h"
#include "variables.h"

void Update_Leds(void);
void EXTI0_IRQHandler(void);
void EXTI1_IRQHandler(void);
void DMA2_Stream0_IRQHandler(void);
void TIM3_IRQHandler(void);
void SysTick_Handler(void);

#endif /* IT_HANDLERS_H */