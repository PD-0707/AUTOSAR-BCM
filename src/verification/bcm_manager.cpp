#include <Arduino.h>
#include "bcm_manager.h"
#include "bcm_verification.h"

namespace
{
    BcmInputs inputs{};
    BcmOutputs outputs{};
    BcmInternalState state{};

    uint32_t now = 0;
    uint16_t passed = 0;
    uint16_t failed = 0;

    void Check(const char *name,
               uint32_t expected,
               uint32_t actual)
    {
        if (expected == actual)
        {
            passed++;
            Serial.printf("[PASS] %s\n", name);
        }
        else
        {
            failed++;

            Serial.printf(
                "[FAIL] %s | Expected: 0x%08lX"
                " | Actual: 0x%08lX\n",
                name,
                (unsigned long)expected,
                (unsigned long)actual
            );
        }
    }

    void Group(const char *name)
    {
        Serial.printf("\n===== %s =====\n", name);
    }

    void Reset()
    {
        inputs = {};
        outputs = {};
        state = {};

        now = 0;

        Bcm_Init(&state, &outputs);

        inputs.wiper.mode = WIPERMODE_AUTO;
        inputs.wiper.rainIntensity = 80;
        inputs.wiper.button = BCM_BUTTON_RELEASED;

        inputs.lighting.mode = LIGHTING_MODE_AUTO;
        inputs.lighting.ambientLight = 20;

        inputs.door.vehicleMoving = true;

        for (uint8_t i = 0; i < BCM_DOOR_COUNT; i++)
        {
            inputs.door.doors[i].rawState = 0;
        }
    }

    void FreshSamples(uint32_t time)
    {
        inputs.wiper.rainSampleAvailable = true;
        inputs.wiper.rainSampleTimeStamp = time;

        inputs.lighting.ambientSampleAvailable = true;
        inputs.lighting.ambientSampleTimeStamp = time;

        for (uint8_t i = 0; i < BCM_DOOR_COUNT; i++)
        {
            inputs.door.doors[i].sampleAvailable = true;
            inputs.door.doors[i].sampleTimeStamp = time;
        }
    }

    void Update(uint32_t time)
    {
        now = time;

        FreshSamples(now);

        Bcm_Update(
            &inputs,
            &state,
            &outputs,
            now
        );
    }

    void HoldUntil(uint32_t endTime)
    {
        while (now != endTime)
        {
            uint32_t remaining = endTime - now;

            uint32_t step =
                remaining > 10U ? 10U : remaining;

            Update(now + step);
        }
    }

    void NormalOperation()
    {
        Update(0);
        HoldUntil(500);
    }

    // =====================================
    // GROUP 1: STARTUP AND READINESS
    // =====================================

    void TestStartup()
    {
        Group("Startup and Readiness");

        Reset();

        Check("System initially not ready",
              false, outputs.systemReady);

        Check("Wiper initially OFF",
              MOTOR_OPERATION_OFF,
              outputs.wiper.motorRequest);

        Check("Headlights initially OFF",
              HEADLIGHT_OFF,
              outputs.lighting.headlightRequest);

        Check("All doors initially UNKNOWN",
              0x0F, outputs.door.unknownDoorMask);

        Check("Diagnostic history initially clear",
              0, outputs.diagnostics.historicalFaultMask);

        Update(0);

        Check("Not ready during door confirmation",
              false, outputs.systemReady);

        HoldUntil(49);

        Check("Not ready before debounce completion",
              false, outputs.systemReady);

        Update(50);

        Check("System ready after door confirmation",
              true, outputs.systemReady);

        Check("All controllers executed",
              true,
              state.wiperExecuted &&
              state.lightingExecuted &&
              state.doorExecuted);

        Check("No active faults",
              0, outputs.diagnostics.activeFaultMask);
    }

    // =====================================
    // GROUP 2: NORMAL OPERATION
    // =====================================

