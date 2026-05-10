GD32C231F8P6TR Keil MDK-ARM Project
=====================================

Chip:    GD32C231F8P6TR (64KB Flash / 8KB SRAM / Cortex-M23)
Clock:   Internal IRC48M @ 48MHz
Compiler:ARMCLANG V6 (ARM Compiler 6)

Pin Assignment:
  PA0  - HALL Input
  PA6  - ADC Battery Monitor (ADC0_IN6)
  PA4  - Motor PWM (TIMER13_CH0 / AF4)
  PA7  - Ultrasonic Complementary PWM (TIMER0_CH0_ON / AF1)
  PA8  - Ultrasonic Main PWM (TIMER0_CH0 / AF1)
  PA2  - AW20036 Enable (GPIO Output)
  PA11 - I2C0_SCL (AF1)
  PA12 - I2C0_SDA (AF1)
  PB6  - SC7061 External Interrupt Wakeup (EXTI6)

Note: GD32C231 does not have TIMER14, so TIMER13_CH0 is used for PA4 Motor PWM.

Required Keil Packs:
  1. GigaDevice.GD32C2x1_DFP.2.1.0 (or newer)
  2. ARM::CMSIS (5.8.0 or newer)

To Build: Open Project/Project.uvprojx in Keil MDK-ARM, press F7.
