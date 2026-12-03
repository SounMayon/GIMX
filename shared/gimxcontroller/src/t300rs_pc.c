/*
 Copyright (c) 2026
 License: GPLv3
 */

#include <t300rs_pc.h>
#include <report.h>
#include <string.h>
#include "../include/controller.h"

static s_axis axes[AXIS_MAX] =
{
  [t300rsPca_wheel]       = { .name = "wheel",    .max_unsigned_value = MAX_AXIS_VALUE_16BITS },
  [t300rsPca_gasPedal]    = { .name = "gas",      .max_unsigned_value = MAX_AXIS_VALUE_16BITS },
  [t300rsPca_brakePedal]  = { .name = "brake",    .max_unsigned_value = MAX_AXIS_VALUE_16BITS },
  [t300rsPca_clutchPedal] = { .name = "clutch",   .max_unsigned_value = MAX_AXIS_VALUE_16BITS },

  [t300rsPca_share]       = { .name = "share",    .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_options]     = { .name = "options",  .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_up]          = { .name = "up",       .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_right]       = { .name = "right",    .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_down]        = { .name = "down",     .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_left]        = { .name = "left",     .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_triangle]    = { .name = "triangle", .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_circle]      = { .name = "circle",   .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_cross]       = { .name = "cross",    .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_square]      = { .name = "square",   .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_l1]          = { .name = "l1",       .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_r1]          = { .name = "r1",       .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_l2]          = { .name = "l2",       .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_r2]          = { .name = "r2",       .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_l3]          = { .name = "l3",       .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_r3]          = { .name = "r3",       .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
  [t300rsPca_ps]          = { .name = "PS",       .max_unsigned_value = MAX_AXIS_VALUE_8BITS },
};

static s_axis_name_dir axis_name_dirs[] =
{
  {.name = "wheel",        {.axis = t300rsPca_wheel,       .props = AXIS_PROP_CENTERED}},
  {.name = "wheel left",   {.axis = t300rsPca_wheel,       .props = AXIS_PROP_CENTERED | AXIS_PROP_NEGATIVE}},
  {.name = "wheel right",  {.axis = t300rsPca_wheel,       .props = AXIS_PROP_CENTERED | AXIS_PROP_POSITIVE}},

  {.name = "gas",          {.axis = t300rsPca_gasPedal,    .props = AXIS_PROP_POSITIVE}},
  {.name = "brake",        {.axis = t300rsPca_brakePedal,  .props = AXIS_PROP_POSITIVE}},
  {.name = "clutch",       {.axis = t300rsPca_clutchPedal, .props = AXIS_PROP_POSITIVE}},

  {.name = "r2",           {.axis = t300rsPca_r2,          .props = AXIS_PROP_TOGGLE}},
  {.name = "l2",           {.axis = t300rsPca_l2,          .props = AXIS_PROP_TOGGLE}},
  {.name = "share",        {.axis = t300rsPca_share,       .props = AXIS_PROP_TOGGLE}},
  {.name = "options",      {.axis = t300rsPca_options,     .props = AXIS_PROP_TOGGLE}},
  {.name = "PS",           {.axis = t300rsPca_ps,          .props = AXIS_PROP_TOGGLE}},
  {.name = "up",           {.axis = t300rsPca_up,          .props = AXIS_PROP_TOGGLE}},
  {.name = "down",         {.axis = t300rsPca_down,        .props = AXIS_PROP_TOGGLE}},
  {.name = "right",        {.axis = t300rsPca_right,       .props = AXIS_PROP_TOGGLE}},
  {.name = "left",         {.axis = t300rsPca_left,        .props = AXIS_PROP_TOGGLE}},
  {.name = "r1",           {.axis = t300rsPca_r1,          .props = AXIS_PROP_TOGGLE}},
  {.name = "r3",           {.axis = t300rsPca_r3,          .props = AXIS_PROP_TOGGLE}},
  {.name = "l1",           {.axis = t300rsPca_l1,          .props = AXIS_PROP_TOGGLE}},
  {.name = "l3",           {.axis = t300rsPca_l3,          .props = AXIS_PROP_TOGGLE}},
  {.name = "circle",       {.axis = t300rsPca_circle,      .props = AXIS_PROP_TOGGLE}},
  {.name = "square",       {.axis = t300rsPca_square,      .props = AXIS_PROP_TOGGLE}},
  {.name = "cross",        {.axis = t300rsPca_cross,       .props = AXIS_PROP_TOGGLE}},
  {.name = "triangle",     {.axis = t300rsPca_triangle,    .props = AXIS_PROP_TOGGLE}},
};

static s_report_t300rsPc default_report =
{
  .report_id = 0x07,
  .buttons0 = 0x00,
  .buttons1 = 0x00,
  .hat = 0x08,
  .wheel = CENTER_AXIS_VALUE_16BITS,
  .brakePedal = MAX_AXIS_VALUE_16BITS,
  .gasPedal = MAX_AXIS_VALUE_16BITS,
  .clutchPedal = MAX_AXIS_VALUE_16BITS,
  .handbrake = MAX_AXIS_VALUE_16BITS,
  .reserved = {},
};

static void init_report(s_report * report)
{
  memcpy(report, &default_report, sizeof(default_report));
}

static unsigned int build_report(int axis[AXIS_MAX], s_report_packet report[MAX_REPORTS])
{
  unsigned int index = 0;
  report[index].length = sizeof(s_report_t300rsPc);
  s_report_t300rsPc* t300rsPc = &report[index].value.t300rsPc;

  t300rsPc->report_id = 0x07;
  t300rsPc->wheel = clamp(0, axis[t300rsPca_wheel] + CENTER_AXIS_VALUE_16BITS, MAX_AXIS_VALUE_16BITS);

  t300rsPc->gasPedal = clamp(0, MAX_AXIS_VALUE_16BITS - axis[t300rsPca_gasPedal], MAX_AXIS_VALUE_16BITS);
  t300rsPc->brakePedal = clamp(0, MAX_AXIS_VALUE_16BITS - axis[t300rsPca_brakePedal], MAX_AXIS_VALUE_16BITS);
  t300rsPc->clutchPedal = clamp(0, MAX_AXIS_VALUE_16BITS - axis[t300rsPca_clutchPedal], MAX_AXIS_VALUE_16BITS);
  t300rsPc->handbrake = MAX_AXIS_VALUE_16BITS;

  if (axis[t300rsPca_right])
  {
    if (axis[t300rsPca_down])      t300rsPc->hat = 0x03;
    else if (axis[t300rsPca_up])   t300rsPc->hat = 0x01;
    else                           t300rsPc->hat = 0x02;
  }
  else if (axis[t300rsPca_left])
  {
    if (axis[t300rsPca_down])      t300rsPc->hat = 0x05;
    else if (axis[t300rsPca_up])   t300rsPc->hat = 0x07;
    else                           t300rsPc->hat = 0x06;
  }
  else if (axis[t300rsPca_down])   t300rsPc->hat = 0x04;
  else if (axis[t300rsPca_up])     t300rsPc->hat = 0x00;
  else                             t300rsPc->hat = 0x08;

  t300rsPc->buttons0 = 0x00;
  if (axis[t300rsPca_cross])    t300rsPc->buttons0 |= T300RSPC_CROSS_MASK;
  if (axis[t300rsPca_square])   t300rsPc->buttons0 |= T300RSPC_SQUARE_MASK;
  if (axis[t300rsPca_circle])   t300rsPc->buttons0 |= T300RSPC_CIRCLE_MASK;
  if (axis[t300rsPca_triangle]) t300rsPc->buttons0 |= T300RSPC_TRIANGLE_MASK;
  if (axis[t300rsPca_r1])       t300rsPc->buttons0 |= T300RSPC_R1_MASK;
  if (axis[t300rsPca_l1])       t300rsPc->buttons0 |= T300RSPC_L1_MASK;
  if (axis[t300rsPca_r2])       t300rsPc->buttons0 |= T300RSPC_R2_MASK;
  if (axis[t300rsPca_l2])       t300rsPc->buttons0 |= T300RSPC_L2_MASK;

  t300rsPc->buttons1 = 0x00;
  if (axis[t300rsPca_r3])       t300rsPc->buttons1 |= T300RSPC_R3_MASK;
  if (axis[t300rsPca_l3])       t300rsPc->buttons1 |= T300RSPC_L3_MASK;
  if (axis[t300rsPca_share])    t300rsPc->buttons1 |= T300RSPC_SHARE_MASK;
  if (axis[t300rsPca_options])  t300rsPc->buttons1 |= T300RSPC_OPTIONS_MASK;
  if (axis[t300rsPca_ps])       t300rsPc->buttons1 |= T300RSPC_PS_MASK;

  return index;
}

static s_controller controller =
{
  .name = "T300RS PC",
  .vid = 0x044F,
  .pid = 0xB66E,
  .refresh_period = { .min_value = 1000, .default_value = 5000 },
  .auth_required = 0,
  .axes = axes,
  .axis_name_dirs = { .nb = sizeof(axis_name_dirs)/sizeof(*axis_name_dirs), .values = axis_name_dirs },
  .fp_build_report = build_report,
  .fp_init_report = init_report,
};

void t300rsPc_init(void) __attribute__((constructor));
void t300rsPc_init(void)
{
  controller_register(C_TYPE_T300RS_PC, &controller);
}
