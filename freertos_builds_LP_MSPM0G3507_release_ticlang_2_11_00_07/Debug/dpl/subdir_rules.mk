################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Each subdirectory must supply rules for building sources it contributes
dpl/AppHooks_freertos.o: /home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/dpl/AppHooks_freertos.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: Arm Compiler'
	"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -I"/home/rathinavel/workspace_ccstheia/freertos_builds_LP_MSPM0G3507_release_ticlang_2_11_00_07" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/portable/TI_ARM_CLANG/ARM_CM0" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/ti/posix/ticlang" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source" -I"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/include" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"dpl/$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

dpl/ClockP_freertos.o: /home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/dpl/ClockP_freertos.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: Arm Compiler'
	"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -I"/home/rathinavel/workspace_ccstheia/freertos_builds_LP_MSPM0G3507_release_ticlang_2_11_00_07" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/portable/TI_ARM_CLANG/ARM_CM0" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/ti/posix/ticlang" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source" -I"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/include" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"dpl/$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

dpl/DebugP_freertos.o: /home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/dpl/DebugP_freertos.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: Arm Compiler'
	"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -I"/home/rathinavel/workspace_ccstheia/freertos_builds_LP_MSPM0G3507_release_ticlang_2_11_00_07" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/portable/TI_ARM_CLANG/ARM_CM0" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/ti/posix/ticlang" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source" -I"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/include" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"dpl/$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

dpl/HwiPMSPM0_freertos.o: /home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/dpl/HwiPMSPM0_freertos.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: Arm Compiler'
	"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -I"/home/rathinavel/workspace_ccstheia/freertos_builds_LP_MSPM0G3507_release_ticlang_2_11_00_07" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/portable/TI_ARM_CLANG/ARM_CM0" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/ti/posix/ticlang" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source" -I"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/include" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"dpl/$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

dpl/MutexP_freertos.o: /home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/dpl/MutexP_freertos.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: Arm Compiler'
	"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -I"/home/rathinavel/workspace_ccstheia/freertos_builds_LP_MSPM0G3507_release_ticlang_2_11_00_07" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/portable/TI_ARM_CLANG/ARM_CM0" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/ti/posix/ticlang" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source" -I"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/include" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"dpl/$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

dpl/SemaphoreP_freertos.o: /home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/dpl/SemaphoreP_freertos.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: Arm Compiler'
	"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -I"/home/rathinavel/workspace_ccstheia/freertos_builds_LP_MSPM0G3507_release_ticlang_2_11_00_07" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/portable/TI_ARM_CLANG/ARM_CM0" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/ti/posix/ticlang" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source" -I"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/include" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"dpl/$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

dpl/StaticAllocs_freertos.o: /home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/dpl/StaticAllocs_freertos.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: Arm Compiler'
	"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -I"/home/rathinavel/workspace_ccstheia/freertos_builds_LP_MSPM0G3507_release_ticlang_2_11_00_07" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/portable/TI_ARM_CLANG/ARM_CM0" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/ti/posix/ticlang" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source" -I"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/include" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"dpl/$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

dpl/SystemP_freertos.o: /home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/dpl/SystemP_freertos.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: Arm Compiler'
	"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -I"/home/rathinavel/workspace_ccstheia/freertos_builds_LP_MSPM0G3507_release_ticlang_2_11_00_07" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/portable/TI_ARM_CLANG/ARM_CM0" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/ti/posix/ticlang" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source" -I"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/include" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"dpl/$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

dpl/TaskP_freertos.o: /home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/dpl/TaskP_freertos.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: Arm Compiler'
	"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -I"/home/rathinavel/workspace_ccstheia/freertos_builds_LP_MSPM0G3507_release_ticlang_2_11_00_07" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/kernel/freertos/Source/portable/TI_ARM_CLANG/ARM_CM0" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source/ti/posix/ticlang" -I"/home/rathinavel/ti/mspm0_sdk_2_11_00_07/source" -I"/home/rathinavel/ti/ccs2040/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/include" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"dpl/$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '


