/*
 * Copyright (c) 2023 Realtek, SIBG-SD7
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_SOC_REALTEK_RTS5918B_REG_GPIO_H
#define ZEPHYR_SOC_REALTEK_RTS5918B_REG_GPIO_H

/*
 * @brief GPIO Controller (GPIO)
 */

// typedef struct {
// 	volatile uint32_t GCR[132];
// } GPIO_Type;

typedef struct {                                /*!< (@ 0x40230000) GPIO Structure                                             */
  
  union {
    volatile uint32_t GCR[160];                    /*!< (@ 0x00000000) CONTROL REGISTER                                           */
    
    struct {
      volatile uint32_t DIR        : 1;            /*!< [0..0] Direction                                                          */
      volatile uint32_t INDETEN    : 1;            /*!< [1..1] Input Detection Enable                                             */
      volatile uint32_t INVOLMD    : 1;            /*!< [2..2] Input Voltage Mode                                                 */
      volatile  uint32_t PINSTS     : 1;            /*!< [3..3] Status of GPIO Pin                                                 */
            uint32_t            : 4;
      volatile uint32_t MFCTRL     : 3;            /*!< [10..8] Multiple Function Control                                         */
      volatile uint32_t OUTDRV     : 1;            /*!< [11..11] Driving Current Selection                                        */
      volatile uint32_t SLEWRATE   : 1;            /*!< [12..12] Slew Rate Selection                                              */
      volatile uint32_t PULLDWEN   : 1;            /*!< [13..13] Internal Pull-Down Resistor Enable                               */
      volatile uint32_t PULLUPEN   : 1;            /*!< [14..14] Internal Pull-Up Resistor Enable                                 */
      volatile uint32_t SCHEN      : 1;            /*!< [15..15] Schmitter-Trigger Enable                                         */
      volatile uint32_t OUTMD      : 1;            /*!< [16..16] Output Mode Selection                                            */
      volatile uint32_t OUTCTRL    : 1;            /*!< [17..17] Output Control                                                   */
            uint32_t            : 6;
      volatile uint32_t INTCTRL    : 3;            /*!< [26..24] Type of GPIO Interrupt                                           */
            uint32_t            : 1;
      volatile uint32_t INTEN      : 1;            /*!< [28..28] Interrupt Enable                                                 */
            uint32_t            : 2;
      volatile uint32_t INTSTS     : 1;            /*!< [31..31] Interrupt Status                                                 */
    } GCR_b[160];
  } ;
} GPIO_Type;                                    /*!< Size = 640 (0x280)        

/* GCR */
#define GPIO_GCR_DIR_Pos      (0UL)
#define GPIO_GCR_DIR_Msk      BIT(GPIO_GCR_DIR_Pos)
#define GPIO_GCR_INDETEN_Pos  (1UL)
#define GPIO_GCR_INDETEN_Msk  BIT(GPIO_GCR_INDETEN_Pos)
#define GPIO_GCR_INVOLMD_Pos  (2UL)
#define GPIO_GCR_INVOLMD_Msk  BIT(GPIO_GCR_INVOLMD_Pos)
#define GPIO_GCR_PINSTS_Pos   (3UL)
#define GPIO_GCR_PINSTS_Msk   BIT(GPIO_GCR_PINSTS_Pos)
#define GPIO_GCR_MFCTRL_Pos   (8UL)
#define GPIO_GCR_MFCTRL_Msk   GENMASK(10, 8)
#define GPIO_GCR_OUTDRV_Pos   (11UL)
#define GPIO_GCR_OUTDRV_Msk   BIT(GPIO_GCR_OUTDRV_Pos)
#define GPIO_GCR_SLEWRATE_Pos (12UL)
#define GPIO_GCR_SLEWRATE_Msk BIT(GPIO_GCR_SLEWRATE_Pos)
#define GPIO_GCR_PULLDWEN_Pos (13UL)
#define GPIO_GCR_PULLDWEN_Msk BIT(GPIO_GCR_PULLDWEN_Pos)
#define GPIO_GCR_PULLUPEN_Pos (14UL)
#define GPIO_GCR_PULLUPEN_Msk BIT(GPIO_GCR_PULLUPEN_Pos)
#define GPIO_GCR_SCHEN_Pos    (15UL)
#define GPIO_GCR_SCHEN_Msk    BIT(GPIO_GCR_SCHEN_Pos)
#define GPIO_GCR_OUTMD_Pos    (16UL)
#define GPIO_GCR_OUTMD_Msk    BIT(GPIO_GCR_OUTMD_Pos)
#define GPIO_GCR_OUTCTRL_Pos  (17UL)
#define GPIO_GCR_OUTCTRL_Msk  BIT(GPIO_GCR_OUTCTRL_Pos)
#define GPIO_GCR_INTCTRL_Pos  (24UL)
#define GPIO_GCR_INTCTRL_Msk  GENMASK(26, 24)
#define GPIO_GCR_INTEN_Pos    (28UL)
#define GPIO_GCR_INTEN_Msk    BIT(GPIO_GCR_INTEN_Pos)
#define GPIO_GCR_INTSTS_Pos   (31UL)
#define GPIO_GCR_INTSTS_Msk   BIT(GPIO_GCR_INTSTS_Pos)

#define GPIO_GCR_INTCTRL_TRIG_EDGE_HIGH  (0U << GPIO_GCR_INTCTRL_Pos)
#define GPIO_GCR_INTCTRL_TRIG_EDGE_LOW   (1U << GPIO_GCR_INTCTRL_Pos)
#define GPIO_GCR_INTCTRL_TRIG_EDGE_BOTH  (2U << GPIO_GCR_INTCTRL_Pos)
#define GPIO_GCR_INTCTRL_TRIG_LEVEL_LOW  (3U << GPIO_GCR_INTCTRL_Pos)
#define GPIO_GCR_INTCTRL_TRIG_LEVEL_HIGH (4U << GPIO_GCR_INTCTRL_Pos)

#endif /* ZEPHYR_SOC_REALTEK_RTS5918B_REG_GPIO_H */
