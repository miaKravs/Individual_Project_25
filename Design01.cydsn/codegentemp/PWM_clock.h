/*******************************************************************************
* File Name: PWM_clock.h
* Version 2.20
*
*  Description:
*   Provides the function and constant definitions for the clock component.
*
*  Note:
*
********************************************************************************
* Copyright 2008-2012, Cypress Semiconductor Corporation.  All rights reserved.
* You may use this file only in accordance with the license, terms, conditions, 
* disclaimers, and limitations in the end user license agreement accompanying 
* the software package with which this file was provided.
*******************************************************************************/

#if !defined(CY_CLOCK_PWM_clock_H)
#define CY_CLOCK_PWM_clock_H

#include <cytypes.h>
#include <cyfitter.h>


/***************************************
*        Function Prototypes
***************************************/
#if defined CYREG_PERI_DIV_CMD

void PWM_clock_StartEx(uint32 alignClkDiv);
#define PWM_clock_Start() \
    PWM_clock_StartEx(PWM_clock__PA_DIV_ID)

#else

void PWM_clock_Start(void);

#endif/* CYREG_PERI_DIV_CMD */

void PWM_clock_Stop(void);

void PWM_clock_SetFractionalDividerRegister(uint16 clkDivider, uint8 clkFractional);

uint16 PWM_clock_GetDividerRegister(void);
uint8  PWM_clock_GetFractionalDividerRegister(void);

#define PWM_clock_Enable()                         PWM_clock_Start()
#define PWM_clock_Disable()                        PWM_clock_Stop()
#define PWM_clock_SetDividerRegister(clkDivider, reset)  \
    PWM_clock_SetFractionalDividerRegister((clkDivider), 0u)
#define PWM_clock_SetDivider(clkDivider)           PWM_clock_SetDividerRegister((clkDivider), 1u)
#define PWM_clock_SetDividerValue(clkDivider)      PWM_clock_SetDividerRegister((clkDivider) - 1u, 1u)


/***************************************
*             Registers
***************************************/
#if defined CYREG_PERI_DIV_CMD

#define PWM_clock_DIV_ID     PWM_clock__DIV_ID

#define PWM_clock_CMD_REG    (*(reg32 *)CYREG_PERI_DIV_CMD)
#define PWM_clock_CTRL_REG   (*(reg32 *)PWM_clock__CTRL_REGISTER)
#define PWM_clock_DIV_REG    (*(reg32 *)PWM_clock__DIV_REGISTER)

#define PWM_clock_CMD_DIV_SHIFT          (0u)
#define PWM_clock_CMD_PA_DIV_SHIFT       (8u)
#define PWM_clock_CMD_DISABLE_SHIFT      (30u)
#define PWM_clock_CMD_ENABLE_SHIFT       (31u)

#define PWM_clock_CMD_DISABLE_MASK       ((uint32)((uint32)1u << PWM_clock_CMD_DISABLE_SHIFT))
#define PWM_clock_CMD_ENABLE_MASK        ((uint32)((uint32)1u << PWM_clock_CMD_ENABLE_SHIFT))

#define PWM_clock_DIV_FRAC_MASK  (0x000000F8u)
#define PWM_clock_DIV_FRAC_SHIFT (3u)
#define PWM_clock_DIV_INT_MASK   (0xFFFFFF00u)
#define PWM_clock_DIV_INT_SHIFT  (8u)

#else 

#define PWM_clock_DIV_REG        (*(reg32 *)PWM_clock__REGISTER)
#define PWM_clock_ENABLE_REG     PWM_clock_DIV_REG
#define PWM_clock_DIV_FRAC_MASK  PWM_clock__FRAC_MASK
#define PWM_clock_DIV_FRAC_SHIFT (16u)
#define PWM_clock_DIV_INT_MASK   PWM_clock__DIVIDER_MASK
#define PWM_clock_DIV_INT_SHIFT  (0u)

#endif/* CYREG_PERI_DIV_CMD */

#endif /* !defined(CY_CLOCK_PWM_clock_H) */

/* [] END OF FILE */
