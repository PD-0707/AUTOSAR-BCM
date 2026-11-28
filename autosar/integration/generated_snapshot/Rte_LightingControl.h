/**
 * SSAS - Simple Smart Automotive Software
 * Copyright (C) 2021-2026 Parai Wang <parai@foxmail.com>
 *
 * Generated at Sat Nov 28 20:15:31 2026
 */
#ifndef RTE_LIGHTINGCONTROL_H
#define RTE_LIGHTINGCONTROL_H
#include "Rte_Type.h"


/* Rte_Read_<PortName>_<DataElementName>(<DataType>* value); */
Std_ReturnType Rte_Read_AmbientLight_R_AmbientLight(UInt8 *data);
Std_ReturnType Rte_Read_AmbientLight_R_SampleTimeStamp(UInt32 *data);
Std_ReturnType Rte_Read_AmbientLight_R_SampleAvailable(Boolean *data);
Std_ReturnType Rte_Read_LightingMode_R_LightingMode(UInt8 *data);
Std_ReturnType Rte_Read_LightingTime_R_CurrentTimeMs(UInt32 *data);

/* Rte_Write_<PortName>_<DataElementName>(<DataType> value); */
Std_ReturnType Rte_Write_HeadlightCommand_P_HeadlightRequest(UInt8 data);
Std_ReturnType Rte_Write_LightingStatus_P_RangeFault(Boolean data);
Std_ReturnType Rte_Write_LightingStatus_P_StaleFault(Boolean data);
Std_ReturnType Rte_Write_LightingStatus_P_InvalidModeFault(Boolean data);

/* Runnable */
void LightingControl_Init(void);
void LightingControl_Run(void);
#endif /* RTE_LIGHTINGCONTROL_H */