    void TestNormalOperation()
    {
        Group("Normal Operation");

        Reset();
        NormalOperation();

        Check("Automatic wiper HIGH",
              MOTOR_OPERATION_HIGH,
              outputs.wiper.motorRequest);

        Check("Automatic headlights ON",
              HEADLIGHT_ON,
              outputs.lighting.headlightRequest);

        Check("All doors closed",
              0, outputs.door.openDoorMask);

        Check("No door warning",
              false, outputs.door.doorAjarWarning);

        Check("Interior light OFF",
              false, outputs.door.interiorLightRequest);

        Check("BCM health NORMAL",
              BCM_HEALTH_NORMAL,
              outputs.diagnostics.health);

        Check("System ready",
              true, outputs.systemReady);
    }

    // =====================================
    // GROUP 3: FAULT CONTAINMENT
    // =====================================

    void TestFaultContainment()
    {
        Group("Fault Containment");

        Reset();
        NormalOperation();

        inputs.door.doors[0].rawState = 1;

        Update(510);
        HoldUntil(560);

        inputs.wiper.motorFault = true;

        Update(570);

        Check("Faulty wiper motor OFF",
              MOTOR_OPERATION_OFF,
              outputs.wiper.motorRequest);

        Check("Motor fault latched",
              true, outputs.wiper.motorFaultLatched);

        Check("Headlights remain ON",
              HEADLIGHT_ON,
              outputs.lighting.headlightRequest);

        Check("Door warning remains active",
              true, outputs.door.doorAjarWarning);

        Check("Interior light remains ON",
              true, outputs.door.interiorLightRequest);

        Check("Only motor diagnostic bit active",
              BCM_FAULT_WIPER_MOTOR,
              outputs.diagnostics.activeFaultMask);

        Check("BCM health DEGRADED",
              BCM_HEALTH_DEGRADED,
              outputs.diagnostics.health);

        Check("System remains ready",
              true, outputs.systemReady);
    }

    // =====================================
    // GROUP 4: SIMULTANEOUS FAULTS
    // =====================================

    void TestSimultaneousFaults()
    {
        Group("Simultaneous Faults");

        Reset();
        NormalOperation();

        inputs.wiper.rainIntensity = 255;
        inputs.wiper.motorFault = true;

        inputs.lighting.ambientLight = 255;

        inputs.door.doors[0].rawState = 255;
        inputs.door.doors[3].rawState = 255;

        Update(510);

        uint32_t expected =
            BCM_FAULT_WIPER_RANGE |
            BCM_FAULT_WIPER_MOTOR |
            BCM_FAULT_LIGHT_RANGE |
            BCM_FAULT_DOOR_FL_RANGE |
            BCM_FAULT_DOOR_RR_RANGE;

        Check("All simultaneous faults aggregated",
              expected,
              outputs.diagnostics.activeFaultMask);

        Check("All faults newly active",
              expected,
              outputs.diagnostics.newlyActiveMask);

        Check("All faults retained in history",
              expected,
              outputs.diagnostics.historicalFaultMask);

        Check("Door range mask correct",
              0x09, outputs.door.rangeFaultMask);

        Check("Wiper inhibited",
              MOTOR_OPERATION_OFF,
              outputs.wiper.motorRequest);

        Check("Lighting fallback ON",
              HEADLIGHT_ON,
              outputs.lighting.headlightRequest);

        Check("Unknown door warning active",
              true, outputs.door.doorAjarWarning);

        Check("Unknown doors prevent readiness",
              false, outputs.systemReady);

        Update(520);

        Check("Persistent faults not newly active",
              0, outputs.diagnostics.newlyActiveMask);

        Check("No faults cleared",
              0, outputs.diagnostics.newlyClearedMask);
    }

    // =====================================
    // GROUP 5: FAULT LIFECYCLE
    // =====================================

