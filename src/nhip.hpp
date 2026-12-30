// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>
namespace lsw_nhip {
struct Stats { uint32_t real = 0, gen = 0, hist[8] = {}; double period_sum = 0, err_new = 0, err_old = 0; };
struct Model {
  bool enabled = true, locked = false;
  double T = 1.0 / 60.0, phase = 0, base = 0, last_vs = 0;
  int bad = 0;
  double lag = 0; uint32_t n_lag = 0;           // tu luc len ke hoach -> GPU xong khung sinh dau
  double last_v = -1, last_real_v = -1;         // nhip man hinh cua anh / anh that gan nhat
  double done_plan = -1, pred_real_v = -1;      // ke hoach cua khung that xong gan nhat; cho du doan cua khung that thuoc ke hoach truoc
  // hai cach doan luc GPU xong khung sinh: A = luc len ke hoach + tre; B = lan xong truoc + k chu ky. Dung cach dang sai it hon
  struct Ke { double t = -1, a = 0, b = 0; uint32_t so = 0; } ke[8];
  uint32_t so = 0, so_xong = 0; double tf_truoc = -1, ck = 0, sai_a = 0, sai_b = 0; uint32_t n_ck = 0, dung_b = 0, dung = 0;
  double plan_t = 0; uint32_t plan_count = 0; float ts_used[3] = {};
  double pend_v[3] = {}; float pend_t[3] = {}, pend_u[3] = {}; uint32_t pend = 0;
  Stats st;
  double V(double t) const;
  void Vsync(double t);
  void Plan(double now, uint32_t count, float* ts);
  void Done(int kind, double tplan, const float* used, uint32_t idx, uint32_t cnt, double tf);
};
}  // namespace lsw_nhip
