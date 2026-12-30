/* SPDX-License-Identifier: GPL-3.0-or-later
 * lsfg_switch — thu vien chung LSFG (Lossless Scaling Frame Generation) cho moi port Switch.
 * Hai nhanh: deko3d (LSFG_SWITCH_DEKO3D) va Vulkan/NVK (LSFG_SWITCH_VULKAN). Mot file cau hinh chung tren the:
 *   sdmc:/config/lsfg/lsfg.ini   (xem lsfg.ini.mau)
 * Lossless.dll va shader cache do nguoi choi tu cung cap (sdmc:/config/lsfg/). Thu vien khong chua DLL. */
#ifndef LSFG_SWITCH_H
#define LSFG_SWITCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------- Cau hinh chung ---------------- */
typedef enum LswMode { LSW_MODE_FIXED = 0, LSW_MODE_ADAPTIVE = 1 } LswMode;

typedef struct LswConfig {
  bool enabled;            /* enabled = 0/1 (mac dinh 0) */
  LswMode mode;            /* mode = fixed | adaptive (mac dinh fixed) */
  uint32_t base_fps;       /* base_fps = 0 | 20 | 25 | 30 : fps goc port nen khoa (0 = de game tu chay); goi y cho port */
  uint32_t multiplier;     /* multiplier = 2..4 (Switch 1 60 Hz: thuc te 2) */
  uint32_t target_fps;     /* target_fps = 0 | 40..60 (adaptive; 0 = theo man hinh) */
  uint32_t flow;           /* flow = 2 | 4 (mau so flow scale; 4 = 1/4, nhe nhat) */
  bool performance;        /* performance = 1 (mang Performance) | 0 (Quality) */
  int height_handheld;     /* height_handheld = 0 | 360..1080 (deko3d: chieu cao generator; 0 = 720) */
  int height_docked;       /* height_docked   = 0 | 360..1080 */
  bool nhip;               /* LSW_NHIP: nhip = 1 (mac dinh) ve khung sinh dung vi tri no hien tren man 60 Hz | 0 = chia deu kieu cu */
  char shared_folder[256]; /* folder = sdmc:/config/lsfg */
  char port_folder[256];   /* thu muc rieng cua port (port dat bang lsw_set_port_folder) */
  char dll_path[320];      /* dll = <folder>/Lossless.dll */
  char vk_pipeline_cache[320]; /* vk_cache = <folder>/Cache/vk-pipeline-cache.bin */
  bool nhe;                /* GL: chuoi nhe 33/100 dispatch (30/12) */
  bool dot;                /* GL: chi cho giua cac dot (wave) */
} LswConfig;

/* Doc ini (NULL = sdmc:/config/lsfg/lsfg.ini). Thieu file / thieu khoa -> mac dinh. Tra 0 neu doc duoc file. */
int lsw_load_config(const char *ini_path);
const LswConfig *lsw_config(void);
void lsw_set_port_folder(const char *folder); /* vd "sdmc:/switch/shd-nx" (cache du phong <folder>/lsfg/Cache/...) */
void lsw_set_docked(bool docked);             /* port bao che do may (anh huong chieu cao generator deko3d) */
typedef void (*LswLogFn)(int level, const char *msg); /* level 0 loi, 1 thong tin, 2 canh bao */
void lsw_set_log(LswLogFn fn);                /* mac dinh: stderr */

/* ---------------- Bo dieu nhip (dung chung 2 nhanh) ----------------
 * Goi moi khung THAT truoc khi present. Tra so khung sinh nen hien (0..3) va thoi diem tuong doi (0..1) cua tung khung.
 * active=false: tat (passthrough). new_real_frame=true khi day la khung that moi. */
