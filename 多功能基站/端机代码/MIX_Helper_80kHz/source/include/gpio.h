/**
 *****************************************************************************
 *                                                                           *
 *                 FMSH CONFIDENTIAL AND PROPRIETARY                         *
 *                                                                           *
 * This source code is the sole property of Fudan Micro.  Reproduction or    *
 * utilization of this source code in whole or in part is forbidden without  *
 * the prior written consent of FMSH.                                        *
 *                                                                           *
 * (c) Copyright FMSH. 2022. All rights reserved.                            *
 *                                                                           *
 *****************************************************************************
**/
#ifndef H_GPIO_H
#define H_GPIO_H

struct gpioops
{
  /* Command handler for the WRGPIO command
     - see maccmds.h, maccmd_scheduler.c, gpio.c
     - MAC EDS */
  int (*handle_write)(void);

  /* Command handler for the RDGPIO command
     - see maccmds.h, maccmd_scheduler.c, gpio.c
     - MAC EDS */
  int (*handle_read)(void);

  /* Command handler for the CFGGPIO command
     - see maccmds.h, maccmd_scheduler.c, gpio.c
     - MAC EDS */
  int (*handle_cfg)(void);

  unsigned int oem_gpio_avail;  
};

/* Initialization function - called by CSM at power up*/
extern int gpio_init(struct macops* themacops);

#endif //H_GPIO_H
