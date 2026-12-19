# Changelog

## 0.0.5

Smart Auto Frameskip, threaded companion rendering, Vulkan memory improvements for RG DS Plus, a redesigned Dashboard and keyboard, separate panel brightness, volume feedback, new control defaults and stability fixes. See the [release notes](https://github.com/artmanul7/easypsp/releases/tag/v0.0.5) and [performance measurements](bananaos/PERFORMANCE-0.0.5.md).

## 0.0.4

Dual-screen Dashboard and 11 game companions, per-edition aspect ratio downloads, handheld keyboard and input fixes. See the [release notes](https://github.com/artmanul7/easypsp/releases/tag/v0.0.4) for setup and credits.


## 0.0.2

- Support for the standard Anbernic RG DS on BananaOS.
- The installer fits the 640×480 panels of the RG DS and the 1024×768 panels of the RG DS Plus.
- The RG DS uses a smaller default menu scale (−5). The original RG DS Plus default and any manually selected UI scale are preserved.
- Restore defaults applies the EasyPSP button layout, including Square, Triangle, L, and R. Updates preserve custom mappings and saves.
- A controls guide appears once at first launch and stays available under Settings → System.

Thanks to Zinless for reporting and testing the RG DS changes and to HANHITSI for checking the default controls on the RG DS Plus.

## 0.0.1

First public version: PPSSPP 1.20.4 for the Anbernic RG DS Plus on BananaOS.

- Vulkan on the Mali G52 driver (Mali userspace driver + kernel module while a game runs, Panfrost back at exit).
- Picture on the top or bottom screen: own Vulkan swapchain on DRM/KMS (Settings → Graphics → EasyPSP → Screen);
  the other screen is switched off.
- Screen brightness: Settings → Graphics → EasyPSP, or Select + Up / Down in game.
- Buttons of the RG DS Plus mapped by position; Menu = emulator menu, Select + Menu = quit.
- Combos (two buttons) no longer also press their buttons alone.
- Swap D-Pad and analog stick (Settings → Controls), saved.
- Restart requests (graphics backend, screen) start a fresh process: Vulkan no longer falls back to OpenGL after a switch.
- Install with one file (`Install-EasyPSP.sh`), updates inside the emulator (Settings → System → EasyPSP).
