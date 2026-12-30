// thu_nhe.cpp - chay THAT gl_backend tren PC (EGL surfaceless, llvmpipe): <ini> <thu muc khung .rgb> <so khung> <ra.rgb>
// Nap khung 0,2,4.. (khung that), xuat khung sinh ung voi 1,3,5.. de so voi su that. 960x540.
#include "lsfg_switch.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>
static void lg(int m, const char *s) { fprintf(stderr, "[%d] %s\n", m, s); }
int main(int c, char **v) {
  if (c < 5) return 2;
  auto gp = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
  EGLDisplay d = gp(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
  eglInitialize(d, nullptr, nullptr); eglBindAPI(EGL_OPENGL_API);
  const EGLint a[] = {EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 3, EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE};
  EGLContext x = eglCreateContext(d, EGL_NO_CONFIG_KHR, EGL_NO_CONTEXT, a);
  if (!x || !eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, x)) { fprintf(stderr, "EGL loi\n"); return 3; }
  lsw_set_log(lg); if (lsw_load_config(v[1])) { fprintf(stderr, "ini loi\n"); return 4; }
  char e[512] = ""; LswGl *g = lsw_gl_create(960, 540, e, sizeof e);
  if (!g) { fprintf(stderr, "tao loi: %s\n", e); return 5; }
  const int W = lsw_gl_width(g), H = lsw_gl_height(g), n = atoi(v[3]); std::vector<unsigned char> b(W * H * 4);
  FILE *o = fopen(v[4], "wb"); double ms = 0; int k = 0;
  for (int i = 0; i < n; i += 2) {
    char t[600]; snprintf(t, sizeof t, "%s/%03d.rgba", v[2], i); FILE *f = fopen(t, "rb");
    if (!f || fread(b.data(), 1, b.size(), f) != b.size()) { fprintf(stderr, "thieu %s\n", t); return 6; } fclose(f);
    glBindTexture(GL_TEXTURE_2D, lsw_gl_input_texture(g)); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, b.data());
    float ts = .5f; lsw_gl_timestamps(g, &ts, 1); glFinish();
    auto t0 = std::chrono::steady_clock::now(); lsw_gl_run(g); glFinish();
    ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); k++;
    glBindTexture(GL_TEXTURE_2D, lsw_gl_generated_texture(g, 0)); glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, b.data());
    int r = lsw_gl_ready(g); fwrite(&r, 4, 1, o); fwrite(b.data(), 1, b.size(), o);
  }
  fclose(o); fprintf(stderr, "GL loi 0x%x | llvmpipe %.1f ms/khung\n", glGetError(), ms / k); return 0;
}
