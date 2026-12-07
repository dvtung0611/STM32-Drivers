/**
 * File name: usart-driver.h
 * 
 * Created on: 30/11/2026
 * Author: Van Tung Dinh
 */

#ifndef INC_USART_DRIVER_H_
#define INC_USART_DRIVER_H_

#include <stdint.h>
#include "stm32f407xx.h"


/* ===================================================== MACROS ===================================================== */

/**
 * @USART_RESET_REGISTER_VALUE
 */
#define USART_SR_RESET_VALUE                (0x00C0U)
#define USART_BRR_RESET_VALUE               (0x0000U)
#define USART_CR1_RESET_VALUE               (0x0000U)
#define USART_CR2_RESET_VALUE               (0x0000U)
#define USART_CR3_RESET_VALUE               (0x0000U)
#define USART_GTPR_RESET_VALUE              (0x0000U)

#define USART_SR_USART_MASK                 (0x03FFU)   /*!< Active status bits [9:0] for USART1/2/3/6 */
#define USART_SR_UART_MASK                  (0x01FFU)   /*!< Active status bits [8:0] for UART4/5 (bit 9 reserved) */


/* ================================================== BIT POSITION ================================================== */

/**
 * @USART_SR
 */
#define USART_SR_PE_Pos                 (0U)    /*!< Parity error                       | Bit 0 */
#define USART_SR_FE_Pos                 (1U)    /*!< Framing error                      | Bit 1 */
#define USART_SR_NF_Pos                 (2U)    /*!< Noise detected flag                | Bit 2 */
#define USART_SR_ORE_Pos                (3U)    /*!< Overrun error                      | Bit 3 */
#define USART_SR_IDLE_Pos               (4U)    /*!< IDLE line detected                 | Bit 4 */
#define USART_SR_RXNE_Pos               (5U)    /*!< Read data register not empty       | Bit 5 */
#define USART_SR_TC_Pos                 (6U)    /*!< Transmission complete              | Bit 6 */
#define USART_SR_TXE_Pos                (7U)    /*!< Transmit data register empty       | Bit 7 */
#define USART_SR_LBD_Pos                (8U)    /*!< LIN break detection flag           | Bit 8 */
#define USART_SR_CTS_Pos                (9U)    /*!< CTS flag                           | Bit 9 */


/**
 * @USART_DR
 */
#define USART_DR_DR_Pos                 (0U)    /*!< Data value                         | Bits 8:0 */


/**
 * @USART_BRR
 */
#define USART_BRR_DIV_FRACTION_Pos      (0U)    /*!< Fraction of USARTDIV               | Bits 3:0 */
#define USART_BRR_DIV_MANTISSA_Pos      (4U)    /*!< Mantissa of USARTDIV               | Bits 15:4 */


/**
 * @USART_CR1
 */
#define USART_CR1_SBK_Pos               (0U)    /*!< Send break                                 | Bit 0 */
#define USART_CR1_RWU_Pos               (1U)    /*!< Receiver wake-up                           | Bit 1 */
#define USART_CR1_RE_Pos                (2U)    /*!< Receiver enable                            | Bit 2 */
#define USART_CR1_TE_Pos                (3U)    /*!< Transmitter enable                         | Bit 3 */
#define USART_CR1_IDLEIE_Pos            (4U)    /*!< IDLE interrupt enable                      | Bit 4 */
#define USART_CR1_RXNEIE_Pos            (5U)    /*!< RXNE interrupt enable                      | Bit 5 */
#define USART_CR1_TCIE_Pos              (6U)    /*!< Transmission complete interrupt enable     | Bit 6 */
#define USART_CR1_TXEIE_Pos             (7U)    /*!< TXE interrupt enable                       | Bit 7 */
#define USART_CR1_PEIE_Pos              (8U)    /*!< PE interrupt enable                        | Bit 8 */
#define USART_CR1_PS_Pos                (9U)    /*!< Parity selection                           | Bit 9 */
#define USART_CR1_PCE_Pos               (10U)   /*!< Parity control enable                      | Bit 10 */
#define USART_CR1_WAKE_Pos              (11U)   /*!< Wake-up method                             | Bit 11 */
#define USART_CR1_M_Pos                 (12U)   /*!< Word length                                | Bit 12 */
#define USART_CR1_UE_Pos                (13U)   /*!< USART enable                               | Bit 13 */
#define USART_CR1_OVER8_Pos             (15U)   /*!< Oversampling mode                          | Bit 15 */


