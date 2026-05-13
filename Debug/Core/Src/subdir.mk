################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/ad5260.c \
../Core/Src/ad7992.c \
../Core/Src/app_task.c \
../Core/Src/debug_log.c \
../Core/Src/dwt_delay.c \
../Core/Src/eeprom_emulator.c \
../Core/Src/internal_adc.c \
../Core/Src/kdcs_protocol.c \
../Core/Src/main.c \
../Core/Src/nct75.c \
../Core/Src/rf_power.c \
../Core/Src/stm32f4xx_hal_msp.c \
../Core/Src/stm32f4xx_it.c \
../Core/Src/syscalls.c \
../Core/Src/sysmem.c \
../Core/Src/system_stm32f4xx.c 

OBJS += \
./Core/Src/ad5260.o \
./Core/Src/ad7992.o \
./Core/Src/app_task.o \
./Core/Src/debug_log.o \
./Core/Src/dwt_delay.o \
./Core/Src/eeprom_emulator.o \
./Core/Src/internal_adc.o \
./Core/Src/kdcs_protocol.o \
./Core/Src/main.o \
./Core/Src/nct75.o \
./Core/Src/rf_power.o \
./Core/Src/stm32f4xx_hal_msp.o \
./Core/Src/stm32f4xx_it.o \
./Core/Src/syscalls.o \
./Core/Src/sysmem.o \
./Core/Src/system_stm32f4xx.o 

C_DEPS += \
./Core/Src/ad5260.d \
./Core/Src/ad7992.d \
./Core/Src/app_task.d \
./Core/Src/debug_log.d \
./Core/Src/dwt_delay.d \
./Core/Src/eeprom_emulator.d \
./Core/Src/internal_adc.d \
./Core/Src/kdcs_protocol.d \
./Core/Src/main.d \
./Core/Src/nct75.d \
./Core/Src/rf_power.d \
./Core/Src/stm32f4xx_hal_msp.d \
./Core/Src/stm32f4xx_it.d \
./Core/Src/syscalls.d \
./Core/Src/sysmem.d \
./Core/Src/system_stm32f4xx.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/%.o Core/Src/%.su Core/Src/%.cyclo: ../Core/Src/%.c Core/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F411xE -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src

clean-Core-2f-Src:
	-$(RM) ./Core/Src/ad5260.cyclo ./Core/Src/ad5260.d ./Core/Src/ad5260.o ./Core/Src/ad5260.su ./Core/Src/ad7992.cyclo ./Core/Src/ad7992.d ./Core/Src/ad7992.o ./Core/Src/ad7992.su ./Core/Src/app_task.cyclo ./Core/Src/app_task.d ./Core/Src/app_task.o ./Core/Src/app_task.su ./Core/Src/debug_log.cyclo ./Core/Src/debug_log.d ./Core/Src/debug_log.o ./Core/Src/debug_log.su ./Core/Src/dwt_delay.cyclo ./Core/Src/dwt_delay.d ./Core/Src/dwt_delay.o ./Core/Src/dwt_delay.su ./Core/Src/eeprom_emulator.cyclo ./Core/Src/eeprom_emulator.d ./Core/Src/eeprom_emulator.o ./Core/Src/eeprom_emulator.su ./Core/Src/internal_adc.cyclo ./Core/Src/internal_adc.d ./Core/Src/internal_adc.o ./Core/Src/internal_adc.su ./Core/Src/kdcs_protocol.cyclo ./Core/Src/kdcs_protocol.d ./Core/Src/kdcs_protocol.o ./Core/Src/kdcs_protocol.su ./Core/Src/main.cyclo ./Core/Src/main.d ./Core/Src/main.o ./Core/Src/main.su ./Core/Src/nct75.cyclo ./Core/Src/nct75.d ./Core/Src/nct75.o ./Core/Src/nct75.su ./Core/Src/rf_power.cyclo ./Core/Src/rf_power.d ./Core/Src/rf_power.o ./Core/Src/rf_power.su ./Core/Src/stm32f4xx_hal_msp.cyclo ./Core/Src/stm32f4xx_hal_msp.d ./Core/Src/stm32f4xx_hal_msp.o ./Core/Src/stm32f4xx_hal_msp.su ./Core/Src/stm32f4xx_it.cyclo ./Core/Src/stm32f4xx_it.d ./Core/Src/stm32f4xx_it.o ./Core/Src/stm32f4xx_it.su ./Core/Src/syscalls.cyclo ./Core/Src/syscalls.d ./Core/Src/syscalls.o ./Core/Src/syscalls.su ./Core/Src/sysmem.cyclo ./Core/Src/sysmem.d ./Core/Src/sysmem.o ./Core/Src/sysmem.su ./Core/Src/system_stm32f4xx.cyclo ./Core/Src/system_stm32f4xx.d ./Core/Src/system_stm32f4xx.o ./Core/Src/system_stm32f4xx.su

.PHONY: clean-Core-2f-Src

