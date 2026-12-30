// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "lsfg_switch.h"
#include <cstring>
#include <sstream>
#include <string>

const LswConfig &lsw_cfg();
bool lsw_docked();
void lsw_logf_str(int level, const std::string &msg);

// Thay REXLOG_* cua renut: thay moi "{...}" bang tham so ke tiep.
namespace lsw_fmt {
inline void put(std::ostringstream &o, const char *f) { o << f; }
template <class T, class... A>
void put(std::ostringstream &o, const char *f, const T &v, const A &...a) {
  for (; *f; ++f) {
    if (*f == '{') {
      const char *e = std::strchr(f, '}');
      if (e) { o << v; put(o, e + 1, a...); return; }
    }
    o << *f;
  }
}
template <class... A>
std::string format(const char *f, const A &...a) { std::ostringstream o; put(o, f, a...); return o.str(); }
}  // namespace lsw_fmt

#define REXLOG_INFO(...) lsw_logf_str(1, lsw_fmt::format(__VA_ARGS__))
#define REXLOG_WARN(...) lsw_logf_str(2, lsw_fmt::format(__VA_ARGS__))
#define REXLOG_ERROR(...) lsw_logf_str(0, lsw_fmt::format(__VA_ARGS__))