/**
 * @USART_CR2
 */
#define USART_CR2_ADD_Pos               (0U)    /*!< Address of the USART node                  | Bits 3:0 */
#define USART_CR2_LBDL_Pos              (5U)    /*!< LIN break detection length                 | Bit 5 */
#define USART_CR2_LBDIE_Pos             (6U)    /*!< LIN break detection interrupt enable       | Bit 6 */
#define USART_CR2_LBCL_Pos              (8U)    /*!< Last bit clock pulse                       | Bit 8 */
#define USART_CR2_CPHA_Pos              (9U)    /*!< Clock phase                                | Bit 9 */
#define USART_CR2_CPOL_Pos              (10U)   /*!< Clock polarity                             | Bit 10 */
#define USART_CR2_CLKEN_Pos             (11U)   /*!< Clock enable                               | Bit 11 */
#define USART_CR2_STOP_Pos              (12U)   /*!< STOP bits                                  | Bits 13:12 */
#define USART_CR2_LINEN_Pos             (14U)   /*!< LIN mode enable                            | Bit 14 */


/**
 * @USART_CR3
 */
#define USART_CR3_EIE_Pos               (0U)    /*!< Error interrupt enable             | Bit 0 */
#define USART_CR3_IREN_Pos              (1U)    /*!< IrDA mode enable                   | Bit 1 */
#define USART_CR3_IRLP_Pos              (2U)    /*!< IrDA low-power                     | Bit 2 */
#define USART_CR3_HDSEL_Pos             (3U)    /*!< Half-duplex selection              | Bit 3 */
#define USART_CR3_NACK_Pos              (4U)    /*!< Smartcard NACK enable              | Bit 4 */
#define USART_CR3_SCEN_Pos              (5U)    /*!< Smartcard mode enable              | Bit 5 */
#define USART_CR3_DMAR_Pos              (6U)    /*!< DMA enable receiver                | Bit 6 */
#define USART_CR3_DMAT_Pos              (7U)    /*!< DMA enable transmitter             | Bit 7 */
#define USART_CR3_RTSE_Pos              (8U)    /*!< RTS enable                         | Bit 8 */
#define USART_CR3_CTSE_Pos              (9U)    /*!< CTS enable                         | Bit 9 */
#define USART_CR3_CTSIE_Pos             (10U)   /*!< CTS interrupt enable               | Bit 10 */
#define USART_CR3_ONEBIT_Pos            (11U)   /*!< One sample bit method enable       | Bit 11 */


/**
 * @USART_GTPR
 */
#define USART_GTPR_PSC_Pos              (0U)    /*!< Prescaler value                | Bits 7:0 */
#define USART_GTPR_GT_Pos               (8U)    /*!< Guard time value               | Bits 15:8 */


/* ===================================================== FLAGS ====================================================== */

/**
 * @USART_FLAG
 */
