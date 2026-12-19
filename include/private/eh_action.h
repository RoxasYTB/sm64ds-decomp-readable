#ifndef EH_ACTION_H
#define EH_ACTION_H

/* The exception action list (MWCC's EXC_ACTION_*): each action is an opcode byte, its
 * varint operands, and, for the destructor ones, a 4-byte function address. */
#define EH_ACTION_OP_MASK        0x1f /* the opcode, below the flags */
#define EH_ACTION_OBJ_IN_REG     0x20 /* the object lives in a saved register, not in the frame */
#define EH_ACTION_COND_IN_REG    0x40 /* ...and so does the condition variable */
#define EH_ACTION_END            0x80 /* the last action of the list */
#define EH_ACTION_BRANCH                1
#define EH_ACTION_DESTROY_LOCAL         2
#define EH_ACTION_DESTROY_LOCAL_COND    3
#define EH_ACTION_DESTROY_LOCAL_POINTER 4
#define EH_ACTION_DESTROY_LOCAL_ARRAY   5
#define EH_ACTION_DESTROY_BASE          6
#define EH_ACTION_DESTROY_MEMBER        7
#define EH_ACTION_DESTROY_MEMBER_COND   8
#define EH_ACTION_DESTROY_MEMBER_ARRAY  9
#define EH_ACTION_DELETE_POINTER        10
#define EH_ACTION_DELETE_POINTER_COND   11
#define EH_ACTION_CATCH_BLOCK           12
#define EH_ACTION_ACTIVE_CATCH_BLOCK    13
#define EH_ACTION_TERMINATE             14
#define EH_ACTION_SPECIFICATION         15
#define EH_ACTION_CATCH_BLOCK_32        16

#endif