    void TestFaultLifecycle()
    {
        Group("Fault Lifecycle");

        Reset();
        NormalOperation();

        inputs.wiper.motorFault = true;
        Update(510);

        Check("Motor fault newly active",
              BCM_FAULT_WIPER_MOTOR,
              outputs.diagnostics.newlyActiveMask);

        Update(520);

        Check("Repeated fault not newly active",
              0, outputs.diagnostics.newlyActiveMask);

        inputs.wiper.motorFault = false;
        Update(530);

        Check("Motor fault remains latched",
              BCM_FAULT_WIPER_MOTOR,
              outputs.diagnostics.activeFaultMask);

        inputs.wiper.resetRequest = true;
        Update(540);

        Check("Reset clears active motor fault",
              0, outputs.diagnostics.activeFaultMask);

        Check("Motor fault newly cleared",
              BCM_FAULT_WIPER_MOTOR,
              outputs.diagnostics.newlyClearedMask);

        Check("Motor fault retained historically",
              BCM_FAULT_WIPER_MOTOR,
              outputs.diagnostics.historicalFaultMask);

        Check("Health returns to NORMAL",
              BCM_HEALTH_NORMAL,
              outputs.diagnostics.health);

        Update(550);

        Check("Cleared transition lasts one update",
              0, outputs.diagnostics.newlyClearedMask);

        inputs.wiper.resetRequest = false;
        inputs.wiper.motorFault = true;

        Update(560);

        Check("Recurring fault detected again",
              BCM_FAULT_WIPER_MOTOR,
              outputs.diagnostics.newlyActiveMask);
    }

    // =====================================
    // GROUP 6: DIFFERENT RECOVERY POLICIES
    // =====================================

    void TestRecovery()
    {
        Group("Different Recovery Policies");

        Reset();
        NormalOperation();

        inputs.wiper.rainIntensity = 255;
        inputs.lighting.ambientLight = 255;
        inputs.door.doors[1].rawState = 255;

        Update(510);

        uint32_t expected =
            BCM_FAULT_WIPER_RANGE |
            BCM_FAULT_LIGHT_RANGE |
            BCM_FAULT_DOOR_FR_RANGE;

        Check("Three subsystem faults active",
              expected,
              outputs.diagnostics.activeFaultMask);

        inputs.wiper.rainIntensity = 80;
        inputs.lighting.ambientLight = 20;
        inputs.door.doors[1].rawState = 0;

        Update(520);

        Check("Lighting and door range faults clear",
              BCM_FAULT_LIGHT_RANGE |
              BCM_FAULT_DOOR_FR_RANGE,
              outputs.diagnostics.newlyClearedMask);

        Check("Rain fault still qualified active",
              BCM_FAULT_WIPER_RANGE,
              outputs.diagnostics.activeFaultMask);

        Check("Recovering door remains UNKNOWN",
              DOOR_UNKNOWN,
              outputs.door.doorStatus[1]);

        Update(530);

        Check("Two rain samples insufficient",
              BCM_FAULT_WIPER_RANGE,
              outputs.diagnostics.activeFaultMask);

        Update(540);

        Check("Three healthy rain samples recover",
              0, outputs.diagnostics.activeFaultMask);

        Check("System still awaiting door confirmation",
              false, outputs.systemReady);

        HoldUntil(570);

        Check("Door recovery completed",
              DOOR_CLOSED,
              outputs.door.doorStatus[1]);

        Check("System ready again",
              true, outputs.systemReady);

        Check("All historical faults retained",
              expected,
              outputs.diagnostics.historicalFaultMask);
    }

    // =====================================
    // GROUP 7: ALL DIAGNOSTIC BITS
    // =====================================

    void TestAllFaultBits()
    {
        Group("Diagnostic Bit Mapping");

        WiperOutputs wiper{};
        LightingOutputs lighting{};
        DoorOutputs door{};
        BcmDiagnosticStatus diagnostics{};

        FaultManager_Init(&diagnostics);

        wiper.rainRangeFault = true;
        wiper.rainStaleFault = true;
        wiper.motorFaultLatched = true;
        wiper.invalidModeFault = true;

        lighting.ambientRangeFault = true;
        lighting.ambientStaleFault = true;
        lighting.invalidModeFault = true;

        door.rangeFaultMask = 0x0F;
        door.staleFaultMask = 0x0F;

        FaultManager_Update(
            &wiper, &lighting, &door, &diagnostics
        );

        Check("All 15 fault bits set",
              0x00007FFF,
              diagnostics.activeFaultMask);

        Check("All bits newly active",
              0x00007FFF,
              diagnostics.newlyActiveMask);

        Check("All bits historically recorded",
              0x00007FFF,
              diagnostics.historicalFaultMask);

        wiper = {};
        lighting = {};
        door = {};

        FaultManager_Update(
            &wiper, &lighting, &door, &diagnostics
        );

        Check("All active bits clear",
              0, diagnostics.activeFaultMask);

        Check("All cleared transitions detected",
              0x00007FFF,
              diagnostics.newlyClearedMask);

        Check("History remains intact",
              0x00007FFF,
              diagnostics.historicalFaultMask);

        door.rangeFaultMask = 0xF0;
        door.staleFaultMask = 0xF0;

        FaultManager_Update(
            &wiper, &lighting, &door, &diagnostics
        );

        Check("Unsupported door bits ignored",
              0, diagnostics.activeFaultMask);
    }

