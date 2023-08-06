# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Source/App/main.c \
../Source/App/app_scheduler.c \
../Source/App/app_mode.c

OBJS += \
./App/main.o \
./App/app_scheduler.o \
./App/app_mode.o

C_DEPS += \
./App/main.d \
./App/app_scheduler.d \
./App/app_mode.d


# Each subdirectory must supply rules for building sources it contributes
App/%.o: ../Source/App/%.c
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

