# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Source/Feat/feat_led.c \
../Source/Feat/feat_nvm.c \
../Source/Feat/feat_wdt.c \
../Source/Feat/feat_rtc.c \
../Source/Feat/feat_uart.c \
../Source/Feat/feat_gauge_display.c \
../Source/Feat/feat_logger.c \
../Source/Feat/feat_pushbutton.c

OBJS += \
./Feat/feat_nvm.o \
./Feat/feat_led.o \
./Feat/feat_wdt.o \
./Feat/feat_rtc.o \
./Feat/feat_uart.o \
./Feat/feat_gauge_display.o \
./Feat/feat_logger.o \
./Feat/feat_pushbutton.o

C_DEPS += \
.Feat/feat_nvm.d \
.Feat/feat_led.d \
.Feat/feat_wdt.d \
.Feat/feat_rtc.d \
.Feat/feat_uart.d \
.Feat/feat_feat_gauge_display.d \
.Feat/feat_feat_logger.d \
.Feat/feat_feat_pushbutton.d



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