typedef struct LswPlan {
  uint32_t count;          /* so khung sinh (0 = chi hien khung that) */
  float timestamps[3];
  bool reset_history;      /* chain phai reset (giat, doi canh) */
  bool update_history;     /* co dua khung that nay vao lich su khong */
  bool passthrough;        /* game da gan tan so man: khong sinh */
} LswPlan;
LswPlan lsw_schedule(double now_sec, bool active, bool new_real_frame);
/* ---------------- Nhip (nhip.cpp, 24/12/2026) ----------------
 * bat 1 lan sau khi co cua so. Moi khung that: lsw_nhip_tinh(&plan) truoc khi chay chain (sua plan.timestamps);
 * ngay truoc MOI lan nop anh (swap / vkQueuePresentKHR): lsw_nhip_nhan(1, i) cho khung sinh i, lsw_nhip_nhan(0, 0) cho khung that;
 * trong wrap nwindowQueueBuffer cua port: lsw_nhip_nop(fence). Nhanh Vulkan tu lam 3 viec dau. bao = 1 dong log, xoa bo dem. */
int lsw_nhip_bat(void);
void lsw_nhip_tinh(LswPlan *p);
void lsw_nhip_nhan(int sinh, uint32_t idx);
void lsw_nhip_nop(const void *fence);
int lsw_nhip_bao(char *s, size_t n);
/* Port dua hinh o LUONG RIENG: chup ke hoach ngay sau lsw_nhip_tinh, roi luong dua hinh dan nhan kem ban chup do
   (neu dung lsw_nhip_nhan thi luc nop anh ke hoach da la cua khung sau). */
typedef struct LswVe { double tplan; float ts[3]; uint32_t cnt; } LswVe;
void lsw_nhip_chup(LswVe *v);
void lsw_nhip_nhan_ve(int sinh, uint32_t idx, const LswVe *v);
uint32_t lsw_generated_capacity(void); /* so anh sinh can cap phat */

#ifdef LSFG_SWITCH_DEKO3D
/* ---------------- Nhanh deko3d ----------------
 * Cach dung moi khung that (xem HUONG_DAN.md):
 *   1. chep/blit anh that vao lsw_dk_input(g)      (RGBA8, kich thuoc generator)
 *   2. lsw_dk_record(g, cmd)                        (ghi chain vao cmdbuf cua port, tren queue co compute)
 *   3. if (lsw_dk_ready(g)) hien lsw_dk_generated(g,0) truoc, roi khung that
 * Yeu cau: queue deko3d du compute jobs (>= 512), swapchain KHONG nen (blit vao anh nen co the treo GPU). */
#include <deko3d.h>
typedef struct LswDk LswDk;
LswDk *lsw_dk_create(DkDevice dev, uint32_t display_w, uint32_t display_h, char *err, size_t err_len);
void lsw_dk_destroy(LswDk *g);
uint32_t lsw_dk_width(const LswDk *g);
uint32_t lsw_dk_height(const LswDk *g);
const DkImage *lsw_dk_input(LswDk *g);
void lsw_dk_record(LswDk *g, DkCmdBuf cmd);   /* Begin + Dispatches + End, roi Advance */
void lsw_dk_timestamps(LswDk *g, const float *ts, uint32_t n); /* goi truoc lsw_dk_record */
bool lsw_dk_ready(const LswDk *g);            /* da qua warmup: Generated hop le */
const DkImage *lsw_dk_generated(LswDk *g, uint32_t i);
uint32_t lsw_dk_generated_count(const LswDk *g);
void lsw_dk_reset(LswDk *g);
#endif

#ifdef LSFG_SWITCH_VULKAN
/* ---------------- Nhanh Vulkan (Mesa NVK) ----------------
 * 1. Sau vkCreateSwapchainKHR: lsw_vk_create(...)   2. Thay vkQueuePresentKHR bang lsw_vk_present(...)
 * 3. Truoc khi huy/tao lai swapchain: lsw_vk_destroy(...). Chi 1 swapchain, RGBA8. */
