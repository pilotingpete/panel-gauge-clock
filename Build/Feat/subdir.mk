# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Source/Feat/feat_gpio.c \
../Source/Feat/feat_wdt.c

OBJS += \
./Feat/feat_gpio.o \
./Feat/feat_wdt.o

C_DEPS += \
.Feat/feat_gpio.d \
.Feat/feat_wdt.d


# Each subdirectory must supply rules for building sources it contributes
Feat/%.o: ../Source/Feat/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: ARM-GCC C Compiler'
	"$(TOOLCHAIN_ROOT)/bin/arm-none-eabi-gcc" \
	-MMD -MT "$@" -DXMC1302_T038x0032 \
	$(INCLUDE_PATHS) \
	-O0 -ffunction-sections -fdata-sections -Wall -std=gnu99 -Wa,-adhlns="$@.lst" \
	-pipe -c -fmessage-length=0 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.d) $@" \
	-mcpu=cortex-m0 -mthumb -g -gdwarf-2 -o "$@" "$<" 
	@echo 'Finished building: $<'
	@echo;

