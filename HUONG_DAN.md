# lsfg_switch — ghép LSFG vào một port Switch (đọc trước khi ghép)

Thư viện chung, 1 bộ hàm C (`include/lsfg_switch.h`), 2 nhánh: deko3d và Vulkan (Mesa NVK). Cấu hình chung trên thẻ: `sdmc:/config/lsfg/lsfg.ini` (mẫu `lsfg.ini.mau`). Lossless.dll + cache: `C:\port\tools\lsfg\the_sd\` chép vào gốc thẻ.

## Build
- Trong port (CMake): `add_subdirectory(C:/port/tools/lsfg/lsfg_switch lsfg_switch)` (WSL: `/mnt/c/port/tools/lsfg/lsfg_switch`) → `target_link_libraries(<game> PRIVATE lsfg_switch)`. Tắt nhánh không dùng: `-DLSFG_SWITCH_VULKAN=OFF` hoặc `-DLSFG_SWITCH_DEKO3D=OFF`.
- Port Makefile (devkitPro thường): build lib riêng (`tools/cap_nhat_va_build.sh` → `~/lsfg_switch_build/liblsfg_switch.a`), thêm `-I.../include -DLSFG_SWITCH_DEKO3D=1` (hoặc `_VULKAN=1 -DUSE_VULKAN=1`) và `-llsfg_switch`.
- Cập nhật mã gốc (renut base, NetherSX2) rồi build + thử link: `tools/cap_nhat_va_build.sh`, `tools/thu_link.sh`.
- Khi bắt đầu chương trình: `lsw_set_port_folder("sdmc:/switch/<port>"); lsw_load_config(NULL);` và báo dock/handheld bằng `lsw_set_docked()`.

## Họ Vulkan (Downpour, Cold Fear NX…) — ~30 dòng
1. Sau `vkCreateSwapchainKHR`: lấy danh sách ảnh swapchain → `LswVk *v = lsw_vk_create(&info)` (instance, physical_device, device, queue, family, vkGetInstanceProcAddr, swapchain, extent, images). NULL = tắt/thiếu DLL → chạy như cũ.
2. Thay mọi `vkQueuePresentKHR(q, &pi)` bằng `lsw_vk_present(v, q, &pi, vkQueuePresentKHR)`.
3. Trước khi huỷ / tạo lại swapchain: `lsw_vk_destroy(v)`.
- Điều kiện: 1 swapchain, ảnh RGBA8 (không HDR), cùng VkQueue. Pipeline cache ghi `sdmc:/config/lsfg/Cache/vk-pipeline-cache.bin` (lần đầu chậm).
- Downpour: chỗ present là `Present()` trong `shd/src/native_p2/p2_native_system.cpp` + `vkQueuePresentKHR` trong `patches/rexglue-sdk-masseffect-nx.patch`; khoá gốc 20: `p2_min_frame_vblanks = 3` trong shd.toml.
- Mẫu đầy đủ: NetherSX2_nx `source/hooks/vk.c` (vkQueuePresentKHR_shim).

## Họ deko3d (SH3, Homecoming, port Renut, Ounce2NX runtime) — ~60–100 dòng
Mỗi khung thật, trên queue có compute (thread sở hữu queue):
1. Lần đầu / đổi độ phân giải: `LswDk *g = lsw_dk_create(device, display_w, display_h, err, sizeof err)`.
2. `LswPlan p = lsw_schedule(thời_gian_giây, true, true);` — `p.passthrough` hoặc `!p.update_history` → present như cũ; `p.reset_history` → `lsw_dk_reset(g)`.
3. Blit khung thật (RGBA8) vào `lsw_dk_input(g)` (kích thước `lsw_dk_width/height`).
4. `lsw_dk_record(g, cmdbuf)` → submit.
5. Nếu `lsw_dk_ready(g)` và `p.count > 0`: present `lsw_dk_generated(g, 0)` (blit lên ảnh swapchain) TRƯỚC, đợi khoảng nửa nhịp khung thật, rồi present khung thật. Nhịp: xem mẫu renut `lib\deko3d\mau_tich_hop\lsfg_present.cpp` (PresentWorker, hold_ns 1/20 s ở base 20).
- Bắt buộc: queue deko3d có ≥ 512 compute jobs (`DkQueueMaker.maxConcurrentComputeJobs`); swapchain KHÔNG nén (blit vào ảnh nén có thể treo GPU); ảnh trong ≤ 128 MiB; cache DKSH ở `sdmc:/config/lsfg/Cache/Deko3D/{Performance,Quality}` hoặc `<port>/lsfg/Cache/...`.
- Lỗi đã biết ở port khác: `std::thread` detach crash 2345-0104 → dùng thread libnx; vẽ thẳng vào ảnh swapchain fatal 2359-0001.

## Họ OpenGL (Code Veronica, port PS1/PS2 decomp GL/GLES)
1. Port phải tạo context GL ≥ 4.3 (hoặc GLES ≥ 3.1) — sửa version khi tạo EGL context nếu đang GL 3.
2. `LswGl *g = lsw_gl_create(w, h, err, sizeof err)` trên thread có context.
3. Mỗi khung thật, trước eglSwapBuffers: blit khung thật vào `lsw_gl_input_texture(g)` (glBlitFramebuffer qua FBO tạm), `lsw_gl_run(g)`; nếu `lsw_gl_ready(g)` và `lsw_schedule().count > 0`: vẽ `lsw_gl_generated_texture(g,0)` lên backbuffer → swap → vẽ lại khung thật → swap (nhịp: giữ ~nửa khoảng khung thật giữa 2 lần swap).
4. Lưu/khôi phục state GL của game quanh các bước trên (mẫu: SaltyNX `LogoGL.cpp` save/restore).
- Cần `Cache/GL` (tạo bằng `tools/gl_prep/build_prep.sh` từ Lossless.dll) + `Cache/Deko3D` trên thẻ.

## Không hỗ trợ (hiện tại)
- Game Switch gốc (không phải port): cần hook hệ thống, không làm.

## Giấy phép
GPL-3.0-or-later (lsfg-deko3d, lsfg-vk, NetherSX2 bridge/scheduler, phần FrameGen của renut base). Port dùng phải tương thích GPL. Thư viện không chứa Lossless.dll.

## Bat buoc khi ghep vao port moi (bai hoc Downpour 20/12/2026)
- Log dem moi 10 s bang `lsw_vk_stats()` (khung that, LSFG hien, dung ngoai, loi) -> quyet dinh bang so, khong doan.
- Status Monitor (ban sua, muc FPS Counter hien "that/hien thi"): port phai ghi khoi SaltyNX NX-FPS nhu sau:
  truong FPS moi giay = khung that; FPSticks[] = nhip ca khung LSFG (chia khoang thoi gian cho 1 + `lsw_extra_presented()` moi).
  Mau: shd-nx `switch_saltynx.cpp` ham Beat (ports\shd\va_lsfg_shd.py).
- Game Switch goc qua SaltyNX: NX-FPS dem moi lan present -> ca hai truong bang nhau -> chi hien 1 so.

## Bộ tính nhịp (24/12/2026) - BẮT BUỘC khi ghép port mới
- `src/nhip.cpp` là INTERFACE source: biên dịch thẳng vào file chạy, thay `nwindowGetDefault/__nx_win_init/__nx_win_exit` của libnx. Port phải có đường dẫn libnx + C++20 cho file này.
- Vulkan: thư viện tự gọi; port chỉ cần móc `nwindowQueueBuffer` (`-Wl,--wrap=nwindowQueueBuffer` hoặc NVK gọi `lsw_nhip_nop`). GL: `lsw_nhip_bat()` sau khi tạo; mỗi khung `lsw_nhip_tinh(&p)` -> `lsw_gl_timestamps` -> `lsw_gl_run`; trước mỗi swap `lsw_nhip_nhan(1 nếu khung sinh, 0 nếu khung thật, 0)`; 10 s một lần `lsw_nhip_bao`.
- Mẫu GL: `ports/sh12/lsfg_sh12.c`, `ports/cv/lsfg_cv.c`. Mẫu Vulkan: `ports/coldfear`, `ports/shd`.
- Đọc log: "lệch vị trí khung sinh X ms (cách cũ Y ms)" - X phải nhỏ hơn Y rõ, hoặc cả hai ~0.

