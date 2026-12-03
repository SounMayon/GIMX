/*
 Copyright (c) 2026
 License: GPLv3
 */

#ifndef T300RS_PC_H_
#define T300RS_PC_H_

#include "defs.h"

#define T300RSPC_CROSS_MASK      0x01
#define T300RSPC_SQUARE_MASK     0x02
#define T300RSPC_CIRCLE_MASK     0x04
#define T300RSPC_TRIANGLE_MASK   0x08
#define T300RSPC_R1_MASK         0x10
#define T300RSPC_L1_MASK         0x20
#define T300RSPC_R2_MASK         0x40
#define T300RSPC_L2_MASK         0x80

#define T300RSPC_R3_MASK         0x01
#define T300RSPC_L3_MASK         0x02
#define T300RSPC_SHARE_MASK      0x04
#define T300RSPC_OPTIONS_MASK    0x08
#define T300RSPC_PS_MASK         0x10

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

/* Rapport HID IN du T300RS en mode PS3/PC (PID 0xB66E, 64 octets, Report ID 0x07) */
typedef struct GIMX_PACKED
{
  unsigned char report_id;    // 0x07
  unsigned char buttons0;     // Cross, Square, Circle, Triangle, R1, L1, R2, L2
  unsigned char buttons1;     // R3, L3, Share, Options, PS
  unsigned char hat;          // 0..7, 0x08 = released
  unsigned short wheel;       // 16-bit unsigned, center = 0x8000
  unsigned short brakePedal;  // 16-bit unsigned, released = 0xFFFF
  unsigned short gasPedal;    // 16-bit unsigned, released = 0xFFFF
  unsigned short clutchPedal; // 16-bit unsigned, released = 0xFFFF
  unsigned short handbrake;   // 16-bit unsigned, released = 0xFFFF
  unsigned char reserved[50]; // Padding jusqu'à 64 octets
} s_report_t300rsPc;

#endif /* T300RS_PC_H_ */
