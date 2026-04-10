/*
 * clock.c
 *
 *  Created on: 9 Apr 2026
 *  Author: Matthewo Oduamafu
 */


#include "clock.h"


void clock_168MHz_config(void)
{
    /* ── 0. Enable PWR peripheral clock, then set VOS = Scale 1 ──
       PWR sits on APB1. Without PWREN, the APB1 clock to the PWR
       block is gated off — any write to PWR->CR is ignored.
       Confirmed: RCC_APB1ENR bit 28 (PWREN), RM0090 section 6.3.13.

       VOS is bit 14 of PWR_CR (NOT bit 15 — that is reserved on F407).
       VOS = 1 → Scale 1 → allows HCLK up to 168 MHz.
       VOS = 0 → Scale 2 → HCLK capped at 144 MHz.
       Reset default is 1, but set it explicitly for robustness.
       Confirmed: PWR_CR register map, RM0090 section 5.4.1.          */
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    PWR->CR |= PWR_CR_VOS; // bit 14 = Scale 1

    /* ── 1. Enable HSE and wait for ready ── */
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY));

    /* ── 2. Flash: 5 wait states + cache + prefetch ──
       Must be set BEFORE switching to PLL.             */
    FLASH->ACR = FLASH_ACR_LATENCY_5WS
        | FLASH_ACR_ICEN
        | FLASH_ACR_DCEN
        | FLASH_ACR_PRFTEN;

    /* ── 3. PLL config — matching your CubeMX values ──
       VCO input : 8 MHz / M=4  = 2 MHz
       VCO output: 2 MHz × N=168 = 336 MHz
       SYSCLK    : 336 MHz / P=2 = 168 MHz ✓
       Q output  : 336 MHz / Q=4 = 84 MHz   */
    RCC->PLLCFGR = (4U << RCC_PLLCFGR_PLLM_Pos)
        | (168U << RCC_PLLCFGR_PLLN_Pos)
        | (0U << RCC_PLLCFGR_PLLP_Pos) // 00b = ÷2
        | (4U << RCC_PLLCFGR_PLLQ_Pos)
        | RCC_PLLCFGR_PLLSRC_HSE;

    /* ── 4. AHB / APB prescalers ── */
    RCC->CFGR = RCC_CFGR_HPRE_DIV1 // AHB  ÷1 → HCLK  = 168 MHz
        | RCC_CFGR_PPRE1_DIV4 // APB1 ÷4 → PCLK1 =  42 MHz
        | RCC_CFGR_PPRE2_DIV2; // APB2 ÷2 → PCLK2 =  84 MHz

    /* ── 5. Enable PLL and wait for lock ── */
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    /* ── 6. Switch SYSCLK to PLL ── */
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    /* ── 7. Optional: disable HSI ── */
    RCC->CR &= ~RCC_CR_HSION;

    SystemCoreClock = 168000000UL;
}

void systick_config(void)
{
    /* ── 8. Update SysTick for 1 ms tick at 168 MHz ──
           CLKSOURCE = 1 → processor clock (AHB) = 168 MHz.
           RELOAD = (168,000,000 / 1000) - 1 = 167,999.
           Per PM0214 section 4.5.5: program LOAD, clear VAL,
           then program CTRL — in that exact order.              */

    SysTick->LOAD = 167999UL; // 1 ms period
    SysTick->VAL = 0UL; // clear current value
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk // AHB (168 MHz)
        | SysTick_CTRL_TICKINT_Msk // enable SysTick IRQ
        | SysTick_CTRL_ENABLE_Msk; // start counter
}

void SystemClock_Config_HSI_16MHz(void)
{
    /* ── 0. Enable PWR clock, set VOS = Scale 2 ──
       At 16 MHz we don't need Scale 1. Scale 2 reduces
       regulator power consumption.
       VOS bit 14: 0 = Scale 2, 1 = Scale 1.
       PWR clock must be enabled before touching PWR->CR. */
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    PWR->CR &= ~PWR_CR_VOS; // VOS = 0 → Scale 2

    /* ── 1. Verify HSI is on and stable ──
       HSI is ON by default after reset (HSION=1, HSIRDY=1).
       Being explicit here in case this function is called
       after the HSI was previously disabled.               */
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY));

    /* ── 2. Flash: 0 wait states ──
       RM0090 Table 10: at HCLK ≤ 30 MHz, 0 WS is valid.
       Keep cache and prefetch enabled — no harm at any freq. */
    FLASH->ACR = FLASH_ACR_LATENCY_0WS
        | FLASH_ACR_ICEN
        | FLASH_ACR_DCEN
        | FLASH_ACR_PRFTEN;

    /* ── 3. Set AHB/APB prescalers to ÷1 ──
       SYSCLK = 16 MHz, well within all bus maximums:
       HCLK  max 168 MHz → 16 MHz ÷1 = 16 MHz ✓
       PCLK1 max  42 MHz → 16 MHz ÷1 = 16 MHz ✓
       PCLK2 max  84 MHz → 16 MHz ÷1 = 16 MHz ✓
       APB prescaler = 1 → timer clocks = PCLK (no ×2). */
    RCC->CFGR = RCC_CFGR_HPRE_DIV1
        | RCC_CFGR_PPRE1_DIV1
        | RCC_CFGR_PPRE2_DIV1;

    /* ── 4. Switch SYSCLK source to HSI ──
       SW = 00 selects HSI. Reset default, but set explicitly. */
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_HSI;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI);

    /* ── 5. Disable PLL (not needed) ── */
    RCC->CR &= ~RCC_CR_PLLON;

    /* ── 6. Update SystemCoreClock ── */
    SystemCoreClock = 16000000UL;
}