#include <vulkan/vulkan_core.h>
typedef struct LswVk LswVk;
typedef struct LswVkCreateInfo {
  VkInstance instance;
  VkPhysicalDevice physical_device;
  VkDevice device;
  VkQueue queue;
  uint32_t queue_family_index;
  PFN_vkGetInstanceProcAddr get_instance_proc_addr;
  VkSwapchainKHR swapchain;
  VkExtent2D extent;
  const VkImage *swapchain_images;
  uint32_t swapchain_image_count;
} LswVkCreateInfo;
LswVk *lsw_vk_create(const LswVkCreateInfo *info); /* NULL neu tat / thieu DLL / loi */
void lsw_vk_destroy(LswVk *v);
/* Thay vkQueuePresentKHR. present_fn = ham present goc (dung khi khong sinh khung). */
/* Tong so khung LSFG da dua ra man hinh tu luc chay (cong vao bo dem FPS cua port de overlay bao fps hien thi). */
uint64_t lsw_extra_presented(void);
/* Thong ke cong don tu luc chay: calls = so lan present that qua LSFG; passthrough = lan khong sinh (fps goc lech base,
   game gan tan so man...); generated_ok = lan sinh thanh cong; extra_shown = khung sinh da hien; fallback = bridge loi -> present thuong. */
typedef struct LswVkStats { uint64_t calls, passthrough, generated_ok, extra_shown, fallback; } LswVkStats;
void lsw_vk_stats(LswVkStats *s);
VkResult lsw_vk_present(LswVk *v, VkQueue queue, const VkPresentInfoKHR *info, PFN_vkQueuePresentKHR present_fn);
/* SHD_LSW_KHOA: neu port giu 1 mutex cho VkQueue trong luc goi lsw_vk_present, dua lock/unlock vao day;
   thu vien se NHA khoa trong luc cho (xin anh trong, cho fence) de luong khac van submit duoc. */
typedef void (*LswLockFn)(void *user);
void lsw_vk_set_queue_lock(LswLockFn lock, LswLockFn unlock, void *user);
/* Thoi gian cong don (ns) tu luc chay: [0] xin anh, [1] cho fence slot, [2] vkQueuePresent, [3] ca lsw_vk_present. */
void lsw_vk_timing(uint64_t ns_out[4]);
#endif

#ifdef LSFG_SWITCH_GL
/* ---------------- Nhanh OpenGL (port GL/GLES: Code Veronica, port PS1/PS2 decomp...) ----------------
 * Can context GL >= 4.3 (hoac GLES >= 3.1) dang hien hanh tren thread goi; ham GL nap qua eglGetProcAddress.
 * Can ca Cache/Deko3D (do thi) va Cache/GL (GLSL, tao bang tools/gl_prep tren PC) trong sdmc:/config/lsfg/.
 * Moi khung that: blit/copy anh that vao lsw_gl_input_texture() -> lsw_gl_run() -> neu lsw_gl_ready(): ve
 * lsw_gl_generated_texture(g,0) len man truoc, roi khung that (nhip theo lsw_schedule). */
typedef struct LswGl LswGl;
LswGl *lsw_gl_create(uint32_t display_w, uint32_t display_h, char *err, size_t err_len);
void lsw_gl_destroy(LswGl *g);
uint32_t lsw_gl_width(const LswGl *g);
uint32_t lsw_gl_height(const LswGl *g);
unsigned lsw_gl_input_texture(LswGl *g);           /* GL texture name, RGBA8 */
void lsw_gl_run(LswGl *g);
bool lsw_gl_ready(const LswGl *g);
unsigned lsw_gl_generated_texture(LswGl *g, uint32_t i);
void lsw_gl_timestamps(LswGl *g, const float *ts, uint32_t n); /* goi truoc lsw_gl_run */
uint32_t lsw_gl_generated_count(const LswGl *g);
void lsw_gl_reset(LswGl *g);
#endif

#ifdef __cplusplus
}
#endif
#endif /* LSFG_SWITCH_H */
