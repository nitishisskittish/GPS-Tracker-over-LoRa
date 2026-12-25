// ═════════════════════════════════════════════════════════════════════════════
// ATGM336H Clone GPS Driver - Implementation
// ═════════════════════════════════════════════════════════════════════════════
// Custom GPS driver for ATGM336H clone module (drop-in replacement)
// Supports GPS (US) and BeiDou (China) constellations

#include "atgm336h_clone_driver.h"
#include <Arduino.h>

data_buffer<NmeaLine, 16> gps_data;

namespace
{
    volatile bool syncing = true;
    volatile NmeaLine current_sentence{};
}

// ═════════════════════════════════════════════════════════════════════════════
// GPS Initialization
// ═════════════════════════════════════════════════════════════════════════════

void initialize_gps(uint32_t baud)
{
    // Manual UART3 Setup: PB10 = TX, PB11 = RX
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART3EN;

    GPIOB->CRH &= ~((0xFU << 8) | (0xFU << 12));
    GPIOB->CRH |= (0xBU << 8) | (0x8U << 12); // PB10 AF PP, PB11 input pull-up
    GPIOB->BSRR = GPIO_BSRR_BS11;

    USART3->BRR = HAL_RCC_GetPCLK1Freq() / baud;
    USART3->CR1 = USART_CR1_RE | USART_CR1_RXNEIE | USART_CR1_UE;

    NVIC_SetPriority(USART3_IRQn, 6);
    NVIC_EnableIRQ(USART3_IRQn);
}

// ============================================================================
// USART3 Interrupt Handler
// ============================================================================
extern "C" void USART3_IRQHandler(void)
{
    uint32_t sr = USART3->SR;

    if (sr & (USART_SR_ORE | USART_SR_FE | USART_SR_NE))
    {
        (void)USART3->DR;
        current_sentence.len = 0;
        syncing = true;
        return;
    }

    if (sr & USART_SR_RXNE)
    {
        char c = static_cast<char>(USART3->DR);

        if (c == '$')
        {
            current_sentence.len = 0;
            current_sentence.text[current_sentence.len++] = c;
            syncing = false;
        }
        else if (!syncing)
        {
            if (c == '\n')
            {
                NmeaLine non_volatile_sentence{};
                std::size_t count = current_sentence.len;
                for (std::size_t i = 0; i < count; ++i)
                    non_volatile_sentence.text[i] = current_sentence.text[i];
                non_volatile_sentence.text[count] = '\0';
                non_volatile_sentence.len = count;

                gps_data.push(non_volatile_sentence);

                current_sentence.len = 0;
                current_sentence.text[0] = '\0';
                syncing = true;
            }
            else if (c != '\r')
            {
                if (current_sentence.len < sizeof(current_sentence.text) - 1)
                    current_sentence.text[current_sentence.len++] = c;
                else
                {
                    current_sentence.len = 0;
                    current_sentence.text[0] = '\0';
                    syncing = true;
                }
            }
        }
    }
}