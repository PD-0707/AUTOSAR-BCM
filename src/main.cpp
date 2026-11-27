#include <Arduino.h>
#include "wiper_control.h"

static WiperInputs inputs = {};
static WiperOutputs outputs = {};
static WiperInternalState state = {};

static uint32_t currentTime = 0;

static uint16_t passed = 0;
static uint16_t failed = 0;

// Execute one simulated 100 ms control cycle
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

// Compare expected and actual results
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

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\nAUTOSAR-BCM");
    Serial.println("Wiper Functional Verification");
    Serial.println("------------------------------");

    Wiper_Init(&state, &outputs);

    inputs.mode = WIPERMODE_AUTO;
    inputs.button = BCM_BUTTON_RELEASED;
    inputs.motorFault = false;
    inputs.resetRequest = false;

    // TEST GROUP 1: Initialization

    Check("Initial motor request",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    Check("Startup release interlock",
          true,
          state.manualReleaseRequired);

    // TEST GROUP 2: Automatic control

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

    // TEST GROUP 3: Motor fault latching

    inputs.motorFault = true;
    RunCycle();

    Check("Motor fault inhibits operation",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    Check("Motor fault latched",
          true,
          outputs.motorFaultLatched);

    // Physical fault disappears
    inputs.motorFault = false;
    RunCycle();

    Check("Fault remains latched",
          true,
          outputs.motorFaultLatched);

    Check("Motor remains OFF",
          MOTOR_OPERATION_OFF,
          outputs.motorRequest);

    // Fresh diagnostic reset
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

    // TEST GROUP 4: Manual restart interlock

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

    // TEST GROUP 5: Rain sensor failure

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

    // TEST GROUP 6: Rain sensor recovery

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

    // Final test report

    Serial.println("------------------------------");

    Serial.printf("Total tests : %u\n",
                  passed + failed);

    Serial.printf("Passed      : %u\n", passed);
    Serial.printf("Failed      : %u\n", failed);

    Serial.println(
        failed == 0
        ? "OVERALL RESULT: PASS"
        : "OVERALL RESULT: FAIL"
    );
}

void loop()
{
    // Functional tests execute once in setup()
}