void SysTick_Init(uint32_t ticks_per_second)
{
    /* SysTick is a 24-bit counter. Validate RELOAD fits.
       Max RELOAD = 0x00FFFFFF = 16,777,215.
       At 168 MHz / 1000 Hz → 167,999 — fits fine.         */
    uint32_t reload = (SystemCoreClock / ticks_per_second) - 1;

    if (reload > SysTick_LOAD_RELOAD_Msk) return; // out of range

    /* PM0214 section 4.5.5 mandates this exact order:
       1. Program reload value
       2. Clear current value (write any value to STK_VAL)
       3. Program CTRL                                       */
    SysTick->LOAD = reload;
    SysTick->VAL = 0UL; // clear current value
    SysTick->CTRL = (1UL << 2) // CLKSOURCE = 1 → AHB
        | (1UL << 1) // TICKINT   = 1 → enable IRQ
        | (1UL << 0); // ENABLE    = 1 → start
}

void SystemClock_Config_HSE_50MHz(void)
{
    /* ── 0. Enable PWR clock, set VOS = Scale 2 ──
       50 MHz is below the 144 MHz Scale 2 ceiling.
       Scale 2 reduces regulator power vs Scale 1.          */
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    PWR->CR &= ~PWR_CR_VOS; // VOS = 0 → Scale 2

    /* ── 1. Enable HSE and wait for ready ── */
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY));

    /* ── 2. Flash: 1 wait state ──
       RM0090 Table 10: 30 MHz < HCLK ≤ 60 MHz → 1 WS.    */
    FLASH->ACR = FLASH_ACR_LATENCY_1WS
        | FLASH_ACR_ICEN
        | FLASH_ACR_DCEN
        | FLASH_ACR_PRFTEN;

    /* ── 3. Configure PLL ──
       Source : HSE = 8 MHz
       VCO in : 8 / M=4  = 2 MHz          (must be 1–2 MHz ✓)
       VCO out: 2 × N=100 = 200 MHz       (must be 64–336 MHz ✓)
       SYSCLK : 200 / P=4 = 50 MHz        ✓
       Q out  : 200 / Q=4 = 50 MHz        (USB unusable, needs 48)

       Why M=4, N=100, P=4 and not M=4, N=50, P=2?
       N=50 is the minimum allowed value — right on the edge.
       N=100, P=4 gives identical SYSCLK with VCO comfortably
       mid-range and N well away from its boundary.          */
    RCC->PLLCFGR = (4U << RCC_PLLCFGR_PLLM_Pos)
        | (100U << RCC_PLLCFGR_PLLN_Pos)
        | (1U << RCC_PLLCFGR_PLLP_Pos) // 01b = ÷4
        | (4U << RCC_PLLCFGR_PLLQ_Pos)
        | RCC_PLLCFGR_PLLSRC_HSE;

    /* ── 4. AHB / APB prescalers ──
       HCLK  = 50 MHz  ÷1 = 50 MHz  (max 168 MHz ✓)
       PCLK1 = 50 MHz  ÷2 = 25 MHz  (max  42 MHz ✓)
       PCLK2 = 50 MHz  ÷1 = 50 MHz  (max  84 MHz ✓)
       APB1 prescaler > 1 → APB1 timer clk = 25×2 = 50 MHz
       APB2 prescaler = 1 → APB2 timer clk = 50 MHz (no ×2) */
    RCC->CFGR = RCC_CFGR_HPRE_DIV1
        | RCC_CFGR_PPRE1_DIV2
        | RCC_CFGR_PPRE2_DIV1;

    /* ── 5. Enable PLL and wait for lock ── */
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    /* ── 6. Switch SYSCLK to PLL ── */
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    /* ── 7. Disable HSI (not needed) ── */
    RCC->CR &= ~RCC_CR_HSION;

    /* ── 8. Update SystemCoreClock ── */
    SystemCoreClock = 50000000UL;
}
