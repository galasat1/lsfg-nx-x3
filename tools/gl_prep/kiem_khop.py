"""Kiem cache GL khop cache Deko3D: moi pass trong manifest.bin (Deko3D) phai co r<resource_id>.glsl."""
import os, struct, sys
root = sys.argv[1] if len(sys.argv) > 1 else r"C:\port\tools\lsfg\the_sd\config\lsfg\Cache"
ok = True
for mode in ("Performance", "Quality"):
    m = open(os.path.join(root, "Deko3D", mode, "manifest.bin"), "rb").read()
    n = struct.unpack_from("<I", m, 120)[0]
    ids = [struct.unpack_from("<I", m, 168 + 96 * i)[0] for i in range(n)]
    gl = os.path.join(root, "GL", mode)
    miss = [i for i in ids if not os.path.exists(os.path.join(gl, "r%d.glsl" % i))]
    print(mode, "pass", n, "thieu", miss)
    ok &= not miss
print("KHOP" if ok else "KHONG KHOP")
