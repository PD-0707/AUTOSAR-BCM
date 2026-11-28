#include <Arduino.h>
#include "wiper_control.h"
#include "lighting_verification.h"
#include "door_verification.h"
#include "bcm_verification.h"
#include "rtos_tasks.h"
#include "gpio_driver.h"
#include "bcm_pins.h"
// ============================================
// TEST ENVIRONMENT
// ============================================

static WiperInputs inputs = {};
static WiperOutputs outputs = {};
static WiperInternalState state = {};

static uint32_t currentTime = 0;

static uint16_t passed = 0;
static uint16_t failed = 0;

// ============================================
// TEST UTILITIES
// ============================================

void ResetTestEnvironment()
{
    inputs = {};
    outputs = {};
    state = {};

    currentTime = 0;

    Wiper_Init(&state, &outputs);

    inputs.mode = WIPERMODE_AUTO;
    inputs.button = BCM_BUTTON_RELEASED;
    inputs.rainIntensity = 90;
    inputs.motorFault = false;
    inputs.resetRequest = false;
}

void RunCycle(bool freshSample = true)
{
    currentTime += 100;

    if (freshSample)
    {
        inputs.rainSampleTimeStamp = currentTime;
        inputs.rainSampleAvailable = true;
    }

    Wiper_Update(
        &inputs,
        &state,
        &outputs,
        currentTime
    );
}

void Check(
    const char *testName,
    int expected,
    int actual)
{
    bool result = (expected == actual);

    if (result)
    {
        passed++;
    }
    else
    {
        failed++;
    }

    Serial.printf(
        "[%s] %s | Expected: %d | Actual: %d\n",
        result ? "PASS" : "FAIL",
        testName,
        expected,
        actual
    );
}

void PrintGroup(const char *name)
{
    Serial.println();
    Serial.println("--------------------------------");
    Serial.println(name);
    Serial.println("--------------------------------");
}

// ============================================
// GROUP 1: BASELINE FUNCTIONAL VERIFICATION
// ============================================