#define USART_FLAG_PE                   USART_SR_PE_Pos         /*!< Parity error                       | Bit 0 */
#define USART_FLAG_FE                   USART_SR_FE_Pos         /*!< Framing error                      | Bit 1 */
#define USART_FLAG_NF                   USART_SR_NF_Pos         /*!< Noise detected flag                | Bit 2 */
#define USART_FLAG_ORE                  USART_SR_ORE_Pos        /*!< Overrun error                      | Bit 3 */
#define USART_FLAG_IDLE                 USART_SR_IDLE_Pos       /*!< IDLE line detected                 | Bit 4 */
#define USART_FLAG_RXNE                 USART_SR_RXNE_Pos       /*!< Read data register not empty       | Bit 5 */
#define USART_FLAG_TC                   USART_SR_TC_Pos         /*!< Transmission complete              | Bit 6 */
#define USART_FLAG_TXE                  USART_SR_TXE_Pos        /*!< Transmit data register empty       | Bit 7 */
#define USART_FLAG_LBD                  USART_SR_LBD_Pos        /*!< LIN break detection flag           | Bit 8 */
#define USART_FLAG_CTS                  USART_SR_CTS_Pos        /*!< CTS flag                           | Bit 9 */


/* ================================================== DEFINITIONS =================================================== */

/**
 * @USART_MODE
 */
typedef enum
{
    USART_MODE_ONLY_TX = 0U,                /*!< Transmitter enabled only (CR1.TE = 1, CR1.RE = 0) */
    USART_MODE_ONLY_RX,                     /*!< Receiver enabled only (CR1.TE = 0, CR1.RE = 1) */
    USART_MODE_TX_RX                        /*!< Both transmitter and receiver enabled (CR1.TE = 1, CR1.RE = 1) */
} USART_Mode_t;


/**
 * @USART_BAUD_RATE
 */
typedef enum
{
    USART_BAUD_RATE_1200   = 1200U,
    USART_BAUD_RATE_2400   = 2400U,
    USART_BAUD_RATE_9600   = 9600U,
    USART_BAUD_RATE_19200  = 19200U,
    USART_BAUD_RATE_38400  = 38400U,
    USART_BAUD_RATE_57600  = 57600U,
    USART_BAUD_RATE_115200 = 115200U,
    USART_BAUD_RATE_230400 = 230400U,
    USART_BAUD_RATE_460800 = 460800U,
    USART_BAUD_RATE_921600 = 921600U,
    USART_BAUD_RATE_2M     = 2000000U,
    USART_BAUD_RATE_3M     = 3000000U
} USART_BaudRate_t;


/**
 * @USART_NUM_STOPBIT
 */
typedef enum
{
    USART_NUM_STOPBIT_1 = 0U,               /*!< 1 Stop bit */
    USART_NUM_STOPBIT_0_5,                  /*!< 0.5 Stop bit (not available on UART4 & UART5) */
    USART_NUM_STOPBIT_2,                    /*!< 2 Stop bits */
    USART_NUM_STOPBIT_1_5                   /*!< 1.5 Stop bits (not available on UART4 & UART5) */
} USART_NumStopBit_t;


/**
 * @USART_WORD_LEN
 */
typedef enum
{
    USART_WORD_LEN_8BITS = 0U,              /*!< 1 Start bit, 8 Data bits, n Stop bits */
    USART_WORD_LEN_9BITS                    /*!< 1 Start bit, 9 Data bits, n Stop bits */
} USART_WordLength_t;


/**
 * @USART_PARITY
 */
typedef enum
{
    USART_PARITY_DISABLE = 0U,              /*!< Parity control disabled */
    USART_PARITY_ENABLE_EVEN,               /*!< Even parity enabled (MSB replaced by hardware parity bit) */
    USART_PARITY_ENABLE_ODD                 /*!< Odd parity enabled (MSB replaced by hardware parity bit) */
} USART_ParityControl_t;


/**
 * @USART_OVERSAMPLING
 */
typedef enum
{
    USART_OVERSAMPLING_16 = 0U,             /*!< Oversampling by 16 (CR1.OVER8 = 0) */
    USART_OVERSAMPLING_8                    /*!< Oversampling by 8  (CR1.OVER8 = 1) */
} USART_OverSampling_t;


/**
 * @USART_HW_FLOW
 */
