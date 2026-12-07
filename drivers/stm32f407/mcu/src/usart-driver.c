/**
 * File name: usart-driver.c
 *
 * Created on: 30/11/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include "stm32f407xx.h"
#include "usart-driver.h"
#include "rcc-driver.h"

static inline uint32_t USART_EnterCritical(void);
static inline void USART_ExitCritical(uint32_t primask);
static inline void USART_ClearSRDRFlags(const USART_RegDef_t *pUSARTx);
static inline uint32_t USART_WriteDataFrame(USART_RegDef_t *pUSARTx,
                                            const __IO uint8_t *pTxBuffer,
                                            USART_WordLength_t WordLength,
                                            USART_ParityControl_t ParityControl);
static inline uint32_t USART_ReadDataFrame(const USART_RegDef_t *pUSARTx,
                                           __IO uint8_t *pRxBuffer,
                                           USART_WordLength_t WordLength,
                                           USART_ParityControl_t ParityControl);

static uint8_t USART_IsValidInstance(const USART_RegDef_t *pUSARTx);
static uint8_t USART_IsValidFrameConfig(USART_WordLength_t WordLength, USART_ParityControl_t ParityControl);
static USART_FunctionStatus_t USART_CalculateBRR(const USART_RegDef_t *pUSARTx,
                                                 USART_BaudRate_t BaudRate,
                                                 USART_OverSampling_t OverSampling,
                                                 uint32_t *pBRRValue);
static uint32_t USART_GetPendingEvents(const USART_RegDef_t *pUSARTx, uint32_t *pSRSnapshot);

static USART_FunctionStatus_t USART_TC_Handler(USART_Handle_t *pUSART_Handle);
static USART_FunctionStatus_t USART_TXE_Handler(USART_Handle_t *pUSART_Handle);
static USART_FunctionStatus_t USART_RXNE_Handler(USART_Handle_t *pUSART_Handle);
static USART_FunctionStatus_t USART_CTS_Handler(USART_Handle_t *pUSART_Handle);
static USART_FunctionStatus_t USART_IDLE_Handler(USART_Handle_t *pUSART_Handle);
static USART_FunctionStatus_t USART_ORE_Handler(USART_Handle_t *pUSART_Handle);
static USART_FunctionStatus_t USART_PE_Handler(USART_Handle_t *pUSART_Handle);
static USART_FunctionStatus_t USART_LBD_Handler(USART_Handle_t *pUSART_Handle);
static USART_FunctionStatus_t USART_NF_Handler(USART_Handle_t *pUSART_Handle);
static USART_FunctionStatus_t USART_FE_Handler(USART_Handle_t *pUSART_Handle);


/* ================================================ STATIC HELPERS ================================================== */

/**
 * @brief Save PRIMASK and maskable interrupts to protect shared CR1/handle state updates
 */
static inline uint32_t USART_EnterCritical(void)
{
    uint32_t primask;
    __asm volatile (
        "mrs %0, primask\n\t"
        "cpsid i"
        : "=r" (primask)
        :
        : "memory"
    );
    return primask;
}


/**
 * @brief Restore previous PRIMASK interrupt mask state
 */
static inline void USART_ExitCritical(uint32_t primask)
{
    __asm volatile (
        "msr primask, %0"
        :
        : "r" (primask)
        : "memory"
    );
}


/**
 * @brief Execute the RM0090 two-step read sequence (read USART_SR followed by read USART_DR)
 *        used by hardware to clear PE, FE, NF, ORE, and IDLE status flags
 */
static inline void USART_ClearSRDRFlags(const USART_RegDef_t *pUSARTx)
{
    (void)(pUSARTx->SR);
    (void)(pUSARTx->DR);
}


/**
 * @brief Encode and write one 8-bit or 9-bit character frame into USART_DR
 *
 * @return Number of bytes consumed from pTxBuffer (2U in 9-bit no-parity mode, 1U otherwise)
 */
static inline uint32_t USART_WriteDataFrame(USART_RegDef_t *pUSARTx,
                                            const __IO uint8_t *pTxBuffer,
                                            USART_WordLength_t WordLength,
                                            USART_ParityControl_t ParityControl)
{
    if (WordLength == USART_WORD_LEN_9BITS)
    {
        if (ParityControl == USART_PARITY_DISABLE)
        {
            // Assemble 9-bit frame byte-by-byte (little-endian) to avoid unaligned uint16_t pointer faults
            uint16_t tx_frame = ((uint16_t)pTxBuffer[0] | ((uint16_t)pTxBuffer[1] << 8U)) & 0x01FFU;
            pUSARTx->DR = tx_frame;
            return 2U;
        }

        // 8 data bits + 1 parity bit (MSB bit 8 is replaced by hardware parity generator)
        pUSARTx->DR = ((uint16_t)pTxBuffer[0] & 0x00FFU);
        return 1U;
    }

    if (ParityControl == USART_PARITY_DISABLE)
    {
        // 8 data bits, no parity
        pUSARTx->DR = ((uint16_t)pTxBuffer[0] & 0x00FFU);
    }
    else
    {
        // 7 data bits + 1 parity bit (MSB bit 7 is replaced by hardware parity generator)
        pUSARTx->DR = ((uint16_t)pTxBuffer[0] & 0x007FU);
    }

    return 1U;
}


/**
 * @brief Read and decode one 8-bit or 9-bit character frame from USART_DR into pRxBuffer
 *
 * @return Number of bytes written into pRxBuffer (2U in 9-bit no-parity mode, 1U otherwise)
 */
static inline uint32_t USART_ReadDataFrame(const USART_RegDef_t *pUSARTx,
                                           __IO uint8_t *pRxBuffer,
                                           USART_WordLength_t WordLength,
                                           USART_ParityControl_t ParityControl)
{
    if (WordLength == USART_WORD_LEN_9BITS)
    {
        if (ParityControl == USART_PARITY_DISABLE)
        {
            // Store 9-bit data frame byte-by-byte (little-endian) to avoid unaligned uint16_t pointer faults
            uint16_t rx_frame = (uint16_t)(pUSARTx->DR & 0x01FFU);
            pRxBuffer[0] = (uint8_t)(rx_frame & 0xFFU);
            pRxBuffer[1] = (uint8_t)((rx_frame >> 8U) & 0x01U);
            return 2U;
        }

        // 8 data bits + 1 parity bit (strip MSB bit 8 parity)
        pRxBuffer[0] = (uint8_t)(pUSARTx->DR & 0xFFU);
        return 1U;
    }

    if (ParityControl == USART_PARITY_DISABLE)
    {
        // 8 data bits, no parity
        pRxBuffer[0] = (uint8_t)(pUSARTx->DR & 0xFFU);
    }
    else
    {
        // 7 data bits + 1 parity bit (strip MSB bit 7 parity)
        pRxBuffer[0] = (uint8_t)(pUSARTx->DR & 0x7FU);
    }

    return 1U;
}


/**
 * @brief Verify whether pUSARTx points to a valid STM32F407 USART/UART instance
 */
