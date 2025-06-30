# Copyright 2025 Google LLC
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# This BUILD file defines the co-simulation library that bridges the
# UVM testbench with the MPACT-Sim model.

# This rule creates the static library (kelvin_cosim_lib.a) that the
# UVM Makefile will link against.

load("//:cc_static_lib.bzl", "cc_static_library")

cc_library(
    name = "kelvin_cosim_lib",
    srcs = [
        "kelvin_cosim_dpi_wrapper.cc",
    ],
    hdrs = [
        "kelvin_cosim_dpi.h",
        "@svdpi_h_file//file",
    ],
    deps = [
        # TODO: stop having transitive dependancy. Include absl check and absl log.
        "@com_google_mpact-riscv//riscv:riscv_top",
        "@com_google_mpact-riscv//riscv:riscv32g_vec_decoder",
    ],
    visibility = ["//visibility:public"],
)

cc_static_library(
    name = "kelvin_cosim_lib_static",
    deps = [
        ":kelvin_cosim_lib",
    ],
)