    // =====================================
    // GROUP 8: INDEPENDENT EXECUTION
    // =====================================

    void TestIndependentExecution()
    {
        Group("Independent Execution");

        Reset();
        FreshSamples(0);

        Bcm_RunWiper(
            &inputs, &state, &outputs, 0
        );

        Check("Wiper executed",
              true, state.wiperExecuted);

        Check("Lighting not executed",
              false, state.lightingExecuted);

        Check("Door not executed",
              false, state.doorExecuted);

        Check("Wiper request updated",
              MOTOR_OPERATION_HIGH,
              outputs.wiper.motorRequest);

        Check("Lighting request unchanged",
              HEADLIGHT_OFF,
              outputs.lighting.headlightRequest);

        Bcm_RunDiagnostics(&state, &outputs);

        Check("Partial execution not ready",
              false, outputs.systemReady);

        inputs.lighting.mode = LIGHTING_MODE_ON;

        Bcm_RunLighting(
            &inputs, &state, &outputs, 0
        );

        Check("Lighting executed",
              true, state.lightingExecuted);

        Check("Headlight request updated",
              HEADLIGHT_ON,
              outputs.lighting.headlightRequest);

        Check("Wiper request preserved",
              MOTOR_OPERATION_HIGH,
              outputs.wiper.motorRequest);

        for (uint32_t t = 0; t <= 50; t += 10)
        {
            FreshSamples(t);

            Bcm_RunDoor(
                &inputs, &state, &outputs, t
            );
        }

        Bcm_RunDiagnostics(&state, &outputs);

        Check("Door executed",
              true, state.doorExecuted);

        Check("Independent execution reaches readiness",
              true, outputs.systemReady);
    }

    // =====================================
    // GROUP 9: ECU REINITIALIZATION
    // =====================================

    void TestReinitialization()
    {
        Group("ECU Reinitialization");

        Reset();
        NormalOperation();

        inputs.wiper.motorFault = true;
        Update(510);

        Bcm_Init(&state, &outputs);

        Check("Active faults reset",
              0, outputs.diagnostics.activeFaultMask);

        Check("RAM fault history reset",
              0, outputs.diagnostics.historicalFaultMask);

        Check("Motor latch reset",
              false, outputs.wiper.motorFaultLatched);

        Check("Motor request OFF",
              MOTOR_OPERATION_OFF,
              outputs.wiper.motorRequest);

        Check("System not ready",
              false, outputs.systemReady);

        Check("Execution flags reset",
              false,
              state.wiperExecuted ||
              state.lightingExecuted ||
              state.doorExecuted);

        Check("Doors return to UNKNOWN",
              0x0F, outputs.door.unknownDoorMask);
    }
}

bool Bcm_RunVerification()
{
    passed = 0;
    failed = 0;

    Serial.println("\n================================");
    Serial.println(" BCM INTEGRATION VERIFICATION");
    Serial.println("================================");

    TestStartup();
    TestNormalOperation();
    TestFaultContainment();
    TestSimultaneousFaults();
    TestFaultLifecycle();
    TestRecovery();
    TestAllFaultBits();
    TestIndependentExecution();
    TestReinitialization();

    uint16_t total = passed + failed;

    Serial.println("\n================================");
    Serial.println(" BCM INTEGRATION SUMMARY");
    Serial.println("================================");

    Serial.printf("Total assertions : %u\n", total);
    Serial.printf("Passed           : %u\n", passed);
    Serial.printf("Failed           : %u\n", failed);

    Serial.printf(
        "Pass rate        : %.2f%%\n",
        total ? 100.0 * passed / total : 0.0
    );

    Serial.printf(
        "Overall result   : %s\n",
        failed == 0 ? "PASS" : "FAIL"
    );

    return failed == 0;
}