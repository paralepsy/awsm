#ifndef AWSM_INSN_H
#define AWSM_INSN_H

typedef enum awsm_insn_reg {
  AWSM_INSN_R0,
  AWSM_INSN_R1,
  AWSM_INSN_R2,
  AWSM_INSN_R3,
  AWSM_INSN_R4,
  AWSM_INSN_R5,
  AWSM_INSN_R6,
  AWSM_INSN_R7,
  AWSM_INSN_R8,
  AWSM_INSN_R9,
  AWSM_INSN_R10,
  AWSM_INSN_R11,
  AWSM_INSN_R12,
  AWSM_INSN_R13,
  AWSM_INSN_R14,
  AWSM_INSN_R15,
} awsm_insn_reg;

typedef enum awsm_insn_type {
  AWSM_INSN_MOV,
  AWSM_INSN_INT,
  AWSM_INSN_CLL,
  AWSM_INSN_RET,
} awsm_insn_type;

#endif