static uint8_t USART_IsValidInstance(const USART_RegDef_t *pUSARTx)
{
    if (pUSARTx == USART1 || pUSARTx == USART2 || pUSARTx == USART3 ||
        pUSARTx == UART4  || pUSARTx == UART5  || pUSARTx == USART6)
    {
        return SET;
    }

    return CLEAR;
}


/**
 * @brief Verify whether WordLength and ParityControl hold valid enum values
 */
static uint8_t USART_IsValidFrameConfig(USART_WordLength_t WordLength, USART_ParityControl_t ParityControl)
{
    if (WordLength != USART_WORD_LEN_8BITS && WordLength != USART_WORD_LEN_9BITS)
        return CLEAR;

    if (ParityControl != USART_PARITY_DISABLE     &&
        ParityControl != USART_PARITY_ENABLE_EVEN &&
        ParityControl != USART_PARITY_ENABLE_ODD)
    {
        return CLEAR;
    }

    return SET;
}


/**
 * @brief Compute the USART_BRR register value using 32-bit integer rounding
 *
 * @details Per RM0090 Section 30.3.4 & 30.6.3:
 *          USARTDIV = f_PCLK / (8 * (2 - OVER8) * BaudRate)
 *
 *          Multiplying USARTDIV by the oversampling factor (16 or 8) yields:
 *          divider = round(f_PCLK / BaudRate) = (f_PCLK + (BaudRate / 2)) / BaudRate
 *
 *          - OVER8 = 0 (16x): Mantissa = divider >> 4, Fraction[3:0] = divider & 0x0F
 *          - OVER8 = 1 (8x) : Mantissa = divider >> 3, Fraction[2:0] = divider & 0x07
 *                             (DIV_Fraction[3] is automatically kept cleared to 0)
 *
 *          This avoids 64-bit software division on Cortex-M4 while handling fraction
 *          rounding carry into DIV_Mantissa and checking oversampling & 12-bit mantissa bounds.
 */
static USART_FunctionStatus_t USART_CalculateBRR(const USART_RegDef_t *pUSARTx,
                                                 USART_BaudRate_t BaudRate,
                                                 USART_OverSampling_t OverSampling,
                                                 uint32_t *pBRRValue)
{
    if ((uint32_t)BaudRate == 0U || pBRRValue == NULL)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    uint32_t f_pclkx = 0U;
    if (pUSARTx == USART1 || pUSARTx == USART6)
        f_pclkx = RCC_GetPCLK2Freq();
    else if (pUSARTx == USART2 || pUSARTx == USART3 || pUSARTx == UART4 || pUSARTx == UART5)
        f_pclkx = RCC_GetPCLK1Freq();
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    if (f_pclkx == 0U)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    uint32_t oversampling_div = 0U;
    if (OverSampling == USART_OVERSAMPLING_16)
        oversampling_div = 16U;
    else if (OverSampling == USART_OVERSAMPLING_8)
        oversampling_div = 8U;
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // BaudRate cannot exceed f_PCLK / oversampling (minimum hardware USARTDIV is 1.0; also prevents uint32_t overflow)
    if ((uint32_t)BaudRate > (f_pclkx / oversampling_div))
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Rounded integer representation of (USARTDIV * oversampling)
    uint32_t divider = (f_pclkx + ((uint32_t)BaudRate / 2U)) / (uint32_t)BaudRate;
    uint32_t mantissa_part = 0U;
    uint32_t fraction_part = 0U;

    if (OverSampling == USART_OVERSAMPLING_16)
    {
        mantissa_part = divider >> 4U;
        fraction_part = divider & 0x0FU;
    }
    else
    {
        mantissa_part = divider >> 3U;
        fraction_part = divider & 0x07U; // Keep DIV_Fraction[3] cleared when OVER8 = 1 (RM0090 30.6.3)
    }

    // DIV_Mantissa[11:0] must be within [1, 0xFFF]; 0 disables baud generation and >0xFFF overflows BRR
    if (mantissa_part == 0U || mantissa_part > 0x0FFFU)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    *pBRRValue = (mantissa_part << USART_BRR_DIV_MANTISSA_Pos) | (fraction_part << USART_BRR_DIV_FRACTION_Pos);

    return USART_FUNC_STATUS_OK;
}


/* ====================================================== APIs ====================================================== */

/**
 * @brief Enable or disable the peripheral clock for a USART/UART instance
 */
USART_FunctionStatus_t USART_PeripheralClockControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI)
{
    // Validate enable/disable state before touching RCC registers
    if (EN_or_DI != ENABLE && EN_or_DI != DISABLE)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    if (pUSARTx == USART1)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_USART1, EN_or_DI);
    else if (pUSARTx == USART2)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_USART2, EN_or_DI);
    else if (pUSARTx == USART3)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_USART3, EN_or_DI);
    else if (pUSARTx == UART4)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_UART4, EN_or_DI);
    else if (pUSARTx == UART5)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_UART5, EN_or_DI);
    else if (pUSARTx == USART6)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_USART6, EN_or_DI);
    else
        return USART_FUNC_STATUS_ERROR;

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Atomically enable or disable the USART/UART peripheral (CR1.UE bit)
 */
