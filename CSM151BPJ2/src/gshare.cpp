// Copyright 2024 blaise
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

#include <iostream>
#include <assert.h>
#include <util.h>
#include "types.h"
#include "core.h"
#include "debug.h"

using namespace tinyrv;

///////////////////////////////////////////////////////////////////////////////

GShare::GShare(uint32_t BTB_size, uint32_t BHR_size)
  : BTB_(BTB_size, BTB_entry_t{false, 0x0, 0x0})
  , PHT_((1 << BHR_size), 0x0)
  , BHR_(0x0)
  , BTB_shift_(log2ceil(BTB_size))
  , BTB_mask_(BTB_size-1)
  , BHR_mask_((1 << BHR_size)-1) {
  //--
}

GShare::~GShare() {
  //--
}

uint32_t GShare::predict(uint32_t PC) {
  uint32_t next_PC = PC + 4;
  bool predict_taken = false;

  // TODO:
  uint32_t index = ((PC >> 2) ^ BHR_) & BHR_mask_;
  predict_taken = (PHT_[index] >= 2);
  uint32_t BTB_index = (PC >> 2) & BTB_mask_;

  if (BTB_[BTB_index].valid && BTB_[BTB_index].tag == (PC >> BTB_shift_) && predict_taken) {
    next_PC = BTB_[BTB_index].target;
  }

  DT(3, "*** GShare: predict PC=0x" << std::hex << PC << std::dec
        << ", next_PC=0x" << std::hex << next_PC << std::dec
        << ", predict_taken=" << predict_taken);
  return next_PC;
}

void GShare::update(uint32_t PC, uint32_t next_PC, bool taken) {
  DT(3, "*** GShare: update PC=0x" << std::hex << PC << std::dec
        << ", next_PC=0x" << std::hex << next_PC << std::dec
        << ", taken=" << taken);
  
  // TODO:
  uint32_t index = ((PC >> 2) ^ BHR_) & BHR_mask_;
  (void) next_PC;

  if (taken) {
    if (PHT_[index] < 3) PHT_[index]++; // INC_SAT
  } else {
    if (PHT_[index] > 0) PHT_[index]--; // DEC_SAT
  }

  BHR_ = ((BHR_ << 1) | static_cast<uint32_t>(taken)) & BHR_mask_;
  
  // Update BTB if prediction was taken
  uint32_t BTB_index = (PC >> 2) & BTB_mask_;
  if (taken) {
    BTB_[BTB_index].valid = true;
    BTB_[BTB_index].tag = PC >> BTB_shift_;
    BTB_[BTB_index].target = next_PC;
  }

  /*
  // Always update BTB regardless of taken
  uint32_t BTB_index = (PC >> 2) & BTB_mask_;
  BTB_[BTB_index].valid = true;
  BTB_[BTB_index].tag = PC >> BTB_shift_;
  BTB_[BTB_index].target = next_PC;
  */
}

///////////////////////////////////////////////////////////////////////////////
/*
//Simple XOR
GSharePlus::GSharePlus(uint32_t BTB_size, uint32_t BHR_size)
  : BTB_(BTB_size, BTB_entry_t{false, 0x0, 0x0})
  , PHT_((1 << BHR_size), 0x0)
  , BHR_(0x0)
  , BTB_shift_(log2ceil(BTB_size))
  , BTB_mask_(BTB_size-1)
  , BHR_mask_((1 << BHR_size)-1) {
  //--
}

GSharePlus::~GSharePlus() {
  //--
}

uint32_t GSharePlus::predict(uint32_t PC) {
  uint32_t next_PC = PC + 4;
  bool predict_taken = false;


  // TODO: extra credit component
  uint32_t index = ((PC >> 2) ^ BHR_) & BHR_mask_;
  predict_taken = (PHT_[index] >= 2);
  uint32_t BTB_index = (PC >> 2) & BTB_mask_;

  if (BTB_[BTB_index].valid && BTB_[BTB_index].tag == (PC >> BTB_shift_) && predict_taken) {
    next_PC = BTB_[BTB_index].target;
  }
  DT(3, "*** GShare+: predict PC=0x" << std::hex << PC << std::dec
        << ", next_PC=0x" << std::hex << next_PC << std::dec
        << ", predict_taken=" << predict_taken);
  return next_PC;
}

void GSharePlus::update(uint32_t PC, uint32_t next_PC, bool taken) {

  DT(3, "*** GShare+: update PC=0x" << std::hex << PC << std::dec
        << ", next_PC=0x" << std::hex << next_PC << std::dec
        << ", taken=" << taken);

  // TODO: extra credit component
  uint32_t index = ((PC >> 2) ^ BHR_) & BHR_mask_;
  (void) next_PC;

  if (taken) {
    if (PHT_[index] < 3) PHT_[index]++; // INC_SAT
  } else {
    if (PHT_[index] > 0) PHT_[index]--; // DEC_SAT
  }

  BHR_ = ((BHR_ << 1) | static_cast<uint32_t>(taken)) & BHR_mask_;
  
  // Update BTB if prediction was taken
  uint32_t BTB_index = (PC >> 2) & BTB_mask_;
  if (taken) {
    BTB_[BTB_index].valid = true;
    BTB_[BTB_index].tag = PC >> BTB_shift_;
    BTB_[BTB_index].target = next_PC;
  }
}
*/


