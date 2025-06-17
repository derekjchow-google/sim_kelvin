// Copyright 2025 Google LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef SIM_KELVIN_COSIM_DPI_H_
#define SIM_KELVIN_COSIM_DPI_H_

// Include standard DPI, fixed-width integer, and boolean types headers
#include "external/svdpi_h_file/file/svdpi.h"
#include <stdint.h>
#include <stdbool.h>

// Use 'extern "C"' to prevent C++ name mangling, ensuring that the
// SystemVerilog simulator can find these functions by their C names.
#ifdef __cplusplus
extern "C" {
#endif

// Function Prototypes for DPI-C

/**
 * @brief Initializes the MPACT simulator.
 * Called once at the beginning of the simulation.
 * @return 0 on success, non-zero on failure.
 */
int mpact_init();

/**
 * @brief Resets the MPACT simulator's architectural state.
 * @return 0 on success, non-zero on failure.
 */
int mpact_reset();

/**
 * @brief Steps the MPACT simulator by executing a single provided instruction.
 * @param instruction The 32-bit instruction opcode to execute.
 * @return 0 on success, non-zero error code on failure.
 */
int mpact_step(const svLogicVecVal* instruction);

/**
 * @brief Checks if the MPACT simulator has reached a halt state.
 * @return true if halted, false otherwise.
 */
bool mpact_is_halted();

/**
 * @brief Gets the current value of the Program Counter (PC) from the MPACT sim.
 * @return The 32-bit PC value.
 */
uint32_t mpact_get_pc();

/**
 * @brief Gets the value of a General-Purpose Register (GPR) from the MPACT sim.
 * @param index The unsigned index of the GPR to read (0-31).
 * @return The 32-bit value of the specified GPR.
 */
uint32_t mpact_get_gpr(uint32_t index);

/**
 * @brief Gets the value of a Control and Status Register (CSR) from MPACT sim.
 * @param address The address of the CSR to read.
 * @return The 32-bit value of the specified CSR.
 */
uint32_t mpact_get_csr(int32_t address);

/**
 * @brief Finalizes and cleans up MPACT simulator resources.
 * Called at the end of the simulation.
 * @return 0 on success, non-zero on failure.
 */
int mpact_fini();


#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // SIM_KELVIN_COSIM_DPI_H_
