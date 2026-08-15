#include "platform_interface.h"

/* ∆¡±Œ÷–∂œ */
void __disable_interrupt(uint32_t *enable_bits, uint32_t len)
{

    __COMPILER_BARRIER();
    for (int i = 0; i < len; i++) {
    	enable_bits[i] = NVIC->ISER[i];
    	NVIC->ICER[i] = 0xFFFFFFFF;
	}	
    __COMPILER_BARRIER();
}

/* ª÷∏¥÷–∂œ */
void __restore_interrupt(uint32_t *enable_bits, uint32_t len)
{
    for (int i = 0; i < len; i++) {
    	NVIC->ISER[i] = enable_bits[i];
	}
    __DSB();
    __ISB();
}
