// Copyright 2024 Blaise Tine
//
// Licensed under the Apache License;
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#pragma once

#include <vector>

namespace tinyrv {

class BranchPredictor {
public:
  virtual ~BranchPredictor() {}

  virtual uint32_t predict(uint32_t PC) {
      return PC + 4;
  };

  virtual void update(uint32_t PC, uint32_t next_PC, bool taken) {
      (void) PC;
      (void) next_PC;
      (void) taken;
  };
};

// TODO
// Definition for Branch Target Buffer (BTB) entry
struct BTB_entry_t {
  bool valid;       // Indicates if the entry is valid
  uint32_t tag;     // Tag to identify the branch
  uint32_t target;  // Target address of the branch
};

class GShare : public BranchPredictor {
public:
  GShare(uint32_t BTB_size, uint32_t BHR_size);

  ~GShare() override;

  uint32_t predict(uint32_t PC) override;
  void update(uint32_t PC, uint32_t next_PC, bool taken) override;

  // TODO: Add your own methods here
  private:
  std::vector<BTB_entry_t> BTB_;   // Branch Target Buffer (BTB)
  std::vector<uint8_t> PHT_;       // Pattern History Table (PHT)
  uint32_t BHR_;                   // Branch History Register (BHR)
  uint32_t BTB_shift_;             // Shift value for BTB index calculation
  uint32_t BTB_mask_;              // Mask for BTB index
  uint32_t BHR_mask_;              // Mask for BHR
};

class GSharePlus : public BranchPredictor {
public:
  GSharePlus(uint32_t BTB_size, uint32_t BHR_size);

  ~GSharePlus() override;

  uint32_t predict(uint32_t PC) override;
  void update(uint32_t PC, uint32_t next_PC, bool taken) override;

  // TODO: extra credit component

  private:
  //Simple XOR
  std::vector<BTB_entry_t> BTB_;   // Branch Target Buffer (BTB)
  std::vector<uint8_t> globalPHT_;    // Global Pattern History Table
  std::vector<uint8_t> localPHT_;     // Local Pattern History Tableuint32_t BHR_;                   // Branch History Register (BHR)
  std::vector<uint8_t> selector_;     // 2-bit counters to choose between global and local predictors
  uint32_t global_BHR_;               // Global Branch History Register
  uint32_t local_BHR_;                // Local Branch History Register
  uint32_t BHR_mask_;              // Mask for BHR
  uint32_t BTB_mask_;              // Mask for BTB index
  uint32_t BTB_shift_;             // Shift value for BTB index calculation

  // Tournament predictor components
  
 
};

}
