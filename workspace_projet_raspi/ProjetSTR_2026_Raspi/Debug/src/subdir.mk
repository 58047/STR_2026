################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../src/ProjetSTR_2026_Raspi.cpp \
../src/rtUtil.cpp 

CPP_DEPS += \
./src/ProjetSTR_2026_Raspi.d \
./src/rtUtil.d 

OBJS += \
./src/ProjetSTR_2026_Raspi.o \
./src/rtUtil.o 


# Each subdirectory must supply rules for building sources it contributes
src/%.o: ../src/%.cpp src/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: Cross G++ Compiler'
	arm-unknown-linux-gnueabihf-g++ -std=c++17 -I"/home/isib/eclipse-workspace/STR_2026/workspace_projet_raspi/ProjetSTR_2026_Raspi/include" -O0 -g3 -Wall -c -fmessage-length=0 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


clean: clean-src

clean-src:
	-$(RM) ./src/ProjetSTR_2026_Raspi.d ./src/ProjetSTR_2026_Raspi.o ./src/rtUtil.d ./src/rtUtil.o

.PHONY: clean-src

