# lsfg-nx-x3

Lock a game to **20 real fps** and use **x3** frame generation to fill **60 fps**, on the **original Nintendo Switch** (Tegra X1).

Author: **Ninh Trần** · [Tiếng Việt](README.vi.md)

> This repository does not contain `Lossless.dll`, shaders taken from it, or game files. You need your own copy of Lossless Scaling.

## The idea

Heavy games on the Switch often cannot hold 30 fps. If the base rate drifts between 18 and 25 and is then doubled, frames do not line up with the 60 Hz screen and motion stutters.

Ninh Trần's idea: **lock the base rate at 20, then triple it.** Every real frame covers exactly 3 screen refreshes, as 1 real and 2 generated frames, so the pacing stays even.

It ran in the Bloodborne port for the Switch 1 on 30 December 2026. As of that date we know of no other Bloodborne build on this console that does this.

x3 frame generation already existed on the Switch in emulators such as NetherSX2_nx, Cemu and Dekopon. What this project contributes is the lock-to-20-then-triple approach for a heavy game running directly on the console, and the pacing that makes it work.

## Measurements

One Bloodborne run of about 5 minutes on a Switch V1, **overclocked** to CPU 1785 / GPU 921 / RAM 1600 MHz. Figures are from the game's log, averaged over 10 seconds:

| When | Base fps | Displayed fps | GPU time for frame generation |
|---|---|---|---|
| The game holds 20 | 20.0 | 60.0 | 5.1–8.7 ms |
| The game misses its pace | 18.1–19.8 | 45–57 | 5.1–7.5 ms |

- Input latency still follows the 20 fps base. Frame generation makes motion smoother, not the controls faster.
- Fast motion and on-screen text can smear.
- Only short runs have been measured with this setup.

## Contents

| Folder | Contents |
|---|---|
| `include/`, `src/` | shared library for adding LSFG to deko3d, Vulkan or OpenGL ports |
| `examples/bloodborne/` | the 20 fps lock and x3 pacing from the Bloodborne port |
| `test/`, `tools/` | tests and tools |
| `third_party/` | other people's code, under its own licences |

The integration guide is `HUONG_DAN.md`, in Vietnamese. Some paths there and in `tools/` still point to the development machine.

## Credits

- LSFG is the technology of [Lossless Scaling](https://store.steampowered.com/app/993090/Lossless_Scaling/) (THS).
- lsfg-vk: basis of the Vulkan backend.
- lsfg-deko3d, © 2026 PalindromicBreadLoaf: basis of the deko3d backend.
- renut (including KazekiKitten's light form of LSFG): the deko3d frame generation chain.
- [NetherSX2_nx](https://github.com/NaGaa95/NetherSX2_nx): the scheduler and Vulkan bridge, which use ideas from MAKO.

## Licence

Copyright (C) 2026 Ninh Trần, for the code written in this project.

GPL-3.0-or-later. Third-party parts keep their own licences.

## Copyright and disclaimer

- Code written in this project is copyright Ninh Trần. **Anyone reusing it must credit "Ninh Trần" with a link to https://github.com/galasat1/lsfg-nx-x3**, keep the [NOTICE](NOTICE) file and follow GPL-3.0 (additional terms under section 7b).
- Game names, art, sound, content and trademarks belong to their respective owners. This project is not affiliated with or endorsed by the game companies, Nintendo or Lossless Scaling.
- This repository does not provide games and does not support piracy. Use it only with a copy you legally own, and check the law where you live.
- The code is provided as is, **without any warranty**. Running homebrew or overclocking can cause freezes, data loss, hardware damage or account bans. You use it at your own risk; to the extent the law allows, the author is not liable for any resulting damage.
- If you are a rights holder and believe something should be removed, please open an issue.
