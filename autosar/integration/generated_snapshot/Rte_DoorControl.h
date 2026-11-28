/**
 * SSAS - Simple Smart Automotive Software
 * Copyright (C) 2021-2026 Parai Wang <parai@foxmail.com>
 *
 * Generated at Sat Nov 28 20:15:31 2026
 */
#ifndef RTE_DOORCONTROL_H
#define RTE_DOORCONTROL_H
#include "Rte_Type.h"


/* Rte_Read_<PortName>_<DataElementName>(<DataType>* value); */
Std_ReturnType Rte_Read_DoorFL_R_RawState(UInt8 *data);
Std_ReturnType Rte_Read_DoorFL_R_SampleTimeStamp(UInt32 *data);
Std_ReturnType Rte_Read_DoorFL_R_SampleAvailable(Boolean *data);
Std_ReturnType Rte_Read_DoorFR_R_RawState(UInt8 *data);
Std_ReturnType Rte_Read_DoorFR_R_SampleTimeStamp(UInt32 *data);
Std_ReturnType Rte_Read_DoorFR_R_SampleAvailable(Boolean *data);
Std_ReturnType Rte_Read_DoorRL_R_RawState(UInt8 *data);
Std_ReturnType Rte_Read_DoorRL_R_SampleTimeStamp(UInt32 *data);
Std_ReturnType Rte_Read_DoorRL_R_SampleAvailable(Boolean *data);
Std_ReturnType Rte_Read_DoorRR_R_RawState(UInt8 *data);
Std_ReturnType Rte_Read_DoorRR_R_SampleTimeStamp(UInt32 *data);
Std_ReturnType Rte_Read_DoorRR_R_SampleAvailable(Boolean *data);
Std_ReturnType Rte_Read_VehicleState_R_VehicleMoving(Boolean *data);
Std_ReturnType Rte_Read_DoorTime_R_CurrentTimeMs(UInt32 *data);

/* Rte_Write_<PortName>_<DataElementName>(<DataType> value); */
Std_ReturnType Rte_Write_DoorStatus_P_FrontLeftStatus(UInt8 data);
Std_ReturnType Rte_Write_DoorStatus_P_FrontRightStatus(UInt8 data);
Std_ReturnType Rte_Write_DoorStatus_P_RearLeftStatus(UInt8 data);
Std_ReturnType Rte_Write_DoorStatus_P_RearRightStatus(UInt8 data);
Std_ReturnType Rte_Write_DoorStatus_P_OpenDoorMask(UInt8 data);
Std_ReturnType Rte_Write_DoorStatus_P_UnknownDoorMask(UInt8 data);
Std_ReturnType Rte_Write_DoorStatus_P_AnyDoorOpen(Boolean data);
Std_ReturnType Rte_Write_DoorCommand_P_DoorAjarWarning(Boolean data);
Std_ReturnType Rte_Write_DoorCommand_P_InteriorLightRequest(Boolean data);
Std_ReturnType Rte_Write_DoorDiagnostic_P_RangeFaultMask(UInt8 data);
Std_ReturnType Rte_Write_DoorDiagnostic_P_StaleFaultMask(UInt8 data);
Std_ReturnType Rte_Write_DoorDiagnostic_P_BatterySaverActive(Boolean data);

/* Runnable */
void DoorControl_Init(void);
void DoorControl_Run(void);
#endif /* RTE_DOORCONTROL_H */