typedef enum
{
    USART_HW_FLOW_NONE = 0U,                /*!< Hardware flow control disabled */
    USART_HW_FLOW_CTS,                      /*!< CTS mode enabled (not available on UART4 & UART5) */
    USART_HW_FLOW_RTS,                      /*!< RTS mode enabled (not available on UART4 & UART5) */
    USART_HW_FLOW_CTS_RTS                   /*!< Both CTS and RTS enabled (not available on UART4 & UART5) */
} USART_HWFlowControl_t;


/**
 * @USART_FUNCTION_STATUS
 */
typedef enum
{
    USART_FUNC_STATUS_OK = 0U,              /*!< Operation completed successfully */
    USART_FUNC_STATUS_BUSY,                 /*!< Peripheral TX/RX channel is currently busy */
    USART_FUNC_STATUS_ERROR,                /*!< Invalid peripheral pointer or peripheral/direction disabled */
    USART_FUNC_STATUS_INVALID_PARAMETER,    /*!< NULL pointer or out-of-range/unsupported parameter */
    USART_FUNC_STATUS_HANDLE,               /*!< Interrupt event was matched and handled */
    USART_FUNC_STATUS_NOT_HANDLE            /*!< No active interrupt event was handled */
} USART_FunctionStatus_t;


/**
 * @USART_APP_STATE
 */
typedef enum
{
    USART_APP_STATE_TX_READY = 0U,          /*!< Transmitter is idle and ready for a new transfer */
    USART_APP_STATE_RX_READY,               /*!< Receiver is idle and ready for a new transfer */
    USART_APP_STATE_TX_BUSY,                /*!< Interrupt-driven transmission in progress */
    USART_APP_STATE_RX_BUSY,                /*!< Interrupt-driven reception in progress */
    USART_APP_STATE_TX_COMPLETE,            /*!< Interrupt-driven transmission completed callback event */
    USART_APP_STATE_RX_COMPLETE,            /*!< Interrupt-driven reception completed callback event */
    USART_APP_STATE_TC,                     /*!< Standalone transmission complete (TC) interrupt event */
    USART_APP_STATE_CTS,                    /*!< CTS input status toggle interrupt event (USART1..3, USART6) */
    USART_APP_STATE_IDLE,                   /*!< IDLE line detected interrupt event */
    USART_APP_STATE_ORE,                    /*!< Overrun error interrupt event */
    USART_APP_STATE_PE,                     /*!< Parity error interrupt event */
    USART_APP_STATE_LBD,                    /*!< LIN break detection interrupt event */
    USART_APP_STATE_NF,                     /*!< Noise detected error interrupt event */
    USART_APP_STATE_FE                      /*!< Framing error interrupt event */
} USART_AppState_t;


/**
 * @USART_IRQ_EVENT
 */
typedef enum
{
    USART_IRQ_EVENT_NONE = 0U,              /*!< No pending enabled USART interrupt event */
    USART_IRQ_EVENT_TXE  = 1U,              /*!< Transmit data register empty interrupt event */
    USART_IRQ_EVENT_CTS  = 2U,              /*!< CTS status change interrupt event (USART1..3, USART6) */
    USART_IRQ_EVENT_TC   = 4U,              /*!< Transmission complete interrupt event */
    USART_IRQ_EVENT_RXNE = 8U,              /*!< Read data register not empty interrupt event */
    USART_IRQ_EVENT_ORE  = 16U,             /*!< Overrun error interrupt event */
    USART_IRQ_EVENT_IDLE = 32U,             /*!< IDLE line detected interrupt event */
    USART_IRQ_EVENT_PE   = 64U,             /*!< Parity error interrupt event */
    USART_IRQ_EVENT_LBD  = 128U,            /*!< LIN break detection interrupt event */
    USART_IRQ_EVENT_NF   = 256U,            /*!< Noise detected error interrupt event */
    USART_IRQ_EVENT_FE   = 512U             /*!< Framing error interrupt event */
} USART_IRQEvent_t;


