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

#include <cstdint>
#include <cstdio>
#include <string>

#include "absl/log/check.h"
#include "absl/log/log.h"
#include "mpact/sim/util/memory/flat_demand_memory.h"
#include "riscv/riscv32g_vec_decoder.h"
#include "riscv/riscv_register_aliases.h"
#include "riscv/riscv_top.h"

// Include the DPI-C contract header.
#include "kelvin_cosim_dpi.h"

constexpr int kKelvinVectorByteLength = 16;
constexpr uint32_t kKelvinStartAddress = 0;

namespace {
class MpactHandle {
 public:
  MpactHandle() {
    memory_ = new mpact::sim::util::FlatDemandMemory();
    rv_state_ = new mpact::sim::riscv::RiscVState(
        "RiscV32GV", mpact::sim::riscv::RiscVXlen::RV32, memory_);
    rv_fp_state_ =
        new mpact::sim::riscv::RiscVFPState(rv_state_->csr_set(), rv_state_);
    rvv_state_ = new mpact::sim::riscv::RiscVVectorState(
        rv_state_, kKelvinVectorByteLength);
    rv_state_->set_rv_fp(rv_fp_state_);
    rv_state_->set_rv_vector(rvv_state_);
    rv_state_->set_vector_register_width(kKelvinVectorByteLength);
    rv_decoder_ = new mpact::sim::riscv::RiscV32GVecDecoder(rv_state_, memory_);

    isa_factory_ = new mpact::sim::riscv::RV32GVIsaFactory();
    inst_set_ = new mpact::sim::riscv::isa32v::RiscV32GVInstructionSet(
        rv_state_, isa_factory_);

    // Make sure the architectural and abi register aliases are added.
    std::string reg_name;
    for (int i = 0; i < 32; i++) {
      reg_name = absl::StrCat(mpact::sim::riscv::RiscVState::kXregPrefix, i);
      (void)rv_state_->AddRegister<mpact::sim::riscv::RV32Register>(reg_name);
      (void)rv_state_->AddRegisterAlias<mpact::sim::riscv::RV32Register>(
          reg_name, ::mpact::sim::riscv::kXRegisterAliases[i]);
    }
    for (int i = 0; i < 32; i++) {
      reg_name = absl::StrCat(mpact::sim::riscv::RiscVState::kFregPrefix, i);
      (void)rv_state_->AddRegister<mpact::sim::riscv::RVFpRegister>(reg_name);
      (void)rv_state_->AddRegisterAlias<mpact::sim::riscv::RVFpRegister>(
          reg_name, ::mpact::sim::riscv::kFRegisterAliases[i]);
    }

    rv_top_ = new mpact::sim::riscv::RiscVTop("KelvinPlaceholder", rv_state_,
                                              rv_decoder_);

    auto pc_write = rv_top_->WriteRegister("pc", kKelvinStartAddress);
    CHECK_OK(pc_write) << "Error writing to pc.";
  }

  uint32_t get_pc() {
    absl::StatusOr<uint64_t> read_reg_status = rv_top_->ReadRegister("pc");
    CHECK_OK(read_reg_status);
    return static_cast<uint32_t>(read_reg_status.value());
  }

  mpact::sim::riscv::RiscVTop *rv_top() { return rv_top_; }

  mpact::sim::riscv::RiscVState *rv_state() { return rv_state_; }

  ~MpactHandle() {
    delete memory_;
    delete rv_state_;
    delete rv_fp_state_;
    delete rvv_state_;
    delete rv_decoder_;
    delete rv_top_;
    delete isa_factory_;
    delete inst_set_;
  }

 private:
  mpact::sim::util::MemoryInterface *memory_;
  mpact::sim::riscv::RiscVState *rv_state_;
  mpact::sim::riscv::RiscVFPState *rv_fp_state_;
  mpact::sim::riscv::RiscVVectorState *rvv_state_;
  mpact::sim::generic::DecoderInterface *rv_decoder_;
  mpact::sim::riscv::RiscVTop *rv_top_;
  mpact::sim::riscv::isa32v::RiscV32GVInstructionSetFactory *isa_factory_;
  mpact::sim::riscv::isa32v::RiscV32GVInstructionSet *inst_set_;
};
}  // namespace

