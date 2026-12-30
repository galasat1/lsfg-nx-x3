# lsfg-nx-x3

Khoá game ở **20 fps gốc**, sinh khung **x3** để hiện đủ **60 fps**, trên **Nintendo Switch đời đầu** (Tegra X1).

Tác giả: **Ninh Trần** · [English](README.md)

> Kho này không có `Lossless.dll`, shader lấy từ nó hay file game. Bạn cần bản Lossless Scaling của riêng mình.

## Ý tưởng

Game nặng trên Switch thường không giữ nổi 30 fps. Để fps gốc trôi 18–25 rồi nhân đôi thì hình không khớp nhịp màn hình 60 Hz nên bị giật.

Ý tưởng của Ninh Trần: **khoá hẳn fps gốc ở 20, rồi nhân 3.** Mỗi khung thật chiếm đúng 3 nhịp màn hình, gồm 1 khung thật và 2 khung sinh, nên nhịp luôn đều.

Đã chạy được trong bản Bloodborne cho Switch 1 ngày 30/12/2026. Tới ngày đó chúng tôi chưa thấy bản Bloodborne nào khác trên máy này làm vậy.

Sinh khung x3 đã có trên Switch từ trước, trong các trình giả lập như NetherSX2_nx, Cemu và Dekopon. Phần của dự án này là cách khoá 20 rồi nhân 3 cho một game nặng chạy thẳng trên máy, cùng phần chia nhịp để làm được điều đó.

## Số đo

Một lượt chạy Bloodborne khoảng 5 phút trên Switch V1, **có ép xung** CPU 1785 / GPU 921 / RAM 1600 MHz. Số lấy từ log của game, trung bình mỗi 10 giây:

| Lúc | fps gốc | fps hiển thị | GPU cho sinh khung |
|---|---|---|---|
| Game giữ được 20 | 20,0 | 60,0 | 5,1–8,7 ms |
| Game hụt nhịp | 18,1–19,8 | 45–57 | 5,1–7,5 ms |

- Độ trễ bấm nút vẫn theo 20 fps gốc. Sinh khung làm hình mượt hơn, không làm game phản hồi nhanh hơn.
- Chuyển động nhanh và chữ trên màn hình có thể bị nhoè.
- Mới đo ngắn, chưa thử chơi dài với cấu hình này.

## Trong kho có gì

| Thư mục | Nội dung |
|---|---|
| `include/`, `src/` | Thư viện dùng chung, ghép LSFG vào port deko3d, Vulkan hoặc OpenGL |
| `examples/bloodborne/` | Phần khoá 20 và chia nhịp x3 của bản Bloodborne |
| `test/`, `tools/` | Bài thử và công cụ |
| `third_party/` | Mã của người khác, giữ giấy phép riêng |

Cách ghép vào game: `HUONG_DAN.md`. Vài đường dẫn trong đó và trong `tools/` vẫn là của máy phát triển.

## Ghi công

- LSFG là công nghệ của [Lossless Scaling](https://store.steampowered.com/app/993090/Lossless_Scaling/) (THS).
- lsfg-vk: nền của nhánh Vulkan.
- lsfg-deko3d, © 2026 PalindromicBreadLoaf: nền của nhánh deko3d.
- renut (gồm bản LSFG nhẹ của KazekiKitten): chuỗi sinh khung deko3d.
- [NetherSX2_nx](https://github.com/NaGaa95/NetherSX2_nx): bộ chia lịch và cầu nối Vulkan, có dùng ý tưởng từ MAKO.

## Giấy phép

Copyright (C) 2026 Ninh Trần, cho phần mã của dự án này.

GPL-3.0-or-later. Phần của bên thứ ba giữ giấy phép riêng.

## Bản quyền và miễn trừ trách nhiệm

- Phần mã do dự án này viết thuộc bản quyền của Ninh Trần. **Ai dùng lại phần mã này đều phải ghi danh "Ninh Trần" kèm link https://github.com/galasat1/lsfg-nx-x3**, giữ tệp [NOTICE](NOTICE) và tuân theo GPL-3.0 (điều khoản bổ sung theo mục 7b).
- Tên game, hình ảnh, âm thanh, nội dung và nhãn hiệu thuộc về chủ sở hữu tương ứng. Dự án không liên kết và không được bảo trợ bởi các hãng game, Nintendo hay Lossless Scaling.
- Kho này không cung cấp game và không ủng hộ vi phạm bản quyền. Chỉ dùng với bản game bạn sở hữu hợp pháp, và tự kiểm tra luật nơi bạn sống.
- Mã được cung cấp nguyên trạng, **không có bất kỳ bảo hành nào**. Chạy homebrew hoặc ép xung có thể gây treo máy, mất dữ liệu, hỏng máy hoặc bị khoá tài khoản. Bạn tự chịu rủi ro; trong phạm vi luật cho phép, tác giả không chịu trách nhiệm về thiệt hại phát sinh.
- Nếu bạn là chủ bản quyền và thấy nội dung cần gỡ, hãy mở Issue để được xem xét.
