#ifndef BCM_CONFIG_H
#define BCM_CONFIG_H

#define LIGHTING_DARK_THRESHOLD       30U
#define LIGHTING_BRIGHT_THRESHOLD     45U

#define LIGHTING_ON_DELAY_MS          500U
#define LIGHTING_OFF_DELAY_MS         2000U

#define LIGHTING_SENSOR_TIMEOUT_MS    300U
// Door controller configuration

#define BCM_DOOR_COUNT                 4U
#define DOOR_DEBOUNCE_MS              50U
#define DOOR_SENSOR_TIMEOUT_MS       100U

#define INTERIOR_LIGHT_HOLD_MS     10000U
#define INTERIOR_LIGHT_MAX_ON_MS  600000U
#endif