USART_FunctionStatus_t USART_PeripheralControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI)
{
    // Guard against NULL or invalid peripheral base address before dereferencing CR1
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_ERROR;

    if (EN_or_DI != ENABLE && EN_or_DI != DISABLE)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Protect CR1 read-modify-write against concurrent ISR modifications to TXEIE/TCIE/RXNEIE
    uint32_t primask = USART_EnterCritical();
    if (EN_or_DI == ENABLE)
        SET_BIT(pUSARTx->CR1, USART_CR1_UE_Pos);
    else
        CLEAR_BIT(pUSARTx->CR1, USART_CR1_UE_Pos);
    USART_ExitCritical(primask);

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Validate configuration parameters, configure CR1/CR2/CR3/BRR, and initialize IT state
 */
USART_FunctionStatus_t USART_Init(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_Mode_t Mode = pUSART_Handle->USART_Config.USART_Mode;
    USART_BaudRate_t BaudRate = pUSART_Handle->USART_Config.USART_BaudRate;
    USART_NumStopBit_t NumStopBit = pUSART_Handle->USART_Config.USART_NumStopBit;
    USART_WordLength_t WordLength = pUSART_Handle->USART_Config.USART_WordLength;
    USART_ParityControl_t ParityControl = pUSART_Handle->USART_Config.USART_ParityControl;
    USART_OverSampling_t OverSampling = pUSART_Handle->USART_Config.USART_OverSampling;
    USART_HWFlowControl_t HWFlowControl = pUSART_Handle->USART_Config.USART_HWFlowControl;

    uint32_t tempreg_cr1 = USART_CR1_RESET_VALUE;
    uint32_t tempreg_cr2 = USART_CR2_RESET_VALUE;
    uint32_t tempreg_cr3 = USART_CR3_RESET_VALUE;
    uint32_t tempreg_brr = USART_BRR_RESET_VALUE;

    // Configure USART Mode
    if (Mode == USART_MODE_ONLY_TX)
    {
        SET_BIT(tempreg_cr1, USART_CR1_TE_Pos);
        CLEAR_BIT(tempreg_cr1, USART_CR1_RE_Pos);
    }
    else if (Mode == USART_MODE_ONLY_RX)
    {
        CLEAR_BIT(tempreg_cr1, USART_CR1_TE_Pos);
        SET_BIT(tempreg_cr1, USART_CR1_RE_Pos);
    }
    else if (Mode == USART_MODE_TX_RX)
    {
        SET_BIT(tempreg_cr1, USART_CR1_TE_Pos);
        SET_BIT(tempreg_cr1, USART_CR1_RE_Pos);
    }
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Configure number of stop bits (0.5 and 1.5 stop bits are not supported on UART4 & UART5)
    tempreg_cr2 &= ~(3U << USART_CR2_STOP_Pos);
    if (NumStopBit == USART_NUM_STOPBIT_1)
        tempreg_cr2 |= (0U << USART_CR2_STOP_Pos);
    else if (NumStopBit == USART_NUM_STOPBIT_0_5)
    {
        if (pUSARTx == UART4 || pUSARTx == UART5)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        tempreg_cr2 |= (1U << USART_CR2_STOP_Pos);
    }
    else if (NumStopBit == USART_NUM_STOPBIT_2)
        tempreg_cr2 |= (2U << USART_CR2_STOP_Pos);
    else if (NumStopBit == USART_NUM_STOPBIT_1_5)
    {
        if (pUSARTx == UART4 || pUSARTx == UART5)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        tempreg_cr2 |= (3U << USART_CR2_STOP_Pos);
    }
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Configure Word Length
    if (WordLength == USART_WORD_LEN_8BITS)
        CLEAR_BIT(tempreg_cr1, USART_CR1_M_Pos);
    else if (WordLength == USART_WORD_LEN_9BITS)
        SET_BIT(tempreg_cr1, USART_CR1_M_Pos);
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Configure Parity Control
    if (ParityControl == USART_PARITY_DISABLE)
    {
        CLEAR_BIT(tempreg_cr1, USART_CR1_PCE_Pos);
        CLEAR_BIT(tempreg_cr1, USART_CR1_PS_Pos);
    }
    else if (ParityControl == USART_PARITY_ENABLE_EVEN)
    {
        SET_BIT(tempreg_cr1, USART_CR1_PCE_Pos);
        CLEAR_BIT(tempreg_cr1, USART_CR1_PS_Pos);
    }
    else if (ParityControl == USART_PARITY_ENABLE_ODD)
    {
        SET_BIT(tempreg_cr1, USART_CR1_PCE_Pos);
        SET_BIT(tempreg_cr1, USART_CR1_PS_Pos);
    }
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Configure Oversampling
    if (OverSampling == USART_OVERSAMPLING_16)
        CLEAR_BIT(tempreg_cr1, USART_CR1_OVER8_Pos);
    else if (OverSampling == USART_OVERSAMPLING_8)
        SET_BIT(tempreg_cr1, USART_CR1_OVER8_Pos);
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Configure Hardware Flow Control (CTS/RTS are not supported on UART4 & UART5)
    if (HWFlowControl == USART_HW_FLOW_NONE)
    {
        CLEAR_BIT(tempreg_cr3, USART_CR3_CTSE_Pos);
        CLEAR_BIT(tempreg_cr3, USART_CR3_RTSE_Pos);
    }
    else if (HWFlowControl == USART_HW_FLOW_CTS)
    {
        if (pUSARTx == UART4 || pUSARTx == UART5)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        SET_BIT(tempreg_cr3, USART_CR3_CTSE_Pos);
        CLEAR_BIT(tempreg_cr3, USART_CR3_RTSE_Pos);
    }
    else if (HWFlowControl == USART_HW_FLOW_RTS)
    {
        if (pUSARTx == UART4 || pUSARTx == UART5)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        CLEAR_BIT(tempreg_cr3, USART_CR3_CTSE_Pos);
        SET_BIT(tempreg_cr3, USART_CR3_RTSE_Pos);
    }
    else if (HWFlowControl == USART_HW_FLOW_CTS_RTS)
    {
        if (pUSARTx == UART4 || pUSARTx == UART5)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        SET_BIT(tempreg_cr3, USART_CR3_CTSE_Pos);
        SET_BIT(tempreg_cr3, USART_CR3_RTSE_Pos);
    }
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Compute and validate Baud Rate register (BRR) before enabling clock / writing hardware registers
    if (USART_CalculateBRR(pUSARTx, BaudRate, OverSampling, &tempreg_brr) != USART_FUNC_STATUS_OK)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Enable clock for the USART peripheral and apply all validated register configurations atomically
    USART_PeripheralClockControl(pUSARTx, ENABLE);

    uint32_t primask = USART_EnterCritical();
    pUSARTx->CR1 = tempreg_cr1;
    pUSARTx->CR2 = tempreg_cr2;
    pUSARTx->CR3 = tempreg_cr3;
    pUSARTx->BRR = tempreg_brr;

    // Initialize runtime state and buffers for interrupt-driven transfers
    pUSART_Handle->TxState = USART_APP_STATE_TX_READY;
    pUSART_Handle->pTxBuffer = NULL;
    pUSART_Handle->TxLen = 0U;

    pUSART_Handle->RxState = USART_APP_STATE_RX_READY;
    pUSART_Handle->pRxBuffer = NULL;
    pUSART_Handle->RxLen = 0U;
    USART_ExitCritical(primask);

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Reset all registers of a USART/UART peripheral via RCC APB1RSTR / APB2RSTR
 */
USART_FunctionStatus_t USART_DeInit(USART_RegDef_t *pUSARTx)
{
    if (pUSARTx == USART1)
        RCC_ResetPeripheral(RCC_PERIPHERAL_USART1);
    else if (pUSARTx == USART2)
        RCC_ResetPeripheral(RCC_PERIPHERAL_USART2);
    else if (pUSARTx == USART3)
        RCC_ResetPeripheral(RCC_PERIPHERAL_USART3);
    else if (pUSARTx == UART4)
        RCC_ResetPeripheral(RCC_PERIPHERAL_UART4);
    else if (pUSARTx == UART5)
        RCC_ResetPeripheral(RCC_PERIPHERAL_UART5);
    else if (pUSARTx == USART6)
        RCC_ResetPeripheral(RCC_PERIPHERAL_USART6);
    else
        return USART_FUNC_STATUS_ERROR;

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Read a single status flag from USART_SR
 */
uint8_t USART_GetFlagStatus(USART_RegDef_t *pUSARTx, uint8_t FlagName)
{
    // Guard against NULL/invalid peripheral pointer, out-of-range flag bit, and CTS on UART4/UART5
    if (USART_IsValidInstance(pUSARTx) == CLEAR || FlagName > USART_FLAG_CTS)
        return CLEAR;

    if (FlagName == USART_FLAG_CTS && (pUSARTx == UART4 || pUSARTx == UART5))
        return CLEAR;

    return (uint8_t)READ_BIT(pUSARTx->SR, FlagName);
}


/**
 * @brief Clear a software-clearable (rc_w0) status flag in USART_SR atomically
 *
 * @details Only RXNE (bit 5), TC (bit 6), LBD (bit 8), and CTS (bit 9, excluding UART4/UART5)
 *          support direct software clearing by writing 0 to USART_SR.
 *          Writing (sr_mask & ~(1U << FlagName)) clears only the target bit while keeping
 *          reserved bits at 0 (bits [31:9] on UART4/5, bits [31:10] on USART1/2/3/6) and
 *          avoiding read-modify-write races on concurrent rc_w0 flags.
 */
USART_FunctionStatus_t USART_ClearFlag(USART_RegDef_t *pUSARTx, uint8_t FlagName)
{
    // Guard against NULL or unrecognized peripheral instance
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Only rc_w0 flags (RXNE, TC, LBD, CTS) can be cleared by writing 0 to USART_SR
    if (FlagName != USART_FLAG_RXNE &&
        FlagName != USART_FLAG_TC   &&
        FlagName != USART_FLAG_LBD  &&
        FlagName != USART_FLAG_CTS)
    {
        return USART_FUNC_STATUS_INVALID_PARAMETER;
    }

    // CTS flag (bit 9) is reserved and unimplemented on UART4 and UART5 (RM0090 Section 30.6.1)
    if (pUSARTx == UART4 || pUSARTx == UART5)
    {
        if (FlagName == USART_FLAG_CTS)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        pUSARTx->SR = (USART_SR_UART_MASK & ~(1U << FlagName));
    }
    else
    {
        pUSARTx->SR = (USART_SR_USART_MASK & ~(1U << FlagName));
    }

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Transmit data over USART/UART in blocking (polling) mode
 */
USART_FunctionStatus_t USART_SendData(USART_Handle_t *pUSART_Handle, uint8_t *pTxBuffer, uint32_t DataLength)
{
    // Validate input pointers and non-zero transfer length (consistent with I2C/SPI blocking APIs)
    if (pUSART_Handle == NULL || pTxBuffer == NULL || DataLength == 0U)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Ensure transmitter direction is enabled in the handle configuration
    USART_Mode_t Mode = pUSART_Handle->USART_Config.USART_Mode;
    if (Mode != USART_MODE_ONLY_TX && Mode != USART_MODE_TX_RX)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_WordLength_t WordLength = pUSART_Handle->USART_Config.USART_WordLength;
    USART_ParityControl_t ParityControl = pUSART_Handle->USART_Config.USART_ParityControl;
    if (USART_IsValidFrameConfig(WordLength, ParityControl) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    /*
     * Only 9-bit word length WITH parity disabled consumes 2 bytes per frame (9 data bits).
     * When parity is enabled in 9-bit mode, the frame carries 8 data bits + 1 hardware parity bit,
     * so each character in pTxBuffer is 1 byte (odd DataLength is valid).
     */
    if (WordLength == USART_WORD_LEN_9BITS &&
        ParityControl == USART_PARITY_DISABLE &&
        ((DataLength % 2U) != 0U))
    {
        return USART_FUNC_STATUS_INVALID_PARAMETER;
    }

    // Verify peripheral (UE) and transmitter (TE) are enabled in hardware to avoid an infinite polling hang
    uint32_t cr1 = pUSARTx->CR1;
    if (READ_BIT(cr1, USART_CR1_UE_Pos) == CLEAR || READ_BIT(cr1, USART_CR1_TE_Pos) == CLEAR)
        return USART_FUNC_STATUS_ERROR;

    // Prevent corrupting an ongoing interrupt-driven transmission
    if (pUSART_Handle->TxState != USART_APP_STATE_TX_READY)
        return USART_FUNC_STATUS_BUSY;

    while (DataLength > 0U)
    {
        // Wait until TXE flag is set in SR
        while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == CLEAR);

        uint32_t consumed = USART_WriteDataFrame(pUSARTx, pTxBuffer, WordLength, ParityControl);
        pTxBuffer += consumed;
        DataLength -= consumed;
    }

    // Wait until TC (Transmission Complete) flag is set so the last frame finishes shifting out
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TC) == CLEAR);

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Receive data over USART/UART in blocking (polling) mode
 */
USART_FunctionStatus_t USART_ReceiveData(USART_Handle_t *pUSART_Handle, uint8_t *pRxBuffer, uint32_t DataLength)
{
    // Validate input pointers and non-zero transfer length (consistent with I2C/SPI blocking APIs)
    if (pUSART_Handle == NULL || pRxBuffer == NULL || DataLength == 0U)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Ensure receiver direction is enabled in the handle configuration
    USART_Mode_t Mode = pUSART_Handle->USART_Config.USART_Mode;
    if (Mode != USART_MODE_ONLY_RX && Mode != USART_MODE_TX_RX)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_WordLength_t WordLength = pUSART_Handle->USART_Config.USART_WordLength;
    USART_ParityControl_t ParityControl = pUSART_Handle->USART_Config.USART_ParityControl;
    if (USART_IsValidFrameConfig(WordLength, ParityControl) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    /*
     * Only 9-bit word length WITH parity disabled stores 2 bytes per received frame (9 data bits).
     * When parity is enabled in 9-bit mode, bit 8 is the received parity bit and bits [7:0] carry
     * 1 data byte per frame (odd DataLength is valid).
     */
    if (WordLength == USART_WORD_LEN_9BITS &&
        ParityControl == USART_PARITY_DISABLE &&
        ((DataLength % 2U) != 0U))
    {
        return USART_FUNC_STATUS_INVALID_PARAMETER;
    }

    // Verify peripheral (UE) and receiver (RE) are enabled in hardware to avoid an infinite polling hang
    uint32_t cr1 = pUSARTx->CR1;
    if (READ_BIT(cr1, USART_CR1_UE_Pos) == CLEAR || READ_BIT(cr1, USART_CR1_RE_Pos) == CLEAR)
        return USART_FUNC_STATUS_ERROR;

    // Prevent racing with an ongoing interrupt-driven reception
    if (pUSART_Handle->RxState != USART_APP_STATE_RX_READY)
        return USART_FUNC_STATUS_BUSY;

    while (DataLength > 0U)
    {
        // Wait until RXNE flag is set in SR
        while (USART_GetFlagStatus(pUSARTx, USART_FLAG_RXNE) == CLEAR);

        uint32_t received = USART_ReadDataFrame(pUSARTx, pRxBuffer, WordLength, ParityControl);
        pRxBuffer += received;
        DataLength -= received;
    }

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Start non-blocking (interrupt-driven) transmission
 *
 * @details Validates pointers, peripheral instance, TX mode, frame format, even
 *          byte count for 9-bit no-parity frames, and hardware UE/TE enable state.
 *          Updates handle state and CR1.TXEIE inside a short critical section to prevent
 *          read-modify-write races with concurrent full-duplex RX interrupts.
 *          TCIE is explicitly cleared here and armed only after the final frame is written
 *          to DR in USART_TXE_Handler() to avoid an immediate TC interrupt while SR.TC = 1.
 */
USART_FunctionStatus_t USART_SendDataIT(USART_Handle_t *pUSART_Handle, uint8_t *pTxBuffer, uint32_t DataLength)
{
    // Guard against NULL pointers and zero-length transfer requests
    if (pUSART_Handle == NULL || pTxBuffer == NULL || DataLength == 0U)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Reject transmission if transmitter is not enabled in configuration
    USART_Mode_t Mode = pUSART_Handle->USART_Config.USART_Mode;
    if (Mode != USART_MODE_ONLY_TX && Mode != USART_MODE_TX_RX)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_WordLength_t WordLength = pUSART_Handle->USART_Config.USART_WordLength;
    USART_ParityControl_t ParityControl = pUSART_Handle->USART_Config.USART_ParityControl;
    if (USART_IsValidFrameConfig(WordLength, ParityControl) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // 9-bit word length without parity consumes 2 bytes per frame; odd DataLength would underflow TxLen
    if (WordLength == USART_WORD_LEN_9BITS &&
        ParityControl == USART_PARITY_DISABLE &&
        ((DataLength % 2U) != 0U))
    {
        return USART_FUNC_STATUS_INVALID_PARAMETER;
    }

    // Verify peripheral (UE) and transmitter (TE) are active in CR1 before arming TXEIE
    uint32_t cr1_check = pUSARTx->CR1;
    if (READ_BIT(cr1_check, USART_CR1_UE_Pos) == CLEAR || READ_BIT(cr1_check, USART_CR1_TE_Pos) == CLEAR)
        return USART_FUNC_STATUS_ERROR;

    // Atomically check busy state, initialize TX transfer context, and arm CR1.TXEIE
    uint32_t primask = USART_EnterCritical();
    if (pUSART_Handle->TxState != USART_APP_STATE_TX_READY)
    {
        USART_ExitCritical(primask);
        return USART_FUNC_STATUS_BUSY;
    }

    pUSART_Handle->pTxBuffer = pTxBuffer;
    pUSART_Handle->TxLen = DataLength;
    pUSART_Handle->TxState = USART_APP_STATE_TX_BUSY;

    uint32_t tempreg_cr1 = pUSARTx->CR1;
    CLEAR_BIT(tempreg_cr1, USART_CR1_TCIE_Pos);
    SET_BIT(tempreg_cr1, USART_CR1_TXEIE_Pos);
    pUSARTx->CR1 = tempreg_cr1;
    USART_ExitCritical(primask);

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Start non-blocking (interrupt-driven) reception
 *
 * @details Validates pointers, peripheral instance, RX mode, frame format, even
 *          byte count for 9-bit no-parity frames, and hardware UE/RE enable state.
 *          Updates handle state and CR1.RXNEIE inside a short critical section to prevent
 *          read-modify-write races with concurrent full-duplex TX interrupts.
 */
USART_FunctionStatus_t USART_ReceiveDataIT(USART_Handle_t *pUSART_Handle, uint8_t *pRxBuffer, uint32_t DataLength)
{
    // Guard against NULL pointers and zero-length receive requests
    if (pUSART_Handle == NULL || pRxBuffer == NULL || DataLength == 0U)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Reject reception if receiver is not enabled in configuration
    USART_Mode_t Mode = pUSART_Handle->USART_Config.USART_Mode;
    if (Mode != USART_MODE_ONLY_RX && Mode != USART_MODE_TX_RX)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_WordLength_t WordLength = pUSART_Handle->USART_Config.USART_WordLength;
    USART_ParityControl_t ParityControl = pUSART_Handle->USART_Config.USART_ParityControl;
    if (USART_IsValidFrameConfig(WordLength, ParityControl) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // 9-bit word length without parity stores 2 bytes per frame; odd DataLength would underflow RxLen
    if (WordLength == USART_WORD_LEN_9BITS &&
        ParityControl == USART_PARITY_DISABLE &&
        ((DataLength % 2U) != 0U))
    {
        return USART_FUNC_STATUS_INVALID_PARAMETER;
    }

    // Verify peripheral (UE) and receiver (RE) are active in CR1 before arming RXNEIE
    uint32_t cr1_check = pUSARTx->CR1;
    if (READ_BIT(cr1_check, USART_CR1_UE_Pos) == CLEAR || READ_BIT(cr1_check, USART_CR1_RE_Pos) == CLEAR)
        return USART_FUNC_STATUS_ERROR;

    // Atomically check busy state, initialize RX transfer context, and arm CR1.RXNEIE
    uint32_t primask = USART_EnterCritical();
    if (pUSART_Handle->RxState != USART_APP_STATE_RX_READY)
    {
        USART_ExitCritical(primask);
        return USART_FUNC_STATUS_BUSY;
    }

    pUSART_Handle->pRxBuffer = pRxBuffer;
    pUSART_Handle->RxLen = DataLength;
    pUSART_Handle->RxState = USART_APP_STATE_RX_BUSY;

    uint32_t tempreg_cr1 = pUSARTx->CR1;
    SET_BIT(tempreg_cr1, USART_CR1_RXNEIE_Pos);
    pUSARTx->CR1 = tempreg_cr1;
    USART_ExitCritical(primask);

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Atomically disable TX interrupts (TXEIE, TCIE) and reset TX handle state to TX_READY
 */
USART_FunctionStatus_t USART_CloseTx(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;

    uint32_t primask = USART_EnterCritical();
    uint32_t tempreg_cr1 = pUSARTx->CR1;
    CLEAR_BIT(tempreg_cr1, USART_CR1_TXEIE_Pos);
    CLEAR_BIT(tempreg_cr1, USART_CR1_TCIE_Pos);
    pUSARTx->CR1 = tempreg_cr1;

    pUSART_Handle->pTxBuffer = NULL;
    pUSART_Handle->TxLen = 0U;
    pUSART_Handle->TxState = USART_APP_STATE_TX_READY;
    USART_ExitCritical(primask);

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Atomically disable RX interrupt (RXNEIE) and reset RX handle state to RX_READY
 */
USART_FunctionStatus_t USART_CloseRx(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;

    uint32_t primask = USART_EnterCritical();
    uint32_t tempreg_cr1 = pUSARTx->CR1;
    CLEAR_BIT(tempreg_cr1, USART_CR1_RXNEIE_Pos);
    pUSARTx->CR1 = tempreg_cr1;

    pUSART_Handle->pRxBuffer = NULL;
    pUSART_Handle->RxLen = 0U;
    pUSART_Handle->RxState = USART_APP_STATE_RX_READY;
    USART_ExitCritical(primask);

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Collect a bitmask of currently active and enabled USART/UART interrupt events
 *
 * @details Snapshots SR, CR1, CR2, and CR3 once to minimize volatile APB bus reads inside
 *          the ISR, exports the SR snapshot to the caller, and pairs each status flag with
 *          its corresponding interrupt enable bit (RM0090 Section 30.4, Table 141).
 */
static uint32_t USART_GetPendingEvents(const USART_RegDef_t *pUSARTx, uint32_t *pSRSnapshot)
{
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_IRQ_EVENT_NONE;

    uint32_t events = USART_IRQ_EVENT_NONE;
    uint32_t sr  = pUSARTx->SR;
    uint32_t cr1 = pUSARTx->CR1;
    uint32_t cr2 = pUSARTx->CR2;
    uint32_t cr3 = pUSARTx->CR3;

    if (pSRSnapshot != NULL)
        *pSRSnapshot = sr;

    if (READ_BIT(sr, USART_FLAG_TXE) && READ_BIT(cr1, USART_CR1_TXEIE_Pos))
        events |= USART_IRQ_EVENT_TXE;

    if (pUSARTx != UART4 && pUSARTx != UART5 &&
        READ_BIT(sr, USART_FLAG_CTS) && READ_BIT(cr3, USART_CR3_CTSIE_Pos))
    {
        events |= USART_IRQ_EVENT_CTS;
    }

    if (READ_BIT(sr, USART_FLAG_TC) && READ_BIT(cr1, USART_CR1_TCIE_Pos))
        events |= USART_IRQ_EVENT_TC;

    if (READ_BIT(sr, USART_FLAG_RXNE) && READ_BIT(cr1, USART_CR1_RXNEIE_Pos))
        events |= USART_IRQ_EVENT_RXNE;

    if (READ_BIT(sr, USART_FLAG_ORE) &&
        (READ_BIT(cr1, USART_CR1_RXNEIE_Pos) || READ_BIT(cr3, USART_CR3_EIE_Pos)))
    {
        events |= USART_IRQ_EVENT_ORE;
    }

    if (READ_BIT(sr, USART_FLAG_IDLE) && READ_BIT(cr1, USART_CR1_IDLEIE_Pos))
        events |= USART_IRQ_EVENT_IDLE;

    if (READ_BIT(sr, USART_FLAG_PE) && READ_BIT(cr1, USART_CR1_PEIE_Pos))
        events |= USART_IRQ_EVENT_PE;

    if (READ_BIT(sr, USART_FLAG_LBD) && READ_BIT(cr2, USART_CR2_LBDIE_Pos))
        events |= USART_IRQ_EVENT_LBD;

    if (READ_BIT(sr, USART_FLAG_NF) && READ_BIT(cr3, USART_CR3_EIE_Pos))
        events |= USART_IRQ_EVENT_NF;

    if (READ_BIT(sr, USART_FLAG_FE) && READ_BIT(cr3, USART_CR3_EIE_Pos))
        events |= USART_IRQ_EVENT_FE;

    return events;
}


/**
 * @brief Dispatch pending USART/UART interrupt events to their internal sub-handlers
 *
 * @details Execution order is carefully structured around STM32F4 USART_SR hardware clearing rules:
 *          1. Receiver errors (PE, FE, NF, ORE) vs valid RXNE data:
 *             - PE is cleared only after RXNE = 1 (RM0090 Section 30.6.1).
 *             - If any clearable RX error is active, a single SR->DR read sequence clears all
 *               latched SR[4:0] flags and discards the corrupted/overrun frame without running
 *               USART_RXNE_Handler() (preventing buffer corruption and duplicate DR reads).
 *             - Otherwise, valid RXNE data is read into pRxBuffer before IDLE is serviced so
 *               the final byte preceding an idle line is never discarded.
 *          2. IDLE line event (clears SR->DR only if not already cleared by step 1).
 *          3. Line/control rc_w0 events (CTS, LBD) cleared atomically via USART_ClearFlag().
 *          4. Transmitter events (TC, TXE) for full-duplex concurrent transmission.
 */
USART_FunctionStatus_t USART_IRQHandling(USART_Handle_t *pUSART_Handle)
{
    // Guard against NULL handle or invalid peripheral base address before accessing registers
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    uint32_t sr_snapshot = 0U;
    uint32_t events = USART_GetPendingEvents(pUSARTx, &sr_snapshot);
    if (events == USART_IRQ_EVENT_NONE)
        return USART_FUNC_STATUS_NOT_HANDLE;

    USART_FunctionStatus_t status = USART_FUNC_STATUS_NOT_HANDLE;
    USART_FunctionStatus_t sub_status;

    // 1. Evaluate receiver error flags vs valid RXNE reception
    uint32_t clearable_rx_errors = events & (USART_IRQ_EVENT_FE | USART_IRQ_EVENT_NF | USART_IRQ_EVENT_ORE);

    if (events & USART_IRQ_EVENT_PE)
    {
        // RM0090 Section 30.6.1: Software must wait for RXNE = 1 before clearing PE
        if (READ_BIT(sr_snapshot, USART_FLAG_RXNE) == SET ||
            USART_GetFlagStatus(pUSARTx, USART_FLAG_RXNE) == SET)
        {
            clearable_rx_errors |= USART_IRQ_EVENT_PE;
        }
        else if (READ_BIT(pUSARTx->CR1, USART_CR1_UE_Pos) == CLEAR ||
                 READ_BIT(pUSARTx->CR1, USART_CR1_RE_Pos) == CLEAR)
        {
            // Receiver is off so RXNE cannot assert; disable PEIE to prevent an infinite ISR loop
            CLEAR_BIT(pUSARTx->CR1, USART_CR1_PEIE_Pos);
        }
    }

    if (clearable_rx_errors != 0U)
    {
        // Clear all latched SR[4:0]/RXNE flags in a single SR->DR read sequence before callbacks
        USART_ClearSRDRFlags(pUSARTx);

        if (clearable_rx_errors & USART_IRQ_EVENT_PE)
        {
            sub_status = USART_PE_Handler(pUSART_Handle);
            if (sub_status == USART_FUNC_STATUS_INVALID_PARAMETER)
                return USART_FUNC_STATUS_INVALID_PARAMETER;
            if (sub_status == USART_FUNC_STATUS_HANDLE)
                status = USART_FUNC_STATUS_HANDLE;
        }

        if (clearable_rx_errors & USART_IRQ_EVENT_FE)
        {
            sub_status = USART_FE_Handler(pUSART_Handle);
            if (sub_status == USART_FUNC_STATUS_INVALID_PARAMETER)
                return USART_FUNC_STATUS_INVALID_PARAMETER;
            if (sub_status == USART_FUNC_STATUS_HANDLE)
                status = USART_FUNC_STATUS_HANDLE;
        }

        if (clearable_rx_errors & USART_IRQ_EVENT_NF)
        {
            sub_status = USART_NF_Handler(pUSART_Handle);
            if (sub_status == USART_FUNC_STATUS_INVALID_PARAMETER)
                return USART_FUNC_STATUS_INVALID_PARAMETER;
            if (sub_status == USART_FUNC_STATUS_HANDLE)
                status = USART_FUNC_STATUS_HANDLE;
        }

        if (clearable_rx_errors & USART_IRQ_EVENT_ORE)
        {
            sub_status = USART_ORE_Handler(pUSART_Handle);
            if (sub_status == USART_FUNC_STATUS_INVALID_PARAMETER)
                return USART_FUNC_STATUS_INVALID_PARAMETER;
            if (sub_status == USART_FUNC_STATUS_HANDLE)
                status = USART_FUNC_STATUS_HANDLE;
        }
    }
    else if (events & USART_IRQ_EVENT_RXNE)
    {
        sub_status = USART_RXNE_Handler(pUSART_Handle);
        if (sub_status == USART_FUNC_STATUS_INVALID_PARAMETER)
            return USART_FUNC_STATUS_INVALID_PARAMETER;
        if (sub_status == USART_FUNC_STATUS_HANDLE)
            status = USART_FUNC_STATUS_HANDLE;
    }

    // 2. Service IDLE line detection after capturing any valid preceding RXNE frame
    if (events & USART_IRQ_EVENT_IDLE)
    {
        sub_status = USART_IDLE_Handler(pUSART_Handle);
        if (sub_status == USART_FUNC_STATUS_INVALID_PARAMETER)
            return USART_FUNC_STATUS_INVALID_PARAMETER;
        if (sub_status == USART_FUNC_STATUS_HANDLE)
            status = USART_FUNC_STATUS_HANDLE;
    }

    // 3. Service independent rc_w0 control/line interrupts (CTS, LBD)
    if (events & USART_IRQ_EVENT_CTS)
    {
        sub_status = USART_CTS_Handler(pUSART_Handle);
        if (sub_status == USART_FUNC_STATUS_INVALID_PARAMETER)
            return USART_FUNC_STATUS_INVALID_PARAMETER;
        if (sub_status == USART_FUNC_STATUS_HANDLE)
            status = USART_FUNC_STATUS_HANDLE;
    }

    if (events & USART_IRQ_EVENT_LBD)
    {
        sub_status = USART_LBD_Handler(pUSART_Handle);
        if (sub_status == USART_FUNC_STATUS_INVALID_PARAMETER)
            return USART_FUNC_STATUS_INVALID_PARAMETER;
        if (sub_status == USART_FUNC_STATUS_HANDLE)
            status = USART_FUNC_STATUS_HANDLE;
    }

    // 4. Service transmitter completion (TC) and transmit buffer empty (TXE) interrupts
    if (events & USART_IRQ_EVENT_TC)
    {
        sub_status = USART_TC_Handler(pUSART_Handle);
        if (sub_status == USART_FUNC_STATUS_INVALID_PARAMETER)
            return USART_FUNC_STATUS_INVALID_PARAMETER;
        if (sub_status == USART_FUNC_STATUS_HANDLE)
            status = USART_FUNC_STATUS_HANDLE;
    }

    if (events & USART_IRQ_EVENT_TXE)
    {
        sub_status = USART_TXE_Handler(pUSART_Handle);
        if (sub_status == USART_FUNC_STATUS_INVALID_PARAMETER)
            return USART_FUNC_STATUS_INVALID_PARAMETER;
        if (sub_status == USART_FUNC_STATUS_HANDLE)
            status = USART_FUNC_STATUS_HANDLE;
    }

    return status;
}


/**
 * @brief Internal handler for Transmission Complete (TC) interrupt
 *
 * @details - When an IT transfer is finishing (TxState == TX_BUSY and TxLen == 0), closes
 *            the TX transfer (disabling TCIE/TXEIE and resetting TxState to TX_READY),
 *            clears SR.TC, and notifies the application with USART_APP_STATE_TX_COMPLETE.
 *          - If TCIE was prematurely active while TxLen > 0, masks TCIE so TXE finishes first.
 *          - If TCIE was enabled standalone (TxState != TX_BUSY), clears SR.TC and notifies
 *            the application with USART_APP_STATE_TC.
 */
static USART_FunctionStatus_t USART_TC_Handler(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;

    if (pUSART_Handle->TxState == USART_APP_STATE_TX_BUSY)
    {
        if (pUSART_Handle->TxLen == 0U)
        {
            USART_CloseTx(pUSART_Handle);
            USART_ClearFlag(pUSARTx, USART_FLAG_TC);
            USART_AppEventCallBack(pUSART_Handle, USART_APP_STATE_TX_COMPLETE);
            return USART_FUNC_STATUS_HANDLE;
        }

        // Premature TCIE while bytes remain: mask TCIE and let TXE handler finish sending
        CLEAR_BIT(pUSARTx->CR1, USART_CR1_TCIE_Pos);
        return USART_FUNC_STATUS_NOT_HANDLE;
    }

    // Standalone TC interrupt outside USART_SendDataIT(): clear TC flag to prevent an ISR storm
    USART_ClearFlag(pUSARTx, USART_FLAG_TC);
    USART_AppEventCallBack(pUSART_Handle, USART_APP_STATE_TC);
    return USART_FUNC_STATUS_HANDLE;
}


/**
 * @brief Internal handler for Transmit Data Register Empty (TXE) interrupt
 *
 * @details Writes the next 8-bit or 9-bit frame from pTxBuffer into DR and updates
 *          the buffer pointer and remaining byte count. Once TxLen reaches 0,
 *          disables TXEIE and enables TCIE to wait for physical completion on the wire.
 *          Defensively masks TXEIE if invoked while not in TX_BUSY state to prevent an ISR storm.
 */
static USART_FunctionStatus_t USART_TXE_Handler(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    USART_WordLength_t WordLength = pUSART_Handle->USART_Config.USART_WordLength;
    USART_ParityControl_t ParityControl = pUSART_Handle->USART_Config.USART_ParityControl;

    if (pUSART_Handle->TxState == USART_APP_STATE_TX_BUSY)
    {
        if (pUSART_Handle->TxLen > 0U)
        {
            // Defensively guard against corrupted handle state; close TX to prevent an ISR storm
            if (pUSART_Handle->pTxBuffer == NULL ||
                USART_IsValidFrameConfig(WordLength, ParityControl) == CLEAR ||
                (WordLength == USART_WORD_LEN_9BITS && ParityControl == USART_PARITY_DISABLE && pUSART_Handle->TxLen < 2U))
            {
                USART_CloseTx(pUSART_Handle);
                return USART_FUNC_STATUS_INVALID_PARAMETER;
            }

            uint32_t consumed = USART_WriteDataFrame(pUSARTx, pUSART_Handle->pTxBuffer, WordLength, ParityControl);
            pUSART_Handle->pTxBuffer += consumed;
            pUSART_Handle->TxLen -= consumed;
        }

        // Switch from TXEIE to TCIE once all bytes have been loaded into DR
        if (pUSART_Handle->TxLen == 0U)
        {
            uint32_t tempreg_cr1 = pUSARTx->CR1;
            CLEAR_BIT(tempreg_cr1, USART_CR1_TXEIE_Pos);
            SET_BIT(tempreg_cr1, USART_CR1_TCIE_Pos);
            pUSARTx->CR1 = tempreg_cr1;
        }

        return USART_FUNC_STATUS_HANDLE;
    }

    // Stray TXEIE when transmitter state is idle: disable TXEIE so TXE = 1 cannot lock up the MCU
    CLEAR_BIT(pUSARTx->CR1, USART_CR1_TXEIE_Pos);
    return USART_FUNC_STATUS_NOT_HANDLE;
}


/**
 * @brief Internal handler for Read Data Register Not Empty (RXNE) interrupt
 *
 * @details Reads the received 8-bit or 9-bit frame from DR into pRxBuffer, masking out
 *          hardware parity bits when enabled. Once RxLen reaches 0, closes RX (disabling
 *          RXNEIE and restoring RxState to RX_READY) before notifying the application so
 *          USART_ReceiveDataIT() can be safely re-armed inside the callback.
 */
static USART_FunctionStatus_t USART_RXNE_Handler(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    USART_WordLength_t WordLength = pUSART_Handle->USART_Config.USART_WordLength;
    USART_ParityControl_t ParityControl = pUSART_Handle->USART_Config.USART_ParityControl;

    if (pUSART_Handle->RxState == USART_APP_STATE_RX_BUSY && pUSART_Handle->RxLen > 0U)
    {
        // Defensively guard against corrupted handle state; close RX to prevent an ISR storm
        if (pUSART_Handle->pRxBuffer == NULL ||
            USART_IsValidFrameConfig(WordLength, ParityControl) == CLEAR ||
            (WordLength == USART_WORD_LEN_9BITS && ParityControl == USART_PARITY_DISABLE && pUSART_Handle->RxLen < 2U))
        {
            USART_CloseRx(pUSART_Handle);
            return USART_FUNC_STATUS_INVALID_PARAMETER;
        }

        uint32_t received = USART_ReadDataFrame(pUSARTx, pUSART_Handle->pRxBuffer, WordLength, ParityControl);
        pUSART_Handle->pRxBuffer += received;
        pUSART_Handle->RxLen -= received;

        if (pUSART_Handle->RxLen == 0U)
        {
            USART_CloseRx(pUSART_Handle);
            USART_AppEventCallBack(pUSART_Handle, USART_APP_STATE_RX_COMPLETE);
        }

        return USART_FUNC_STATUS_HANDLE;
    }

    // Stray RXNEIE when receiver state is idle or zero-length: mask RXNEIE to prevent an ISR storm
    CLEAR_BIT(pUSARTx->CR1, USART_CR1_RXNEIE_Pos);
    return USART_FUNC_STATUS_NOT_HANDLE;
}


/**
 * @brief Internal handler for CTS status toggle interrupt (USART1, USART2, USART3, USART6)
 *
 * @details Clears SR.CTS atomically (rc_w0) and notifies the application via callback.
 *          Refer to RM0090 Section 30.6.1 (Bit 9 CTS) & Section 30.6.6 (Bit 10 CTSIE).
 */
static USART_FunctionStatus_t USART_CTS_Handler(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (pUSARTx == UART4 || pUSARTx == UART5)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_ClearFlag(pUSARTx, USART_FLAG_CTS);
    USART_AppEventCallBack(pUSART_Handle, USART_APP_STATE_CTS);
    return USART_FUNC_STATUS_HANDLE;
}


/**
 * @brief Internal handler for IDLE line detected interrupt
 *
 * @details Clears SR.IDLE via the SR->DR read sequence only if SR.IDLE is still set
 *          (avoiding a redundant DR read when a preceding RXNE or error clear in the
 *          same ISR invocation already cleared IDLE), then notifies the application.
 *          Refer to RM0090 Section 30.6.1 (Bit 4 IDLE).
 */
static USART_FunctionStatus_t USART_IDLE_Handler(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (READ_BIT(pUSARTx->SR, USART_FLAG_IDLE) == SET)
        USART_ClearSRDRFlags(pUSARTx);

    USART_AppEventCallBack(pUSART_Handle, USART_APP_STATE_IDLE);
    return USART_FUNC_STATUS_HANDLE;
}


/**
 * @brief Internal handler for Overrun Error (ORE) interrupt
 *
 * @details Triggered when a new character finishes shifting in while RXNE = 1
 *          (enabled by CR1.RXNEIE or CR3.EIE). Ensures SR.ORE is cleared via SR->DR
 *          read sequence if still pending and notifies the application.
 *          Refer to RM0090 Section 30.3.3 & Section 30.6.1 (Bit 3 ORE).
 */
static USART_FunctionStatus_t USART_ORE_Handler(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (READ_BIT(pUSARTx->SR, USART_FLAG_ORE) == SET)
        USART_ClearSRDRFlags(pUSARTx);

    USART_AppEventCallBack(pUSART_Handle, USART_APP_STATE_ORE);
    return USART_FUNC_STATUS_HANDLE;
}


/**
 * @brief Internal handler for Parity Error (PE) interrupt
 *
 * @details Per RM0090 Section 30.6.1 (Bit 0 PE), software must wait for RXNE = 1
 *          before clearing PE via the SR->DR read sequence. If PE was already cleared
 *          by the coalesced error sequence in USART_IRQHandling(), notifies immediately.
 */
static USART_FunctionStatus_t USART_PE_Handler(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (READ_BIT(pUSARTx->SR, USART_FLAG_PE) == SET)
    {
        if (USART_GetFlagStatus(pUSARTx, USART_FLAG_RXNE) == CLEAR)
            return USART_FUNC_STATUS_NOT_HANDLE;

        USART_ClearSRDRFlags(pUSARTx);
    }

    USART_AppEventCallBack(pUSART_Handle, USART_APP_STATE_PE);
    return USART_FUNC_STATUS_HANDLE;
}


/**
 * @brief Internal handler for LIN Break Detection (LBD) interrupt
 *
 * @details Clears SR.LBD atomically (rc_w0) and notifies the application via callback.
 *          Refer to RM0090 Section 30.6.1 (Bit 8 LBD) & Section 30.6.5 (Bit 6 LBDIE).
 */
static USART_FunctionStatus_t USART_LBD_Handler(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    USART_ClearFlag(pUSARTx, USART_FLAG_LBD);
    USART_AppEventCallBack(pUSART_Handle, USART_APP_STATE_LBD);
    return USART_FUNC_STATUS_HANDLE;
}


/**
 * @brief Internal handler for Noise Flag (NF) error interrupt (enabled by CR3.EIE)
 *
 * @details Ensures SR.NF is cleared via SR->DR read sequence if still pending and
 *          notifies the application via callback. Refer to RM0090 Section 30.6.1 (Bit 2 NF).
 */
static USART_FunctionStatus_t USART_NF_Handler(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (READ_BIT(pUSARTx->SR, USART_FLAG_NF) == SET)
        USART_ClearSRDRFlags(pUSARTx);

    USART_AppEventCallBack(pUSART_Handle, USART_APP_STATE_NF);
    return USART_FUNC_STATUS_HANDLE;
}


/**
 * @brief Internal handler for Framing Error (FE) interrupt (enabled by CR3.EIE)
 *
 * @details Ensures SR.FE is cleared via SR->DR read sequence if still pending and
 *          notifies the application via callback. Refer to RM0090 Section 30.6.1 (Bit 1 FE).
 */
static USART_FunctionStatus_t USART_FE_Handler(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL || USART_IsValidInstance(pUSART_Handle->pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (READ_BIT(pUSARTx->SR, USART_FLAG_FE) == SET)
        USART_ClearSRDRFlags(pUSARTx);

    USART_AppEventCallBack(pUSART_Handle, USART_APP_STATE_FE);
    return USART_FUNC_STATUS_HANDLE;
}


/**
 * @brief Default weak implementation of the application event callback
 *
 * @note Matches the weak callback pattern in i2c-driver.c and spi-driver.c;
 *       override this function without __weak in application code.
 */
__weak void USART_AppEventCallBack(USART_Handle_t *pUSART_Handle, USART_AppState_t AppState)
{
    (void)(pUSART_Handle);
    (void)(AppState);
}