/* =================================================== STRUCTURES =================================================== */

/**
 * @brief USART configuration structure
 *
 * @details This structure holds configuration parameters for a USART/UART peripheral
 *          including transfer direction mode, baud rate, stop bits, word length,
 *          parity control, oversampling mode, and hardware flow control.
 */
typedef struct
{
    USART_Mode_t USART_Mode;                        /*!< USART/UART mode            | Possible value: @USART_MODE */
    USART_BaudRate_t USART_BaudRate;                /*!< Baud rate                  | Possible value: @USART_BAUD_RATE */

    USART_NumStopBit_t USART_NumStopBit;            /*!< Number of Stop bit         | Possible value: @USART_NUM_STOPBIT */
    USART_WordLength_t USART_WordLength;            /*!< Word length                | Possible value: @USART_WORD_LEN */

    USART_ParityControl_t USART_ParityControl;      /*!< Parity control             | Possible value: @USART_PARITY */
    USART_OverSampling_t USART_OverSampling;        /*!< Oversampling               | Possible value: @USART_OVERSAMPLING */

    USART_HWFlowControl_t USART_HWFlowControl;      /*!< Hardware flow control      | Possible value: @USART_HW_FLOW */
} USART_Config_t;


/**
 * @brief USART handle structure
 *
 * @details Bundles the target USART/UART register base pointer, peripheral
 *          configuration parameters, and runtime state/buffers used for
 *          non-blocking (interrupt-driven) TX and RX transfers.
 */
typedef struct
{
    USART_RegDef_t *pUSARTx;            /*!< Pointer to USART/UART peripheral (USART1..USART6, UART4, UART5) */
    USART_Config_t USART_Config;        /*!< USART/UART configuration settings */

    __IO USART_AppState_t TxState;      /*!< Current interrupt TX state | @USART_APP_STATE */
    __IO uint8_t *pTxBuffer;            /*!< Pointer to active application TX byte buffer */
    __IO uint32_t TxLen;                /*!< Remaining number of bytes to transmit in IT mode */

    __IO USART_AppState_t RxState;      /*!< Current interrupt RX state | @USART_APP_STATE */
    __IO uint8_t *pRxBuffer;            /*!< Pointer to active application RX byte buffer */
    __IO uint32_t RxLen;                /*!< Remaining number of bytes to receive in IT mode */
} USART_Handle_t;


/* ====================================================== APIs ====================================================== */

/**
 * @brief Enable or disable the peripheral clock for a USART/UART instance
 *
 * @param pUSARTx  Pointer to USART/UART peripheral (USART1, USART2, USART3, UART4, UART5, USART6)
 * @param EN_or_DI ENABLE or DISABLE macro
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Clock operation succeeded
 *         - USART_FUNC_STATUS_ERROR             : Unknown peripheral pointer
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : Invalid EN_or_DI value
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 7.3.13 RCC APB1 peripheral clock enable register (RCC_APB1ENR)
 *                              Section 7.3.14 RCC APB2 peripheral clock enable register (RCC_APB2ENR)
 */
USART_FunctionStatus_t USART_PeripheralClockControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI);


/**
 * @brief Enable or disable the USART/UART peripheral (CR1.UE bit)
 *
 * @param pUSARTx  Pointer to USART/UART peripheral
 * @param EN_or_DI ENABLE or DISABLE macro
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Enable/Disable succeeded
 *         - USART_FUNC_STATUS_ERROR             : Invalid peripheral pointer
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : Invalid EN_or_DI value
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.6.4 Control register 1 (USART_CR1)
 */
USART_FunctionStatus_t USART_PeripheralControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI);


