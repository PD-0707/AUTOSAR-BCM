#include <Arduino.h>
#include "lighting_control.h"
#include "lighting_verification.h"

namespace
{
    LightingInputs inputs{};
    LightingOutputs outputs{};
    LightingInternalState state{};

    uint32_t now = 0;
    uint16_t passed = 0;
    uint16_t failed = 0;

    void Check(const char *name, int expected, int actual)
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
                "[FAIL] %s | Expected: %d | Actual: %d\n",
                name, expected, actual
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

        Lighting_Init(&state, &outputs);

        inputs.mode = LIGHTING_MODE_AUTO;
        inputs.ambientLight = 70;
        inputs.ambientSampleAvailable = true;
    }

    // Execute with a fresh sensor sample
    void Update(uint32_t time, uint8_t light)
    {
        now = time;

        inputs.ambientLight = light;
        inputs.ambientSampleTimeStamp = now;
        inputs.ambientSampleAvailable = true;

        Lighting_Update(
            &inputs, &state, &outputs, now
        );
    }

    // Maintain fresh readings at intervals <= 100 ms
    void HoldUntil(uint32_t endTime, uint8_t light)
    {
        while (now != endTime)
        {
            uint32_t remaining = endTime - now;
            uint32_t step =
                remaining > 100U ? 100U : remaining;

            Update(now + step, light);
        }
    }

    // ========================================
    // GROUP 1: INITIALIZATION
    // ========================================

    void TestInitialization()
    {
        Group("Initialization");
        Reset();

        Check("Initial headlight OFF",
              HEADLIGHT_OFF, outputs.headlightRequest);

        Check("Initial automatic state OFF",
              HEADLIGHT_OFF, state.autoRequest);

        Check("Initial pending request OFF",
              HEADLIGHT_OFF, state.pendingRequest);

        Check("No pending transition",
              false, state.transitionPending);

        Check("Initial timer zero",
              0, state.transitionStartTime);

        Check("Initial range fault clear",
              false, outputs.ambientRangeFault);

        Check("Initial stale fault clear",
              false, outputs.ambientStaleFault);

        Check("Initial mode fault clear",
              false, outputs.invalidModeFault);
    }

    // ========================================
    // GROUP 2: HYSTERESIS
    // ========================================

    void TestHysteresis()
    {
        Group("Hysteresis");

        struct TestCase
        {
            uint8_t light;
            HeadlightRequest previous;
            HeadlightRequest expected;
        };

        const TestCase cases[] =
        {
            {0,   HEADLIGHT_OFF, HEADLIGHT_ON},
            {29,  HEADLIGHT_OFF, HEADLIGHT_ON},
            {30,  HEADLIGHT_OFF, HEADLIGHT_ON},
            {31,  HEADLIGHT_OFF, HEADLIGHT_OFF},
            {31,  HEADLIGHT_ON,  HEADLIGHT_ON},
            {37,  HEADLIGHT_OFF, HEADLIGHT_OFF},
            {37,  HEADLIGHT_ON,  HEADLIGHT_ON},
            {44,  HEADLIGHT_ON,  HEADLIGHT_ON},
            {45,  HEADLIGHT_ON,  HEADLIGHT_OFF},
            {46,  HEADLIGHT_ON,  HEADLIGHT_OFF},
            {100, HEADLIGHT_ON,  HEADLIGHT_OFF}
        };

        for (const auto &test : cases)
        {
            char name[80];

            snprintf(
                name, sizeof(name),
                "Light=%u Previous=%d",
                test.light, test.previous
            );

            Check(
                name,
                test.expected,
                Lighting_GetAutoRequest(
                    test.light, test.previous
                )
            );
        }
    }

    // ========================================
    // GROUP 3: ACTIVATION TIMING
    // ========================================

    void TestActivationTiming()
    {
        Group("Activation Timing");
        Reset();

        Update(0, 70);
        Update(100, 30);

        Check("Darkness starts pending transition",
              true, state.transitionPending);

        Check("Pending request ON",
              HEADLIGHT_ON, state.pendingRequest);

        Check("Timer starts at 100 ms",
              100, state.transitionStartTime);

        Check("No immediate activation",
              HEADLIGHT_OFF, outputs.headlightRequest);

        HoldUntil(599, 30);

        Check("OFF after 499 ms darkness",
              HEADLIGHT_OFF, outputs.headlightRequest);

        Check("Timer start remains unchanged",
              100, state.transitionStartTime);

        Update(600, 30);

        Check("ON after exactly 500 ms",
              HEADLIGHT_ON, outputs.headlightRequest);

        Check("Transition completed",
              false, state.transitionPending);

        Update(700, 37);

        Check("Retains ON inside hysteresis band",
              HEADLIGHT_ON, outputs.headlightRequest);
    }

    // ========================================
    // GROUP 4: DEACTIVATION TIMING
    // ========================================

    void TestDeactivationTiming()
    {
        Group("Deactivation Timing");
        Reset();

        inputs.mode = LIGHTING_MODE_ON;
        Update(0, 20);

        inputs.mode = LIGHTING_MODE_AUTO;
        Update(100, 45);

        Check("Brightness starts pending transition",
              true, state.transitionPending);

        Check("Pending request OFF",
              HEADLIGHT_OFF, state.pendingRequest);

        Check("No immediate deactivation",
              HEADLIGHT_ON, outputs.headlightRequest);

        HoldUntil(2099, 45);

        Check("ON after 1999 ms brightness",
              HEADLIGHT_ON, outputs.headlightRequest);

        Update(2100, 45);

        Check("OFF after exactly 2000 ms",
              HEADLIGHT_OFF, outputs.headlightRequest);

        Check("Transition completed",
              false, state.transitionPending);

        Update(2200, 37);

        Check("Retains OFF inside hysteresis band",
              HEADLIGHT_OFF, outputs.headlightRequest);
    }

    // ========================================
    // GROUP 5: INTERRUPTED TRANSITIONS
    // ========================================

    void TestInterruptedTransitions()
    {
        Group("Interrupted Transitions");
        Reset();

        Update(0, 70);
        Update(100, 20);
        Update(200, 20);
        Update(300, 37);

        Check("Deadband cancels darkness timer",
              false, state.transitionPending);

        Check("Headlight remains OFF",
              HEADLIGHT_OFF, outputs.headlightRequest);

        Update(400, 20);

        Check("New darkness timer starts",
              true, state.transitionPending);

        Check("Timer restarted at 400 ms",
              400, state.transitionStartTime);

        HoldUntil(899, 20);

        Check("Old darkness duration not accumulated",
              HEADLIGHT_OFF, outputs.headlightRequest);

        Update(900, 20);

        Check("ON after new complete interval",
              HEADLIGHT_ON, outputs.headlightRequest);

        Update(1000, 70);
        HoldUntil(1500, 70);
        Update(1600, 37);

        Check("Deadband cancels brightness timer",
              false, state.transitionPending);

        Check("Headlight remains ON",
              HEADLIGHT_ON, outputs.headlightRequest);

        Update(1700, 70);
        HoldUntil(3699, 70);

        Check("Old brightness duration not accumulated",
              HEADLIGHT_ON, outputs.headlightRequest);

        Update(3700, 70);

        Check("OFF after new brightness interval",
              HEADLIGHT_OFF, outputs.headlightRequest);
    }

    // ========================================
    // GROUP 6: SENSOR DIAGNOSTICS
    // ========================================

    void TestSensorDiagnostics()
    {
        Group("Sensor Diagnostics");
        Reset();

        Update(0, 100);

        Check("100 is valid",
              false, outputs.ambientRangeFault);

        Update(100, 101);

        Check("101 produces range fault",
              true, outputs.ambientRangeFault);

        Check("Range fault fallback ON",
              HEADLIGHT_ON, outputs.headlightRequest);

        Update(200, 255);

        Check("255 produces range fault",
              true, outputs.ambientRangeFault);

        Update(300, 70);

        Check("Valid reading clears range fault",
              false, outputs.ambientRangeFault);

        Lighting_Update(
            &inputs, &state, &outputs, 599
        );

        Check("Sample age 299 ms is valid",
              false, outputs.ambientStaleFault);

        Lighting_Update(
            &inputs, &state, &outputs, 600
        );

        Check("Sample age 300 ms is stale",
              true, outputs.ambientStaleFault);

        Check("Stale sensor fallback ON",
              HEADLIGHT_ON, outputs.headlightRequest);

        inputs.ambientSampleAvailable = false;

        Lighting_Update(
            &inputs, &state, &outputs, 700
        );

        Check("Unavailable sample detected",
              true, outputs.ambientStaleFault);

        Check("Unavailable sample fallback ON",
              HEADLIGHT_ON, outputs.headlightRequest);

        Update(800, 70);

        Check("Fresh sample clears stale fault",
              false, outputs.ambientStaleFault);

        // Simultaneous range and stale faults
        inputs.ambientLight = 150;

        Lighting_Update(
            &inputs, &state, &outputs, 1100
        );

        Check("Simultaneous range fault",
              true, outputs.ambientRangeFault);

        Check("Simultaneous stale fault",
              true, outputs.ambientStaleFault);
    }

    // ========================================
    // GROUP 7: FAULT RECOVERY
    // ========================================

    void TestFaultRecovery()
    {
        Group("Fault Recovery");
        Reset();

        Update(0, 70);
        Update(100, 20);

        Check("Darkness transition pending",
              true, state.transitionPending);

        Update(200, 150);

        Check("Fault immediately requests ON",
              HEADLIGHT_ON, outputs.headlightRequest);

        Check("Fault cancels pending transition",
              false, state.transitionPending);

        Update(300, 70);

        Check("Recovery clears range fault",
              false, outputs.ambientRangeFault);

        Check("Recovery starts brightness timer",
              true, state.transitionPending);

        Check("Recovery does not immediately switch OFF",
              HEADLIGHT_ON, outputs.headlightRequest);

        HoldUntil(2299, 70);

        Check("Fallback ON after 1999 ms",
              HEADLIGHT_ON, outputs.headlightRequest);

        Update(2300, 70);

        Check("Normal OFF restored after 2000 ms",
              HEADLIGHT_OFF, outputs.headlightRequest);

        Update(2400, 150);
        Update(2500, 70);
        Update(2600, 150);

        Check("Repeated fault cancels recovery",
              false, state.transitionPending);

        Check("Repeated fault maintains ON",
              HEADLIGHT_ON, outputs.headlightRequest);
    }

    // ========================================
    // GROUP 8: MODE ARBITRATION
    // ========================================

    void TestModeArbitration()
    {
        Group("Mode Arbitration");
        Reset();

        inputs.mode = LIGHTING_MODE_OFF;
        Update(0, 0);

        Check("Manual OFF overrides darkness",
              HEADLIGHT_OFF, outputs.headlightRequest);

        Update(100, 150);

        Check("Manual OFF remains independent of fault",
              HEADLIGHT_OFF, outputs.headlightRequest);

        Check("Fault still reported in manual OFF",
              true, outputs.ambientRangeFault);

        inputs.mode = LIGHTING_MODE_ON;
        Update(200, 100);

        Check("Manual ON overrides brightness",
              HEADLIGHT_ON, outputs.headlightRequest);

        Update(300, 150);

        Check("Manual ON independent of sensor fault",
              HEADLIGHT_ON, outputs.headlightRequest);

        inputs.mode = 255;
        Update(400, 70);

        Check("Invalid mode detected",
              true, outputs.invalidModeFault);

        Check("Invalid mode fallback ON",
              HEADLIGHT_ON, outputs.headlightRequest);

        inputs.mode = LIGHTING_MODE_OFF;
        Update(500, 20);

        Check("Valid mode clears mode fault",
              false, outputs.invalidModeFault);

        Check("Manual OFF restored",
              HEADLIGHT_OFF, outputs.headlightRequest);

        inputs.mode = LIGHTING_MODE_AUTO;
        Update(600, 20);

        Check("AUTO starts darkness confirmation",
              true, state.transitionPending);

        inputs.mode = LIGHTING_MODE_OFF;
        Update(700, 20);

        Check("Manual override cancels timer",
              false, state.transitionPending);

        inputs.mode = LIGHTING_MODE_AUTO;
        Update(800, 20);

        Check("AUTO re-entry starts new timer",
              800, state.transitionStartTime);

        HoldUntil(1299, 20);

        Check("Previous timer not reused",
              HEADLIGHT_OFF, outputs.headlightRequest);

        Update(1300, 20);

        Check("AUTO activation after new interval",
              HEADLIGHT_ON, outputs.headlightRequest);
    }

    // ========================================
    // GROUP 9: TIMESTAMP ROLLOVER
    // ========================================

    void TestTimestampRollover()
    {
        Group("Timestamp Rollover");
        Reset();

        uint32_t start = UINT32_MAX - 199U;

        Update(start, 20);

        Check("Transition begins before rollover",
              true, state.transitionPending);

        HoldUntil(start + 499U, 20);

        Check("OFF at 499 ms across rollover",
              HEADLIGHT_OFF, outputs.headlightRequest);

        Update(start + 500U, 20);

        Check("ON at 500 ms across rollover",
              HEADLIGHT_ON, outputs.headlightRequest);

        Reset();

        inputs.ambientSampleTimeStamp =
            UINT32_MAX - 49U;

        inputs.ambientSampleAvailable = true;

        Lighting_Update(
            &inputs, &state, &outputs, 50
        );

        Check("Fresh sample across rollover",
              false, outputs.ambientStaleFault);

        Lighting_Update(
            &inputs, &state, &outputs, 249
        );

        Check("299 ms age across rollover",
              false, outputs.ambientStaleFault);

        Lighting_Update(
            &inputs, &state, &outputs, 250
        );

        Check("300 ms stale across rollover",
              true, outputs.ambientStaleFault);
    }
}

// ============================================
// PUBLIC VERIFICATION ENTRY POINT
// ============================================

bool Lighting_RunVerification()
{
    passed = 0;
    failed = 0;

    Serial.println("\n");
    Serial.println("================================");
    Serial.println(" BCM LIGHTING VERIFICATION");
    Serial.println("================================");

    TestInitialization();
    TestHysteresis();
    TestActivationTiming();
    TestDeactivationTiming();
    TestInterruptedTransitions();
    TestSensorDiagnostics();
    TestFaultRecovery();
    TestModeArbitration();
    TestTimestampRollover();

    uint16_t total = passed + failed;

    Serial.println("\n================================");
    Serial.println(" LIGHTING VERIFICATION SUMMARY");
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