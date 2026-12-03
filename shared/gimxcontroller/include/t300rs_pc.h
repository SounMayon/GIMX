/*
 Copyright (c) 2026
 License: GPLv3
 */

#ifndef T300RS_PC_H_
#define T300RS_PC_H_

#include "defs.h"

#define T300RSPC_CROSS_MASK      0x0001
#define T300RSPC_SQUARE_MASK     0x0002
#define T300RSPC_CIRCLE_MASK     0x0004
#define T300RSPC_TRIANGLE_MASK   0x0008
#define T300RSPC_R1_MASK         0x0010
#define T300RSPC_L1_MASK         0x0020
#define T300RSPC_R2_MASK         0x0040
#define T300RSPC_L2_MASK         0x0080
#define T300RSPC_R3_MASK         0x0100
#define T300RSPC_L3_MASK         0x0200
#define T300RSPC_SHARE_MASK      0x0400
#define T300RSPC_OPTIONS_MASK    0x0800
#define T300RSPC_PS_MASK         0x1000

typedef enum
{
  t300rsPca_wheel = rel_axis_lstick_x,
  t300rsPca_share = abs_axis_0,
  t300rsPca_options = abs_axis_1,
  t300rsPca_ps = abs_axis_2,
  t300rsPca_up = abs_axis_3,
  t300rsPca_right = abs_axis_4,
  t300rsPca_down = abs_axis_5,
  t300rsPca_left = abs_axis_6,
  t300rsPca_triangle = abs_axis_7,
  t300rsPca_circle = abs_axis_8,
  t300rsPca_cross = abs_axis_9,
  t300rsPca_square = abs_axis_10,
  t300rsPca_l1 = abs_axis_11,
  t300rsPca_r1 = abs_axis_12,
  t300rsPca_l2 = abs_axis_13,
  t300rsPca_r2 = abs_axis_14,
  t300rsPca_l3 = abs_axis_15,
  t300rsPca_r3 = abs_axis_16,
  t300rsPca_gasPedal = abs_axis_17,
  t300rsPca_brakePedal = abs_axis_18,
  t300rsPca_clutchPedal = abs_axis_19,
} e_t300rsPc_axis_index;

/* Aligné bit pour bit sur t300rs_rdesc_nrm_fixed (Report ID 7, 64 octets) */
typedef struct GIMX_PACKED
{
  unsigned char report_id;    // [0]    0x07
  unsigned short wheel;       // [1..2] 16-bit unsigned (0..65535, center = 0x8000)
  unsigned short brakePedal;  // [3..4] 10-bit unsigned (0..1023, released = 0x03FF)
  unsigned short gasPedal;    // [5..6] 10-bit unsigned (0..1023, released = 0x03FF)
  unsigned short clutchPedal; // [7..8] 10-bit unsigned (0..1023, released = 0x03FF)
  unsigned short pad0;        // [9..10] constant 16-bit
  unsigned short buttons;     // [11..12] 13 boutons + 3 bits constant
  unsigned char pad1;         // [13] constant 8-bit
  unsigned char hat;          // [14] 4 LSB = hat (0..7, 0x08 = null), 4 MSB = constant
  unsigned char reserved[49]; // [15..63] Padding jusqu'à 64 octets
} s_report_t300rsPc;

#endif /* T300RS_PC_H_ */
