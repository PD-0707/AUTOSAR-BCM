/**
 * SSAS - Simple Smart Automotive Software
 * Copyright (C) 2021-2026 Parai Wang <parai@foxmail.com>
 *
 * Generated at Sat Nov 28 20:15:31 2026
 */
#ifndef RTE_WIPERCONTROL_H
#define RTE_WIPERCONTROL_H
#include "Rte_Type.h"


/* Rte_Read_<PortName>_<DataElementName>(<DataType>* value); */
Std_ReturnType Rte_Read_RainSensor_R_RainIntensity(UInt8 *data);
Std_ReturnType Rte_Read_RainSensor_R_RainSampleTimeStamp(UInt32 *data);
Std_ReturnType Rte_Read_RainSensor_R_RainSampleAvailable(Boolean *data);
Std_ReturnType Rte_Read_DriverInput_R_WiperMode(UInt8 *data);
Std_ReturnType Rte_Read_DriverInput_R_ManualButtonState(UInt8 *data);
Std_ReturnType Rte_Read_MotorFeedback_R_MotorFault(Boolean *data);
Std_ReturnType Rte_Read_DiagnosticCommand_R_ResetRequest(Boolean *data);
Std_ReturnType Rte_Read_SystemTime_R_CurrentTimeMs(UInt32 *data);

/* Rte_Write_<PortName>_<DataElementName>(<DataType> value); */
Std_ReturnType Rte_Write_WiperCommand_P_MotorRequest(UInt8 data);
Std_ReturnType Rte_Write_WiperStatus_P_HealthStatus(UInt8 data);
Std_ReturnType Rte_Write_WiperStatus_P_RainRangeFault(Boolean data);
Std_ReturnType Rte_Write_WiperStatus_P_RainStaleFault(Boolean data);
Std_ReturnType Rte_Write_WiperStatus_P_MotorFaultLatched(Boolean data);
Std_ReturnType Rte_Write_WiperStatus_P_InvalidModeFault(Boolean data);

/* Runnable */
void WiperControl_Init(void);
void WiperControl_Run(void);
#endif /* RTE_WIPERCONTROL_H */