void TestBaseline()
{
    PrintGroup("GROUP 1: BASELINE FUNCTIONAL TESTS");

    ResetTestEnvironment();

    Check("Initial motor request",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    Check("Startup release interlock",
          true,
          state.manualReleaseRequired);

    inputs.rainIntensity = 5;
    RunCycle();

    Check("AUTO - No rain",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    inputs.rainIntensity = 20;
    RunCycle();

    Check("AUTO - Light rain",
          MOTOR_OPERATION_INTERMITTENT,
          outputs.motorRequest);

    inputs.rainIntensity = 50;
    RunCycle();

    Check("AUTO - Moderate rain",
          MOTOR_OPERATION_LOW,
          outputs.motorRequest);

    inputs.rainIntensity = 90;
    RunCycle();

    Check("AUTO - Heavy rain",
          MOTOR_OPERATION_HIGH,
          outputs.motorRequest);

    inputs.motorFault = true;
    RunCycle();

    Check("Motor fault inhibits operation",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    Check("Motor fault latched",
          true,
          outputs.motorFaultLatched);

    inputs.motorFault = false;
    RunCycle();

    Check("Fault remains latched",
          true,
          outputs.motorFaultLatched);

    Check("Motor remains OFF",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    inputs.resetRequest = true;
    RunCycle();

    Check("Diagnostic reset clears latch",
          false,
          outputs.motorFaultLatched);

    Check("AUTO operation recovered",
          MOTOR_OPERATION_HIGH,
          outputs.motorRequest);

    inputs.resetRequest = false;
    RunCycle();

    inputs.mode = WIPERMODE_MANUAL;
    inputs.button = BCM_BUTTON_PRESSED;
    RunCycle();

    Check("Held button blocked after recovery",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    inputs.button = BCM_BUTTON_RELEASED;
    RunCycle();

    Check("Release clears interlock",
          false,
          state.manualReleaseRequired);

    inputs.button = BCM_BUTTON_PRESSED;
    RunCycle();

    Check("Fresh manual press",
          MOTOR_OPERATION_LOW,
          outputs.motorRequest);

    inputs.rainIntensity = 150;
    RunCycle();

    Check("Rain range fault detected",
          true,
          outputs.rainRangeFault);

    Check("Manual operation preserved",
          MOTOR_OPERATION_LOW,
          outputs.motorRequest);

    Check("Degraded health status",
          WIPER_HEALTH_STATUS_DEGRADED,
          outputs.status);

    inputs.mode = WIPERMODE_AUTO;
    RunCycle();

    Check("AUTO inhibited by rain fault",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    inputs.rainIntensity = 90;

    RunCycle();

    Check("Fault retained after 1 valid sample",
          true,
          outputs.rainRangeFault);

    RunCycle();

    Check("Fault retained after 2 valid samples",
          true,
          outputs.rainRangeFault);

    RunCycle();

    Check("Fault cleared after 3 valid samples",
          false,
          outputs.rainRangeFault);

    Check("Automatic operation restored",
          MOTOR_OPERATION_HIGH,
          outputs.motorRequest);
}

// ============================================
// GROUP 2: BOUNDARY VALUE ANALYSIS
// ============================================

void TestBoundaries()
{
    PrintGroup("GROUP 2: THRESHOLD BOUNDARIES");

    struct BoundaryTest
    {
        uint8_t rain;
        WiperRequest expected;
    };

    const BoundaryTest tests[] =
    {
        {0,   MOTOR_OPERATION_OFF},
        {9,   MOTOR_OPERATION_OFF},
        {10,  MOTOR_OPERATION_INTERMITTENT},
        {34,  MOTOR_OPERATION_INTERMITTENT},
        {35,  MOTOR_OPERATION_LOW},
        {69,  MOTOR_OPERATION_LOW},
        {70,  MOTOR_OPERATION_HIGH},
        {100, MOTOR_OPERATION_HIGH},
        {101, MOTOR_OPERATION_OFF},
        {255, MOTOR_OPERATION_OFF}
    };

    for (const BoundaryTest &test : tests)
    {
        char name[60];

        snprintf(
            name,
            sizeof(name),
            "Rain intensity %u",
            (unsigned)test.rain
        );

        Check(
            name,
            test.expected,
            Wiper_GetAutoRequest(test.rain)
        );
    }
}

// ============================================
// GROUP 3: SENSOR FRESHNESS
// ============================================

void TestSensorFreshness()
{
    PrintGroup("GROUP 3: SENSOR FRESHNESS");

    ResetTestEnvironment();

    RunCycle();

    Check("Fresh sample accepted",
          false,
          outputs.rainStaleFault);

    // Sample age = 299 ms

    currentTime =
        inputs.rainSampleTimeStamp + 299;

    Wiper_Update(
        &inputs, &state, &outputs, currentTime
    );

    Check("299 ms - Not stale",
          false,
          outputs.rainStaleFault);

    Check("299 ms - AUTO remains active",
          MOTOR_OPERATION_HIGH,
          outputs.motorRequest);

    // Sample age = 300 ms

    currentTime =
        inputs.rainSampleTimeStamp + 300;

    Wiper_Update(
        &inputs, &state, &outputs, currentTime
    );

    Check("300 ms - Stale fault detected",
          true,
          outputs.rainStaleFault);

    Check("Stale sensor inhibits AUTO",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    RunCycle();

    Check("Stale fault retained after 1 sample",
          true,
          outputs.rainStaleFault);

    RunCycle();

    Check("Stale fault retained after 2 samples",
          true,
          outputs.rainStaleFault);

    RunCycle();

    Check("Stale fault cleared after 3 samples",
          false,
          outputs.rainStaleFault);

    Check("AUTO restored after freshness recovery",
          MOTOR_OPERATION_HIGH,
          outputs.motorRequest);

    // Missing sample

    ResetTestEnvironment();

    inputs.rainSampleAvailable = false;

    RunCycle(false);

    Check("Missing sample detected",
          true,
          outputs.rainStaleFault);

    Check("Missing sample inhibits AUTO",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);
}

// ============================================
// GROUP 4: RESET ROBUSTNESS
// ============================================

void TestResetRobustness()
{
    PrintGroup("GROUP 4: RESET ROBUSTNESS");

    ResetTestEnvironment();

    RunCycle();

    inputs.motorFault = true;
    RunCycle();

    Check("Motor fault latched",
          true,
          outputs.motorFaultLatched);

    // Reset issued while motor is faulty

    inputs.resetRequest = true;
    RunCycle();

    Check("Reset rejected during active fault",
          true,
          outputs.motorFaultLatched);

    Check("Motor remains inhibited",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    // Physical fault disappears,
    // but reset remains HIGH

    inputs.motorFault = false;
    RunCycle();

    Check("Stuck HIGH reset cannot clear latch",
          true,
          outputs.motorFaultLatched);

    RunCycle();

    Check("Repeated HIGH reset remains rejected",
          true,
          outputs.motorFaultLatched);

    // Falling edge

    inputs.resetRequest = false;
    RunCycle();

    Check("Falling edge does not clear latch",
          true,
          outputs.motorFaultLatched);

    // Fresh rising edge

    inputs.resetRequest = true;
    RunCycle();

    Check("Fresh rising edge clears latch",
          false,
          outputs.motorFaultLatched);

    Check("AUTO recovered after fresh reset",
          MOTOR_OPERATION_HIGH,
          outputs.motorRequest);
}

// ============================================
// GROUP 5: RECOVERY DEBOUNCING
// ============================================

void TestRecoveryDebouncing()
{
    PrintGroup("GROUP 5: RECOVERY DEBOUNCING");

    ResetTestEnvironment();

    inputs.rainIntensity = 150;
    RunCycle();

    Check("Invalid rain detected",
          true,
          outputs.rainRangeFault);

    inputs.rainIntensity = 90;
    RunCycle();

    Check("First valid sample counted",
          1,
          state.validRainCount);

    // Repeat same sample timestamp

    RunCycle(false);

    Check("Duplicate sample not counted",
          1,
          state.validRainCount);

    Check("Duplicate sample cannot clear fault",
          true,
          outputs.rainRangeFault);

    RunCycle();

    Check("Second fresh sample counted",
          2,
          state.validRainCount);

    // Interrupt recovery with invalid input

    inputs.rainIntensity = 200;
    RunCycle();

    Check("Invalid sample resets counter",
          0,
          state.validRainCount);

    Check("Fault remains active",
          true,
          outputs.rainRangeFault);

    inputs.rainIntensity = 90;

    RunCycle();

    Check("Recovery restarted at sample 1",
          1,
          state.validRainCount);

    RunCycle();

    Check("Fault retained after sample 2",
          true,
          outputs.rainRangeFault);

    RunCycle();

    Check("Three consecutive samples clear fault",
          false,
          outputs.rainRangeFault);
}

// ============================================
// GROUP 6: SIMULTANEOUS FAULTS
// ============================================

void TestSimultaneousFaults()
{
    PrintGroup("GROUP 6: SIMULTANEOUS FAULTS");

    ResetTestEnvironment();

    inputs.motorFault = true;
    inputs.rainIntensity = 150;

    RunCycle();

    Check("Motor fault independently detected",
          true,
          outputs.motorFaultLatched);

    Check("Rain fault independently detected",
          true,
          outputs.rainRangeFault);

    Check("Multiple faults inhibit motor",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    Check("Motor fault has health priority",
          WIPER_HEALTH_STATUS_INHIBITED,
          outputs.status);

    // Recover motor, retain rain fault

    inputs.motorFault = false;
    inputs.resetRequest = true;

    RunCycle();

    Check("Motor fault cleared independently",
          false,
          outputs.motorFaultLatched);

    Check("Rain fault remains active",
          true,
          outputs.rainRangeFault);

    Check("AUTO remains OFF",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    Check("Health changes to DEGRADED",
          WIPER_HEALTH_STATUS_DEGRADED,
          outputs.status);

    // Recover rain sensor

    inputs.resetRequest = false;
    inputs.rainIntensity = 90;

    RunCycle();
    RunCycle();
    RunCycle();

    Check("Both faults recovered",
          WIPER_HEALTH_STATUS_NORMAL,
          outputs.status);

    Check("Normal AUTO operation restored",
          MOTOR_OPERATION_HIGH,
          outputs.motorRequest);
}

// ============================================
// GROUP 7: STARTUP AND MANUAL INTERLOCK
// ============================================

void TestStartupInterlock()
{
    PrintGroup("GROUP 7: STARTUP INTERLOCK");

    ResetTestEnvironment();

    inputs.mode = WIPERMODE_MANUAL;
    inputs.button = BCM_BUTTON_PRESSED;

    RunCycle();

    Check("Held startup button blocked",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    Check("Startup interlock remains active",
          true,
          state.manualReleaseRequired);

    RunCycle();

    Check("Repeated held button blocked",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    inputs.button = BCM_BUTTON_RELEASED;
    RunCycle();

    Check("Startup release clears interlock",
          false,
          state.manualReleaseRequired);

    inputs.button = BCM_BUTTON_PRESSED;
    RunCycle();

    Check("Fresh press enables manual motor",
          MOTOR_OPERATION_LOW,
          outputs.motorRequest);

    inputs.button = BCM_BUTTON_RELEASED;
    RunCycle();

    Check("Button release stops motor",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    // Invalid raw button value

    inputs.button = 255;
    RunCycle();

    Check("Invalid button defaults to OFF",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);
}

// ============================================
// GROUP 8: MODE ARBITRATION
// ============================================

void TestModeArbitration()
{
    PrintGroup("GROUP 8: MODE ARBITRATION");

    ResetTestEnvironment();

    // Establish a valid manual button sequence

    inputs.mode = WIPERMODE_MANUAL;
    inputs.button = BCM_BUTTON_RELEASED;
    RunCycle();

    inputs.button = BCM_BUTTON_PRESSED;
    RunCycle();

    Check("MANUAL mode requests LOW",
          MOTOR_OPERATION_LOW,
          outputs.motorRequest);

    // Switch to AUTO while button is pressed

    inputs.mode = WIPERMODE_AUTO;
    inputs.rainIntensity = 90;
    RunCycle();

    Check("AUTO ignores manual button",
          MOTOR_OPERATION_HIGH,
          outputs.motorRequest);

    inputs.rainIntensity = 0;
    RunCycle();

    Check("AUTO no rain ignores held button",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    // Invalid raw operating mode

    inputs.mode = 255;
    inputs.rainIntensity = 90;
    RunCycle();

    Check("Invalid mode detected",
          true,
          outputs.invalidModeFault);

    Check("Invalid mode inhibits motor",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    Check("Invalid mode health inhibited",
          WIPER_HEALTH_STATUS_INHIBITED,
          outputs.status);

    // Return to valid mode

    inputs.mode = WIPERMODE_AUTO;
    RunCycle();

    Check("Valid mode clears mode fault",
          false,
          outputs.invalidModeFault);

    Check("Valid mode restores AUTO",
          MOTOR_OPERATION_HIGH,
          outputs.motorRequest);

    Check("Valid mode restores normal health",
          WIPER_HEALTH_STATUS_NORMAL,
          outputs.status);
}

// ============================================
// GROUP 9: TIMESTAMP ROLLOVER
// ============================================

void TestTimestampRollover()
{
    PrintGroup("GROUP 9: TIMESTAMP ROLLOVER");

    ResetTestEnvironment();

    inputs.rainSampleAvailable = true;
    inputs.rainIntensity = 90;

    inputs.rainSampleTimeStamp =
        UINT32_MAX - 49U;

    // Clock wraps around.
    // Actual elapsed time = 100 ms.

    currentTime = 50U;

    Wiper_Update(
        &inputs, &state, &outputs, currentTime
    );

    Check("Rollover age calculation",
          100,
          currentTime - inputs.rainSampleTimeStamp);

    Check("Rollover sample remains fresh",
          false,
          outputs.rainStaleFault);

    Check("AUTO operates across rollover",
          MOTOR_OPERATION_HIGH,
          outputs.motorRequest);

    // Actual elapsed time = 299 ms

    currentTime = 249U;

    Wiper_Update(
        &inputs, &state, &outputs, currentTime
    );

    Check("Rollover 299 ms remains fresh",
          false,
          outputs.rainStaleFault);

    // Actual elapsed time = 300 ms

    currentTime = 250U;

    Wiper_Update(
        &inputs, &state, &outputs, currentTime
    );

    Check("Rollover 300 ms detects stale fault",
          true,
          outputs.rainStaleFault);

    Check("Rollover stale fault inhibits AUTO",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);
}
void TestPhysicalGpio()
{
    Gpio_Init();

    // Temporary digital output before PWM integration
    pinMode(PIN_WIPER_PWM, OUTPUT);
    digitalWrite(PIN_WIPER_PWM, LOW);

    Serial.println("===== HARDWARE TEST =====");

    uint32_t start = millis();

    while (millis() - start < 30000U)
    {
        bool door = Gpio_ReadButton(PIN_DOOR_FL);

        bool wiper = Gpio_ReadButton(PIN_WIPER_BUTTON);

        bool dark = Gpio_ReadButton(PIN_DARK);

        Gpio_WriteOutput(PIN_DOOR_WARNING, door);
        Gpio_WriteOutput(PIN_WIPER_PWM, wiper);
        Gpio_WriteOutput(PIN_HEADLIGHT, dark);

        Serial.printf(
            "Door: %d | Wiper: %d | Dark: %d\n",
            door, wiper, dark
        );

        delay(100);
    }

    Gpio_WriteOutput(PIN_DOOR_WARNING, false);
    Gpio_WriteOutput(PIN_WIPER_PWM, false);
    Gpio_WriteOutput(PIN_HEADLIGHT, false);

    Serial.println("HARDWARE TEST COMPLETED");
}
// ============================================
// MAIN TEST EXECUTION
// ============================================

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("================================");
    Serial.println("AUTOSAR-BCM");
    Serial.println("ADVANCED WIPER VERIFICATION");
    Serial.println("================================");

    TestBaseline();
    TestBoundaries();
    TestSensorFreshness();
    TestResetRobustness();
    TestRecoveryDebouncing();
    TestSimultaneousFaults();
    TestStartupInterlock();
    TestModeArbitration();
    TestTimestampRollover();

    Serial.println();
    Serial.println("================================");
    Serial.println("FINAL VERIFICATION REPORT");
    Serial.println("================================");

    Serial.printf(
        "Total assertions : %u\n",
        (unsigned)(passed + failed)
    );

    Serial.printf(
        "Passed           : %u\n",
        (unsigned)passed
    );

    Serial.printf(
        "Failed           : %u\n",
        (unsigned)failed
    );

    Serial.printf(
        "Pass rate        : %.2f%%\n",
        (passed + failed) > 0
        ? (100.0 * passed) / (passed + failed)
        : 0.0
    );

    Serial.println(
        failed == 0
        ? "OVERALL RESULT: PASS"
        : "OVERALL RESULT: FAIL"
    );

    Serial.println("================================");
    Lighting_RunVerification();
    Door_RunVerification();
    Bcm_RunVerification();
        Serial.println("\nStarting BCM Runtime...");

    if (BcmRuntime_Start())
    {
        Serial.println("BCM Runtime Started");
    }
    else
    {
        Serial.println("BCM Runtime Startup FAILED");
    }
}


void loop()
{
    BcmOutputs outputs{};
    BcmRuntimeStats stats{};

    if (BcmRuntime_GetSnapshot(&outputs, &stats))
    {
        Serial.println("\n===== BCM RUNTIME =====");

        Serial.printf(
            "System Ready : %s\n",
            outputs.systemReady ? "YES" : "NO"
        );

        Serial.printf(
            "Wiper        : %d\n",
            outputs.wiper.motorRequest
        );

        Serial.printf(
            "Headlights   : %d\n",
            outputs.lighting.headlightRequest
        );

        Serial.printf(
            "Door Warning : %d\n",
            outputs.door.doorAjarWarning
        );

        Serial.printf(
            "Fault Mask   : 0x%08lX\n",
            (unsigned long)
            outputs.diagnostics.activeFaultMask
        );

        Serial.println("\n--- FAST TASK (10 ms) ---");

        Serial.printf("Executions : %lu\n",
            (unsigned long)stats.fastTask.executionCount);

        Serial.printf("Min Period : %lu us\n",
            (unsigned long)stats.fastTask.minPeriodUs);

        Serial.printf("Max Period : %lu us\n",
            (unsigned long)stats.fastTask.maxPeriodUs);

        Serial.printf("Max Exec   : %lu us\n",
            (unsigned long)stats.fastTask.maxExecutionUs);

        Serial.printf("Max Jitter : %lu us\n",
            (unsigned long)stats.fastTask.maxJitterUs);

        Serial.printf("Misses     : %lu\n",
            (unsigned long)stats.fastTask.deadlineMissCount);

        Serial.println("\n--- SLOW TASK (100 ms) ---");

        Serial.printf("Executions : %lu\n",
            (unsigned long)stats.slowTask.executionCount);

        Serial.printf("Min Period : %lu us\n",
            (unsigned long)stats.slowTask.minPeriodUs);

        Serial.printf("Max Period : %lu us\n",
            (unsigned long)stats.slowTask.maxPeriodUs);

        Serial.printf("Max Exec   : %lu us\n",
            (unsigned long)stats.slowTask.maxExecutionUs);

        Serial.printf("Max Jitter : %lu us\n",
            (unsigned long)stats.slowTask.maxJitterUs);

        Serial.printf("Misses     : %lu\n",
            (unsigned long)stats.slowTask.deadlineMissCount);
    }

    delay(2000);
    Serial.println("\n===== RAW GPIO DEBUG =====");

Serial.printf(
    "Door GPIO25  : %d\n",
    digitalRead(25)
);

Serial.printf(
    "Wiper GPIO26 : %d\n",
    digitalRead(26)
);

Serial.printf(
    "Dark GPIO33  : %d\n",
    digitalRead(33)
);
}