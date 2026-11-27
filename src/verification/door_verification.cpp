#include <Arduino.h>
#include "door_control.h"
#include "door_verification.h"

namespace
{
    DoorInputs inputs{};
    DoorOutputs outputs{};
    DoorInternalState state{};

    uint32_t now = 0;
    uint16_t passed = 0;
    uint16_t failed = 0;

    void Check(const char *name,
               int expected,
               int actual)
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

        Door_Init(&state, &outputs);

        for (uint8_t i = 0;
             i < BCM_DOOR_COUNT; i++)
        {
            inputs.doors[i].rawState = 0;
            inputs.doors[i].sampleAvailable = true;
        }
    }

    // Execute with fresh samples from all doors
    void Update(uint32_t time)
    {
        now = time;

        for (uint8_t i = 0;
             i < BCM_DOOR_COUNT; i++)
        {
            inputs.doors[i].sampleTimeStamp = now;
            inputs.doors[i].sampleAvailable = true;
        }

        Door_Update(
            &inputs, &state, &outputs, now
        );
    }

    // Execute without acquiring new samples
    void UpdateWithoutSamples(uint32_t time)
    {
        now = time;

        Door_Update(
            &inputs, &state, &outputs, now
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

    void ConfirmAllClosed()
    {
        Update(0);
        HoldUntil(50);
    }

    // ========================================
    // GROUP 1: INITIALIZATION
    // ========================================

    void TestInitialization()
    {
        Group("Initialization");
        Reset();

        for (uint8_t i = 0;
             i < BCM_DOOR_COUNT; i++)
        {
            Check("Initial door UNKNOWN",
                  DOOR_UNKNOWN,
                  outputs.doorStatus[i]);
        }

        Check("Initial unknown mask",
              0x0F, outputs.unknownDoorMask);

        Check("Initial open mask",
              0, outputs.openDoorMask);

        Check("Initial light OFF",
              false, outputs.interiorLightRequest);

        Check("Initial battery saver inactive",
              false, outputs.batterySaverActive);

        Check("Initial range fault mask clear",
              0, outputs.rangeFaultMask);

        Check("Initial stale fault mask clear",
              0, outputs.staleFaultMask);

        Update(0);
        HoldUntil(49);

        Check("Doors unknown before 50 ms",
              0x0F, outputs.unknownDoorMask);

        Update(50);

        Check("All doors confirmed closed",
              0, outputs.unknownDoorMask);
    }

    // ========================================
    // GROUP 2: DEBOUNCE BOUNDARIES
    // ========================================

    void TestDebounce()
    {
        Group("Debounce Boundaries");
        Reset();
        ConfirmAllClosed();

        inputs.doors[0].rawState = 1;

        Update(60);
        HoldUntil(109);

        Check("Closed after 49 ms",
              DOOR_CLOSED,
              outputs.doorStatus[0]);

        Check("Light remains OFF",
              false, outputs.interiorLightRequest);

        Update(110);

        Check("Open after 50 ms",
              DOOR_OPEN,
              outputs.doorStatus[0]);

        Check("Correct open mask",
              0x01, outputs.openDoorMask);

        Check("Interior light ON",
              true, outputs.interiorLightRequest);

        inputs.doors[0].rawState = 0;

        Update(120);
        HoldUntil(169);

        Check("Still open after 49 ms closing",
              DOOR_OPEN,
              outputs.doorStatus[0]);

        Update(170);

        Check("Closed after 50 ms",
              DOOR_CLOSED,
              outputs.doorStatus[0]);

        Check("Open mask cleared",
              0, outputs.openDoorMask);
    }

    // ========================================
    // GROUP 3: SWITCH BOUNCING
    // ========================================

    void TestSwitchBounce()
    {
        Group("Switch Bouncing");
        Reset();
        ConfirmAllClosed();

        inputs.doors[0].rawState = 1;
        Update(60);

        inputs.doors[0].rawState = 0;
        Update(70);

        inputs.doors[0].rawState = 1;
        Update(80);

        inputs.doors[0].rawState = 0;
        Update(90);

        Check("Bounce does not open door",
              DOOR_CLOSED,
              outputs.doorStatus[0]);

        Check("Bounce does not activate light",
              false, outputs.interiorLightRequest);

        inputs.doors[0].rawState = 1;

        Update(100);
        HoldUntil(149);

        Check("New confirmation still pending",
              DOOR_CLOSED,
              outputs.doorStatus[0]);

        Update(150);

        Check("Stable input accepted",
              DOOR_OPEN,
              outputs.doorStatus[0]);
    }

    // ========================================
    // GROUP 4: SAMPLE ROBUSTNESS
    // ========================================

    void TestSampleRobustness()
    {
        Group("Sample Robustness");
        Reset();
        ConfirmAllClosed();

        inputs.doors[0].rawState = 1;
        Update(60);

        UpdateWithoutSamples(70);
        UpdateWithoutSamples(80);
        UpdateWithoutSamples(90);
        UpdateWithoutSamples(100);
        UpdateWithoutSamples(110);

        Check("Duplicate samples cannot confirm OPEN",
              DOOR_CLOSED,
              outputs.doorStatus[0]);

        Check("Duplicate sample not yet stale",
              0, outputs.staleFaultMask);

        Update(120);

        Check("Excessive sample gap restarts timer",
              120,
              state.doors[0].candidateStartTime);

        HoldUntil(169);

        Check("New confirmation not yet complete",
              DOOR_CLOSED,
              outputs.doorStatus[0]);

        Update(170);

        Check("Fresh observations confirm OPEN",
              DOOR_OPEN,
              outputs.doorStatus[0]);
    }

    // ========================================
    // GROUP 5: INDEPENDENT DOOR STATES
    // ========================================

    void TestIndependentDoors()
    {
        Group("Independent Doors");
        Reset();
        ConfirmAllClosed();

        inputs.doors[0].rawState = 1;

        Update(60);
        HoldUntil(80);

        inputs.doors[3].rawState = 1;

        Update(90);
        HoldUntil(110);

        Check("Front-left independently confirmed",
              DOOR_OPEN,
              outputs.doorStatus[0]);

        Check("Rear-right still pending",
              DOOR_CLOSED,
              outputs.doorStatus[3]);

        Check("Only front-left bit set",
              0x01, outputs.openDoorMask);

        HoldUntil(140);

        Check("Rear-right confirmed",
              DOOR_OPEN,
              outputs.doorStatus[3]);

        Check("Combined mask correct",
              0x09, outputs.openDoorMask);

        inputs.doors[1].rawState = 1;
        inputs.doors[2].rawState = 1;

        Update(150);
        HoldUntil(200);

        Check("All four doors open",
              0x0F, outputs.openDoorMask);

        Check("Any door open",
              true, outputs.anyDoorOpen);
    }

    // ========================================
    // GROUP 6: SENSOR DIAGNOSTICS
    // ========================================

    void TestDiagnostics()
    {
        Group("Sensor Diagnostics");
        Reset();
        ConfirmAllClosed();

        inputs.doors[1].rawState = 255;
        Update(60);

        Check("Invalid front-right range detected",
              0x02, outputs.rangeFaultMask);

        Check("Faulty door becomes UNKNOWN",
              DOOR_UNKNOWN,
              outputs.doorStatus[1]);

        Check("Unknown mask correct",
              0x02, outputs.unknownDoorMask);

        Check("Other door unaffected",
              DOOR_CLOSED,
              outputs.doorStatus[0]);

        inputs.doors[1].rawState = 0;
        Update(70);

        Check("Valid sample clears range fault",
              0, outputs.rangeFaultMask);

        Check("Recovery still requires debounce",
              DOOR_UNKNOWN,
              outputs.doorStatus[1]);

        HoldUntil(120);

        Check("Recovery confirms closed",
              DOOR_CLOSED,
              outputs.doorStatus[1]);

        UpdateWithoutSamples(219);

        Check("99 ms sample age remains valid",
              0, outputs.staleFaultMask);

        UpdateWithoutSamples(220);

        Check("100 ms sample age becomes stale",
              0x0F, outputs.staleFaultMask);

        Check("All stale doors unknown",
              0x0F, outputs.unknownDoorMask);

        Update(230);
        HoldUntil(280);

        Check("Fresh samples restore door states",
              0, outputs.unknownDoorMask);

        inputs.doors[2].sampleAvailable = false;

        UpdateWithoutSamples(290);

        Check("Unavailable rear-left detected",
              0x04, outputs.staleFaultMask);

        Check("Unavailable door unknown",
              DOOR_UNKNOWN,
              outputs.doorStatus[2]);
    }

    // ========================================
    // GROUP 7: VEHICLE WARNING
    // ========================================

    void TestVehicleWarning()
    {
        Group("Vehicle Warning");
        Reset();
        ConfirmAllClosed();

        inputs.vehicleMoving = true;
        Update(60);

        Check("Moving with closed doors: no warning",
              false, outputs.doorAjarWarning);

        inputs.doors[0].rawState = 1;

        Update(70);
        HoldUntil(120);

        Check("Moving with open door: warning",
              true, outputs.doorAjarWarning);

        inputs.vehicleMoving = false;
        Update(130);

        Check("Stationary with open door: no warning",
              false, outputs.doorAjarWarning);

        inputs.doors[0].rawState = 255;
        inputs.vehicleMoving = true;

        Update(140);

        Check("Unknown door while moving: warning",
              true, outputs.doorAjarWarning);

        Check("Unknown not counted as confirmed open",
              false, outputs.anyDoorOpen);
    }

    // ========================================
    // GROUP 8: INTERIOR LIGHT HOLD
    // ========================================

    void TestInteriorLight()
    {
        Group("Interior Light Hold");
        Reset();
        ConfirmAllClosed();

        inputs.doors[0].rawState = 1;

        Update(60);
        HoldUntil(110);

        Check("Opening activates light",
              true, outputs.interiorLightRequest);

        inputs.doors[0].rawState = 0;

        Update(120);
        HoldUntil(170);

        Check("Closing starts hold timer",
              true, state.holdTimerActive);

        Check("Light remains ON after closing",
              true, outputs.interiorLightRequest);

        HoldUntil(10169);

        Check("Light ON after 9999 ms",
              true, outputs.interiorLightRequest);

        Update(10170);

        Check("Light OFF after 10000 ms",
              false, outputs.interiorLightRequest);

        Check("Hold timer completed",
              false, state.holdTimerActive);
    }

    // ========================================
    // GROUP 9: REOPENING
    // ========================================

    void TestReopening()
    {
        Group("Door Reopening");
        Reset();
        ConfirmAllClosed();

        inputs.doors[0].rawState = 1;

        Update(60);
        HoldUntil(110);

        inputs.doors[0].rawState = 0;

        Update(120);
        HoldUntil(170);

        HoldUntil(5000);

        inputs.doors[3].rawState = 1;

        Update(5010);
        HoldUntil(5060);

        Check("Reopening cancels hold timer",
              false, state.holdTimerActive);

        Check("Light remains ON",
              true, outputs.interiorLightRequest);

        inputs.doors[3].rawState = 0;

        Update(5070);
        HoldUntil(5120);

        Check("New hold timer starts",
              5120, state.holdStartTime);

        HoldUntil(10170);

        Check("Old expiry does not switch light OFF",
              true, outputs.interiorLightRequest);

        HoldUntil(15120);

        Check("New hold interval expires",
              false, outputs.interiorLightRequest);
    }

    // ========================================
    // GROUP 10: BATTERY SAVER
    // ========================================

    void TestBatterySaver()
    {
        Group("Battery Saver");
        Reset();
        ConfirmAllClosed();

        inputs.doors[0].rawState = 1;

        Update(60);
        HoldUntil(110);

        uint32_t start = state.lightOnStartTime;

        HoldUntil(
            start + INTERIOR_LIGHT_MAX_ON_MS - 1U
        );

        Check("Light ON before maximum duration",
              true, outputs.interiorLightRequest);

        Check("Battery saver not yet active",
              false, outputs.batterySaverActive);

        Update(start + INTERIOR_LIGHT_MAX_ON_MS);

        Check("Maximum duration switches light OFF",
              false, outputs.interiorLightRequest);

        Check("Battery saver activated",
              true, outputs.batterySaverActive);

        HoldUntil(now + 100U);

        Check("Held-open door cannot reactivate light",
              false, outputs.interiorLightRequest);

        inputs.doors[3].rawState = 1;

        Update(now + 10U);
        HoldUntil(now + 50U);

        Check("New opening rearms battery saver",
              false, outputs.batterySaverActive);

        Check("New opening restores light",
              true, outputs.interiorLightRequest);

        // Fault recovery to OPEN counts as a new event
        HoldUntil(
            state.lightOnStartTime +
            INTERIOR_LIGHT_MAX_ON_MS
        );

        inputs.doors[3].rawState = 255;
        Update(now + 10U);

        Check("Fault does not independently rearm light",
              false, outputs.interiorLightRequest);

        inputs.doors[3].rawState = 1;

        Update(now + 10U);
        HoldUntil(now + 50U);

        Check("Recovery to OPEN rearms light",
              true, outputs.interiorLightRequest);
    }

    // ========================================
    // GROUP 11: TIMESTAMP ROLLOVER
    // ========================================

    void TestRollover()
    {
        Group("Timestamp Rollover");
        Reset();

        uint32_t start = UINT32_MAX - 29U;

        inputs.doors[0].rawState = 1;

        Update(start);
        HoldUntil(start + 49U);

        Check("Debounce pending across rollover",
              DOOR_UNKNOWN,
              outputs.doorStatus[0]);

        Update(start + 50U);

        Check("Debounce completes across rollover",
              DOOR_OPEN,
              outputs.doorStatus[0]);

        UpdateWithoutSamples(start + 149U);

        Check("99 ms freshness across rollover",
              0, outputs.staleFaultMask);

        UpdateWithoutSamples(start + 150U);

        Check("100 ms stale across rollover",
              0x0F, outputs.staleFaultMask);
    }
}

// ============================================
// PUBLIC VERIFICATION ENTRY POINT
// ============================================

bool Door_RunVerification()
{
    passed = 0;
    failed = 0;

    Serial.println("\n================================");
    Serial.println(" BCM DOOR VERIFICATION");
    Serial.println("================================");

    TestInitialization();
    TestDebounce();
    TestSwitchBounce();
    TestSampleRobustness();
    TestIndependentDoors();
    TestDiagnostics();
    TestVehicleWarning();
    TestInteriorLight();
    TestReopening();
    TestBatterySaver();
    TestRollover();

    uint16_t total = passed + failed;

    Serial.println("\n================================");
    Serial.println(" DOOR VERIFICATION SUMMARY");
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