/**
 * @brief Initialize and configure a USART/UART peripheral
 *
 * @param pUSART_Handle Pointer to USART handle structure
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Initialization completed successfully
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : Invalid handle, peripheral, or unsupported parameter
 *
 * @note Configures CR1, CR2, CR3, and BRR while leaving UE = 0, and resets
 *       interrupt transfer states (TxState = USART_APP_STATE_TX_READY,
 *       RxState = USART_APP_STATE_RX_READY).
 *       Call USART_PeripheralControl(pUSARTx, ENABLE) afterwards to activate the peripheral.
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.3 USART functional description
 *                              Section 30.6 USART registers
 */
USART_FunctionStatus_t USART_Init(USART_Handle_t *pUSART_Handle);


/**
 * @brief Reset a USART/UART peripheral to its default register state via RCC
 *
 * @param pUSARTx Pointer to USART/UART peripheral
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK    : Reset succeeded
 *         - USART_FUNC_STATUS_ERROR : Invalid peripheral pointer
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 7.3.8 RCC APB1 peripheral reset register (RCC_APB1RSTR)
 *                              Section 7.3.9 RCC APB2 peripheral reset register (RCC_APB2RSTR)
 */
USART_FunctionStatus_t USART_DeInit(USART_RegDef_t *pUSARTx);


/**
 * @brief Read a status flag from USART_SR
 *
 * @param pUSARTx  Pointer to USART/UART peripheral
 * @param FlagName Flag bit position macro | @USART_FLAG
 *
 * @return uint8_t SET (1) or CLEAR (0) (returns CLEAR if pUSARTx or FlagName is invalid)
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.6.1 Status register (USART_SR)
 */
uint8_t USART_GetFlagStatus(USART_RegDef_t *pUSARTx, uint8_t FlagName);


/**
 * @brief Clear a software-clearable (rc_w0) status flag in USART_SR
 *
 * @param pUSARTx  Pointer to USART/UART peripheral (USART1..USART6, UART4, UART5)
 * @param FlagName Flag bit position macro | @USART_FLAG (USART_FLAG_RXNE, USART_FLAG_TC,
 *                 USART_FLAG_LBD, or USART_FLAG_CTS on USART1/2/3/6)
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Flag cleared successfully
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : Invalid peripheral pointer, unsupported CTS on UART4/5,
 *                                                 or flag cannot be cleared by writing 0 to USART_SR
 *
 * @details Clears the target rc_w0 bit by writing 0 to that bit position and 1s to the
 *          remaining valid status bits (USART_SR_USART_MASK [9:0] on USART1/2/3/6, or
 *          USART_SR_UART_MASK [8:0] on UART4/5 to keep reserved bit 9 at 0), avoiding
 *          read-modify-write race conditions that could clear concurrent rc_w0 flags.
 *
 * @note Hardware read-only flags cannot be cleared via this function:
 *       - PE, FE, NF, ORE, IDLE : Cleared by reading USART_SR followed by reading USART_DR
 *       - TXE                   : Cleared only by writing to USART_DR
 *       - CTS                   : Not available on UART4 and UART5
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.6.1 Status register (USART_SR)
 */
USART_FunctionStatus_t USART_ClearFlag(USART_RegDef_t *pUSARTx, uint8_t FlagName);


/**
 * @brief Transmit data over USART/UART in blocking (polling) mode
 *
 * @param pUSART_Handle Pointer to USART handle structure
 * @param pTxBuffer     Pointer to transmit buffer
 * @param DataLength    Total number of bytes to transmit (must be even in 9-bit no-parity mode)
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Transmission completed (TC = 1)
 *         - USART_FUNC_STATUS_BUSY              : Ongoing interrupt transmission in progress
 *         - USART_FUNC_STATUS_ERROR             : Peripheral disabled (UE = 0) or transmitter disabled (TE = 0)
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : NULL pointer, zero length, TX disabled in USART_Mode,
 *                                                 invalid frame config, or odd byte length in 9-bit no-parity mode
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.6.1 Status register (USART_SR)
 *                              Section 30.6.2 Data register (USART_DR)
 */
