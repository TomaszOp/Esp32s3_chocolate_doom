/**
 * @file
 * @brief Memory state for the log. \n
 *        Stan pamięci do logu.
 */

#pragma once

/**
 * @brief Starts tracking the lowest amount of free memory. Call it at the beginning of the program.
 *        \n
 *        Zaczyna śledzić najniższy stan wolnej pamięci. Wołać na początku programu.
 */
void memlog_start(void);

/**
 * @brief Prints free memory, the largest free block and the minimum for SRAM, DMA and PSRAM. \n
 *        Wypisuje wolną pamięć, największy wolny blok i minimum dla SRAM, DMA i PSRAM.
 */
void memlog_print(void);
