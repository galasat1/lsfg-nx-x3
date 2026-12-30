// dk_lsfg_bb.h : LSFG cho Bloodborne, xem dk_lsfg_bb.cpp
#pragma once
#include <deko3d.h>
#include <stdint.h>
int dkl_wanted(void);                                                                          // lsfg.ini / BB_LSFG bat
int dkl_start(DkDevice dev, uint32_t w, uint32_t h, DkImage const* const* real, uint32_t n);   // 1: tu day no giu cua so
uint32_t dkl_begin(DkQueue game);                                                              // o (anh cua real) de chep khung ke tiep
void dkl_give(DkQueue game, uint32_t slot);
unsigned long long dkl_shown(void);                                                            // tong khung sinh da hien
void dkl_khung(uint32_t w, uint32_t h);                                                          // dem_fps.cpp: moi khung that
