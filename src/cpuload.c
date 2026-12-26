/**
 * @file
 * @brief Core load computed from the FreeRTOS run time counters. \n
 *        Obciążenie rdzeni liczone z liczników czasu pracy FreeRTOS.
 */

#include "cpuload.h"

#include <stdint.h>
#include <stdio.h>
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/task.h"

/// @brief Task shown in the log. \n
/// Zadanie pokazywane w logu.
typedef struct {
    /// @brief FreeRTOS task name. \n
    /// Nazwa zadania we FreeRTOS.
    const char *task;
    /// @brief Name in the log. \n
    /// Nazwa w logu.
    const char *label;
    /// @brief Core the task runs on. \n
    /// Rdzeń, na którym działa zadanie.
    int core;
    /// @brief Counter value at the previous reading, in microseconds. \n
    /// Stan licznika przy poprzednim odczycie, w mikrosekundach.
    uint32_t last_us;
} entry_t;

/// @brief Tasks shown in the log. Tasks that do not exist are skipped. \n
/// Zadania pokazywane w logu. Zadania, które nie istnieją, są pomijane.
static entry_t entries[] = {
    { "game", "game", 0, 0 },
    { "display", "display", 1, 0 },
    { "music", "music", 1, 0 },
    { "audio", "audio", 1, 0 },
    { "wifi", "wifi", 1, 0 },
};

/**
 * @brief Returns the CPU time a task has used since the previous reading. \n
 *        Zwraca czas procesora zużyty przez zadanie od poprzedniego odczytu.
 *
 * @param[in] task     Task to check. \n
 *                     Sprawdzane zadanie.
 * @param[in,out] last Counter value at the previous reading, updated here. \n
 *                     Stan licznika przy poprzednim odczycie, tu aktualizowany.
 * @return             Time in microseconds. \n
 *                     Czas w mikrosekundach.
 */
static uint32_t used_time(TaskHandle_t task, uint32_t *last)
{
    TaskStatus_t status;

    // Stan i stos sa tu niepotrzebne, a ich sprawdzanie trwa.
    vTaskGetInfo(task, &status, pdFALSE, eReady);
    uint32_t used = status.ulRunTimeCounter - *last;
    *last = status.ulRunTimeCounter;
    return used;
}

void cpuload_print(void)
{
    static uint32_t last_idle[2];
    static int64_t last_time;
    int64_t now = esp_timer_get_time();
    float percent = 100.0f / (now - last_time);

    last_time = now;
    for (int core = 0; core < 2; core++) {
        float idle = used_time(xTaskGetIdleTaskHandleForCore(core), &last_idle[core]) * percent;
        const char *separator = " (";

        printf("  Core %d: %.0f%%", core, idle < 100 ? 100 - idle : 0);
        for (int i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
            TaskHandle_t task = entries[i].core == core ? xTaskGetHandle(entries[i].task) : NULL;
            if (task) {
                printf("%s%s %.0f%%", separator, entries[i].label, used_time(task, &entries[i].last_us) * percent);
                separator = ", ";
            }
        }
        printf("%s\n", separator[0] == ',' ? ")" : "");
    }
}
