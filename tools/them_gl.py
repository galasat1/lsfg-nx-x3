L = "/mnt/c/port/tools/lsfg/lsfg_switch/"
h = open(L + "include/lsfg_switch.h", encoding="utf-8").read()
if "LSFG_SWITCH_GL" not in h:
    blk = """#ifdef LSFG_SWITCH_GL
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
uint32_t lsw_gl_generated_count(const LswGl *g);
void lsw_gl_reset(LswGl *g);
#endif

#ifdef __cplusplus
}
#endif
#endif /* LSFG_SWITCH_H */"""
    old = "#ifdef __cplusplus\n}\n#endif\n#endif /* LSFG_SWITCH_H */"
    assert h.count(old) == 1
    h = h.replace(old, blk)
    open(L + "include/lsfg_switch.h", "w", encoding="utf-8").write(h)
c = open(L + "CMakeLists.txt", encoding="utf-8").read()
if "LSFG_SWITCH_GL" not in c:
    c = c.replace('option(LSFG_SWITCH_VULKAN "nhanh Vulkan (Mesa NVK)" ON)',
                  'option(LSFG_SWITCH_VULKAN "nhanh Vulkan (Mesa NVK)" ON)\noption(LSFG_SWITCH_GL "nhanh OpenGL (Mesa, GL 4.3 / GLES 3.1)" ON)')
    c += """
if(LSFG_SWITCH_GL)
  if(NOT LSFG_SWITCH_DEKO3D)
    file(GLOB DK_SRC2 "${TP}/lsfg-deko3d/src/*.cpp")
    target_sources(lsfg_switch PRIVATE ${DK_SRC2})
    target_include_directories(lsfg_switch PRIVATE "${TP}/lsfg-deko3d/include")
  endif()
  target_sources(lsfg_switch PRIVATE src/gl_backend.cpp)
  target_compile_definitions(lsfg_switch PUBLIC LSFG_SWITCH_GL=1)
endif()
"""
    open(L + "CMakeLists.txt", "w", encoding="utf-8").write(c)
t = open(L + "test/main.cpp", encoding="utf-8").read()
if "lsw_gl_create" not in t:
    t = t.replace("  return 0;\n}", """  LswGl *gl = lsw_gl_create(1280, 720, err, sizeof err);
  if (gl) { lsw_gl_input_texture(gl); lsw_gl_run(gl); lsw_gl_ready(gl); lsw_gl_generated_texture(gl, 0); lsw_gl_reset(gl); lsw_gl_destroy(gl); }
  return 0;
}""")
    t = t.replace('extern "C" PFN_vkVoidFunction', 'extern "C" void *eglGetProcAddress(const char *) { return nullptr; }  // EGL cua port\nextern "C" PFN_vkVoidFunction')
    open(L + "test/main.cpp", "w", encoding="utf-8").write(t)
print("ok")
