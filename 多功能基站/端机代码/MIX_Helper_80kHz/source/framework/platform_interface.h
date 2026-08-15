#ifndef PLATFORM_INTERFACE_H
#define PLATFORM_INTERFACE_H

#include "fm15f3xx.h"

void __disable_interrupt(uint32_t *enable_bits, uint32_t len);
void __restore_interrupt(uint32_t *enable_bits, uint32_t len);

#endif