USART_FunctionStatus_t USART_SendData(USART_Handle_t *pUSART_Handle, uint8_t *pTxBuffer, uint32_t DataLength);


/**
 * @brief Receive data over USART/UART in blocking (polling) mode
 *
 * @param pUSART_Handle Pointer to USART handle structure
 * @param pRxBuffer     Pointer to receive buffer
 * @param DataLength    Total number of bytes to receive (must be even in 9-bit no-parity mode)
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Reception completed
 *         - USART_FUNC_STATUS_BUSY              : Ongoing interrupt reception in progress
 *         - USART_FUNC_STATUS_ERROR             : Peripheral disabled (UE = 0) or receiver disabled (RE = 0)
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : NULL pointer, zero length, RX disabled in USART_Mode,
 *                                                 invalid frame config, or odd byte length in 9-bit no-parity mode
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.6.1 Status register (USART_SR)
 *                              Section 30.6.2 Data register (USART_DR)
 */
USART_FunctionStatus_t USART_ReceiveData(USART_Handle_t *pUSART_Handle, uint8_t *pRxBuffer, uint32_t DataLength);


/**
 * @brief Initiate non-blocking (interrupt-driven) data transmission over USART/UART
 *
 * @param pUSART_Handle Pointer to USART handle structure
 * @param pTxBuffer     Pointer to application transmit buffer (must remain valid until TX completes)
 * @param DataLength    Total number of bytes to transmit (must be > 0, and even in 9-bit no-parity mode)
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Interrupt transmission started (TXEIE enabled)
 *         - USART_FUNC_STATUS_BUSY              : Transmitter is already busy (TxState != USART_APP_STATE_TX_READY)
 *         - USART_FUNC_STATUS_ERROR             : Peripheral disabled (UE = 0) or transmitter disabled (TE = 0)
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : NULL pointer, zero length, invalid peripheral/config,
 *                                                 TX not enabled in USART_Mode, or odd length in 9-bit no-parity mode
 *
 * @details Atomically stores pTxBuffer and DataLength in the handle, transitions TxState to
 *          USART_APP_STATE_TX_BUSY, clears any stale CR1.TCIE bit, and enables CR1.TXEIE.
 *          Once all frames are written to DR by the ISR, TXEIE is disabled and TCIE is
 *          enabled; when TC fires, TxState returns to USART_APP_STATE_TX_READY and
 *          USART_AppEventCallBack(..., USART_APP_STATE_TX_COMPLETE) is invoked.
 *
 * @note Ensure USART_Init() has been called, the peripheral is enabled (UE = 1), and
 *       the corresponding USART/UART IRQ line is enabled in NVIC.
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.3.2 Transmitter
 *                              Section 30.6.4 Control register 1 (USART_CR1)
 */
USART_FunctionStatus_t USART_SendDataIT(USART_Handle_t *pUSART_Handle, uint8_t *pTxBuffer, uint32_t DataLength);


/**
 * @brief Initiate non-blocking (interrupt-driven) data reception over USART/UART
 *
 * @param pUSART_Handle Pointer to USART handle structure
 * @param pRxBuffer     Pointer to application receive buffer (must remain valid until RX completes)
 * @param DataLength    Total number of bytes to receive (must be > 0, and even in 9-bit no-parity mode)
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Interrupt reception started (RXNEIE enabled)
 *         - USART_FUNC_STATUS_BUSY              : Receiver is already busy (RxState != USART_APP_STATE_RX_READY)
 *         - USART_FUNC_STATUS_ERROR             : Peripheral disabled (UE = 0) or receiver disabled (RE = 0)
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : NULL pointer, zero length, invalid peripheral/config,
 *                                                 RX not enabled in USART_Mode, or odd length in 9-bit no-parity mode
 *
 * @details Atomically stores pRxBuffer and DataLength in the handle, transitions RxState to
 *          USART_APP_STATE_RX_BUSY, and enables the RXNE interrupt (CR1.RXNEIE).
 *          Incoming frames are read from DR inside the ISR until RxLen reaches 0,
 *          at which point RXNEIE is disabled, RxState returns to USART_APP_STATE_RX_READY,
 *          and USART_AppEventCallBack(..., USART_APP_STATE_RX_COMPLETE) is invoked.
 *
 * @note Ensure USART_Init() has been called, the peripheral is enabled (UE = 1), and
 *       the corresponding USART/UART IRQ line is enabled in NVIC.
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.3.3 Receiver
 *                              Section 30.6.4 Control register 1 (USART_CR1)
 */