//Tournament Predictor
GSharePlus::GSharePlus(uint32_t BTB_size, uint32_t BHR_size)
  : BTB_(BTB_size, BTB_entry_t{false, 0, 0})
  , globalPHT_((1 << BHR_size), 0)
  , localPHT_((1 << BHR_size), 0)
  , selector_((1 << BHR_size), 1)
  , global_BHR_(0)
  , local_BHR_(0)
  , BHR_mask_((1 << BHR_size) - 1)
  , BTB_mask_(BTB_size - 1)
  , BTB_shift_(log2ceil(BTB_size))
  {
  //--
}

GSharePlus::~GSharePlus() {
  //--
}

uint32_t GSharePlus::predict(uint32_t PC) {
  uint32_t next_PC = PC + 4;
  bool predict_taken = false;

  // Calculate indices for global and local predictors
  uint32_t global_index = ((PC >> 2) ^ global_BHR_) & BHR_mask_;
  //uint32_t local_index = ((PC >> 2) ^ local_BHR_) & BHR_mask_;
  uint32_t local_index = ((PC >> 2) & BHR_mask_);

  // Predict outcomes
  bool global_prediction = (globalPHT_[global_index] >= 2);
  bool local_prediction = (localPHT_[local_index] >= 2);

  // Use selector to decide which predictor to trust
  bool use_global = (selector_[global_index] >= 2);
  predict_taken = use_global ? global_prediction : local_prediction;

  // Compute BTB index
  uint32_t BTB_index = (PC >> 2) & BTB_mask_;
  if (BTB_[BTB_index].valid && BTB_[BTB_index].tag == (PC >> BTB_shift_) && predict_taken) {
    next_PC = BTB_[BTB_index].target;
  }

  DT(3, "*** GShare+: predict PC=0x" << std::hex << PC << std::dec
        << ", next_PC=0x" << std::hex << next_PC << std::dec
        << ", predict_taken=" << predict_taken);
  return next_PC;
}

void GSharePlus::update(uint32_t PC, uint32_t next_PC, bool taken) {
  DT(3, "*** GShare+: update PC=0x" << std::hex << PC << std::dec
        << ", next_PC=0x" << std::hex << next_PC << std::dec
        << ", taken=" << taken);

  // Calculate indices for global and local predictors
  uint32_t global_index = ((PC >> 2) ^ global_BHR_) & BHR_mask_;
  //uint32_t local_index = ((PC >> 2) ^ local_BHR_) & BHR_mask_;
  uint32_t local_index = ((PC >> 2) & BHR_mask_);

  // Update global predictor
  if (taken) {
    if (globalPHT_[global_index] < 3) globalPHT_[global_index]++;
  } else {
    if (globalPHT_[global_index] > 0) globalPHT_[global_index]--;
  }

  // Update local predictor
  if (taken) {
    if (localPHT_[local_index] < 3) localPHT_[local_index]++;
  } else {
    if (localPHT_[local_index] > 0) localPHT_[local_index]--;
  }

  // Update selector based on which predictor was correct
  bool global_prediction = (globalPHT_[global_index] >= 2);
  bool local_prediction = (localPHT_[local_index] >= 2);
  if (global_prediction == taken && local_prediction != taken) {
    if (selector_[global_index] < 3) selector_[global_index]++;
  } else if (local_prediction == taken && global_prediction != taken) {
    if (selector_[global_index] > 0) selector_[global_index]--;
  }

  // Update BHRs
  global_BHR_ = ((global_BHR_ << 1) | static_cast<uint32_t>(taken)) & BHR_mask_;
  // Modify local_BHR_ to depend on the current PC pattern
  local_BHR_ = ((local_BHR_ << 1) | static_cast<uint32_t>((PC >> 2) & 1)) & BHR_mask_;

  // Update BTB only if branch is taken
  if (taken) {
    uint32_t BTB_index = (PC >> 2) & BTB_mask_;
    BTB_[BTB_index].valid = true;
    BTB_[BTB_index].tag = PC >> BTB_shift_;
    BTB_[BTB_index].target = next_PC;
  }
    
}