static MpactHandle *handle = nullptr;

// Function to initialize the MPACT simulator.
int mpact_init() {
  VLOG(1) << "[DPI] mpact_init: Called.";
  CHECK_EQ(handle, nullptr);
  handle = new MpactHandle();
  return 0;
}

// Function to reset the MPACT simulator.
int mpact_reset() {
  VLOG(1) << "[DPI] mpact_reset: Called.";
  if (handle != nullptr) {
    mpact_fini();
  }
  return mpact_init();
}

// Function to execute one instruction in the MPACT simulator.
int mpact_step(const svLogicVecVal *instruction) {
  CHECK_NE(handle, nullptr);
  uint32_t inst_word = instruction->aval;
  VLOG(1) << "[DPI] mpact_step: Called with instruction "
            << absl::StrFormat("%#08x", inst_word);
  CHECK_OK(handle->rv_top()->WriteMemory(handle->get_pc(), &inst_word,
                                         sizeof(inst_word)));
  CHECK_OK(handle->rv_top()->Step(1));
  return 0;
}

// Function to check if the MPACT simulator has halted.
bool mpact_is_halted() {
  VLOG(1) << "[DPI] mpact_is_halted: Called.";
  CHECK_NE(handle, nullptr);
  LOG(ERROR) << "[DPI] mpact_is_halted: Unimplemented.";
  return false;
}

// Function to get the program counter.
uint32_t mpact_get_pc() {
  VLOG(1) << "[DPI] mpact_get_pc: Called.";
  CHECK_NE(handle, nullptr);
  uint32_t pc_value = handle->get_pc();
  VLOG(1) << "[DPI] mpact_get_pc: returning "
            << absl::StrFormat("%#08x", pc_value);
  return pc_value;
}

// Function to get a general-purpose register value.
uint32_t mpact_get_gpr(uint32_t index) {
  VLOG(1) << "[DPI] mpact_get_gpr: Called for index " << index << " ("
            << mpact::sim::riscv::kXRegisterAliases[index] << ").";
  CHECK_NE(handle, nullptr);
  std::string reg_name =
      absl::StrCat(mpact::sim::riscv::RiscVState::kXregPrefix, index);
  mpact::sim::riscv::RiscVTop *rv_top = handle->rv_top();
  absl::StatusOr<uint64_t> read_reg_status = rv_top->ReadRegister(reg_name);
  CHECK_OK(read_reg_status);
  VLOG(1) << "[DPI] mpact_get_gpr: returning "
            << absl::StrFormat("%#08x", read_reg_status.value());
  return static_cast<uint32_t>(read_reg_status.value());
}

// Function to get a control and status register value.
uint32_t mpact_get_csr(int32_t address) {
  VLOG(1) << "[DPI] mpact_get_csr: Called for address "
            << absl::StrFormat("%#08x", address);
  CHECK_NE(handle, nullptr);
  uint64_t csr_index = static_cast<uint64_t>(address);

  absl::StatusOr<mpact::sim::riscv::RiscVCsrInterface *> get_csr_status =
      handle->rv_state()->csr_set()->GetCsr(csr_index);

  CHECK_OK(get_csr_status);
  mpact::sim::riscv::RiscVCsrInterface *csr = get_csr_status.value();
  VLOG(1) << "[DPI] mpact_get_csr: returning "
            << absl::StrFormat("%#08x", csr->AsUint32());
  return csr->AsUint32();
}

// Function to finalize the MPACT simulator.
int mpact_fini() {
  VLOG(1) << "[DPI] mpact_fini: Called.";
  CHECK_NE(handle, nullptr);
  delete handle;
  handle = nullptr;
  return 0;
}