USART_FunctionStatus_t USART_ReceiveDataIT(USART_Handle_t *pUSART_Handle, uint8_t *pRxBuffer, uint32_t DataLength);


/**
 * @brief Close an ongoing interrupt-driven USART/UART transmission
 *
 * @param pUSART_Handle Pointer to USART handle structure
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : TX transfer closed and TXEIE/TCIE disabled
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : NULL handle or invalid USART/UART peripheral pointer
 *
 * @details Atomically disables CR1.TXEIE and CR1.TCIE and resets pTxBuffer, TxLen,
 *          and TxState back to USART_APP_STATE_TX_READY.
 *
 * @note Called internally upon TX completion/error or by the application to abort an active TX IT transfer.
 */
USART_FunctionStatus_t USART_CloseTx(USART_Handle_t *pUSART_Handle);


/**
 * @brief Close an ongoing interrupt-driven USART/UART reception
 *
 * @param pUSART_Handle Pointer to USART handle structure
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : RX transfer closed and RXNEIE disabled
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : NULL handle or invalid USART/UART peripheral pointer
 *
 * @details Atomically disables CR1.RXNEIE and resets pRxBuffer, RxLen,
 *          and RxState back to USART_APP_STATE_RX_READY.
 *
 * @note Called internally upon RX completion/error or by the application to abort an active RX IT transfer.
 */
USART_FunctionStatus_t USART_CloseRx(USART_Handle_t *pUSART_Handle);


/**
 * @brief Top-level USART/UART interrupt service dispatcher
 *
 * @param pUSART_Handle Pointer to USART handle structure
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_HANDLE            : One or more active USART interrupt events were handled
 *         - USART_FUNC_STATUS_NOT_HANDLE        : No enabled/matching interrupt event required handling
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : NULL handle, invalid peripheral, or corrupted transfer state
 *
 * @details Snapshots SR, CR1, CR2, and CR3 once and dispatches enabled interrupt sources:
 *          - Control/line flags : CTS/CTSIE (USART1..3, USART6), LBD/LBDIE
 *          - Receiver errors    : PE/PEIE (once RXNE = 1), FE/EIE, NF/EIE, ORE/(RXNEIE | EIE)
 *          - Receiver data/idle : RXNE/RXNEIE, IDLE/IDLEIE
 *          - Transmitter events : TC/TCIE, TXE/TXEIE
 *
 *          Hardware SR->DR clear sequences are coalesced so multi-error frames never double-read
 *          USART_DR or push corrupted data into pRxBuffer, while valid RXNE frames arriving
 *          alongside IDLE are captured before IDLE is serviced.
 *
 * @note Call this function from the application's USARTx_IRQHandler / UARTx_IRQHandler ISR.
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.4 USART interrupts
 *                              Section 30.6.1 Status register (USART_SR)
 */
USART_FunctionStatus_t USART_IRQHandling(USART_Handle_t *pUSART_Handle);


/**
 * @brief Application event callback invoked by the USART driver
 *
 * @param pUSART_Handle Pointer to USART handle structure
 * @param AppState      Event identifier | @USART_APP_STATE
 *
 * @note Defined as __weak in usart-driver.c so the application can override it.
 */
void USART_AppEventCallBack(USART_Handle_t *pUSART_Handle, USART_AppState_t AppState);


#endif /* INC_USART_DRIVER_H_ */