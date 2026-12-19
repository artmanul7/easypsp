<p align="center"><img src="media/easypsp-logo.png" width="180" alt="EasyPSP logo"></p>

<h1 align="center">EasyPSP 0.0.5</h1>

**English** · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

**Play PSP games on the Anbernic RG DS and RG DS Plus with BananaOS.** EasyPSP is based on [PPSSPP 2.0](https://github.com/hrydgard/ppsspp). Use either screen for the game and the other for touch controls, a live map or battle stats. Supported editions can fill a **4:3** screen using patches downloaded inside EasyPSP.

[Release notes](https://github.com/artmanul7/easypsp/releases/tag/v0.0.5) · [Installer](https://github.com/artmanul7/easypsp/releases/download/v0.0.5/Install-EasyPSP.sh) · [Performance tests](https://github.com/artmanul7/easypsp/blob/v0.0.5/bananaos/PERFORMANCE-0.0.5.md) · [Source code](https://github.com/artmanul7/easypsp/tree/v0.0.5) · [Report a problem](https://github.com/artmanul7/easypsp/issues)

## Install or update

Both models use the same package. It requires 64-bit ARM BananaOS with kernel `7.2.7-banana` for the bundled Mali GPU module.

- **New installation** — connect to Wi-Fi, install EasyPSP from the BananaOS Store if listed, then open **Apps → EasyPSP**.
- **Manual installation** — copy [Install-EasyPSP.sh](https://github.com/artmanul7/easypsp/releases/download/v0.0.5/Install-EasyPSP.sh) to `BANANA/store/tiles` and run **Apps → Install-EasyPSP** with Wi-Fi on. When it finishes, open **Apps → EasyPSP**.
- **Games** — put your own `.iso`, `.cso` or `.chd` images in `BANANA/roms/psp`. On the handheld, browse to `/data/roms/psp`.
- **Updating** — save in-game first. Open **Settings → System → EasyPSP → Check for updates**, choose **Install the new version**, then **Restart EasyPSP**. Stable updates reuse your settings, controls and saves. Save states may vary in compatibility.

## Two screens in action

<p align="center">
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/jeanne-darc.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/jeanne-darc.png" width="32%" alt="Jeanne d’Arc in 4:3 above ally and enemy stats"></a>
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/gta-lcs.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/gta-lcs.png" width="28%" alt="GTA Liberty City Stories above the live map"></a>
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/ghost-of-sparta.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/ghost-of-sparta.png" width="36%" alt="God of War with the dark Dashboard"></a>
</p>

**Jeanne d’Arc** and **GTA: Liberty City Stories** run in 4:3 with battle stats and a live map below. The GTA photo predates 0.0.5, which removed the yellow trail. **God of War: Ghost of Sparta** keeps the original PSP widescreen view with the Dashboard underneath.

<p align="center">
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/dashboard-light.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/dashboard-light.png" width="48%" alt="Light Dashboard for The Sims 2"></a>
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/lumines.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/lumines.png" width="48%" alt="Lumines block preview and score"></a>
</p>

The light **Dashboard** with The Sims 2 and the **Lumines** companion showing the next three blocks. Both previews use the 0.0.5 renderer on PC with sample data. Select an image for full size.

## Set up the second screen

Open **Settings → Duo and Aspect Ratio**.

- **Screen** selects the game display. Save before confirming the restart. Adjust **Top screen brightness** and **Bottom screen brightness** independently. Choose **System** to follow BananaOS.
- **Second screen view** sets the default for all games. **Dashboard** offers pause, fast-forward, save slots, load and other controls. **Game companion** shows game-specific information for supported editions. Switch views in the pause menu for the current session.
- **How Duo Works** lists all 11 supported games, disc IDs and revisions. Other editions use the Dashboard. On RG DS Plus the top screen is view-only. Keep the Dashboard on the bottom for touch controls.
- Turn off **Use second screen** to use one display. The on-screen keyboard for EasyPSP text fields then opens on the game screen.

## Play in 4:3

1. Open your games folder. Go to **Settings → Duo and Aspect Ratio → Find aspect ratio patches**. Scan your library and download matching patches. **AR ↓** means available to download. **AR ✓** means ready offline.
2. Select **Global Aspect Ratio** or override it for one game under **Game info → Aspect ratio**. Choose **Original PSP (16:9)** to restore widescreen.
3. Patches require cheats. Other enabled cheats can also run, so check for conflicting camera codes. RetroAchievements Hardcore blocks cheats. **Remove all aspect ratio patches** clears downloaded mods and keeps your saves.

See **How Duo Works** and **How Aspect Ratios Work** at the bottom of the Duo settings for setup details.

## Controls

| Default control | Action |
|---|---|
| Menu (F) | Open the pause menu |
| Select + Menu | Exit to BananaOS |
| Select + D-pad Up / Down | Adjust game-screen brightness |
| R2 | Fast-forward |
| L2 | Rewind when recording is enabled |

Hold Select first for shortcuts. Remap buttons under **Settings → Controls → Control mapping**. **Fast Fwd** in the Duo settings offers **Toggle** and **Hold**. Rewind recording is off by default to save memory. Set **Settings → General → Rewind Snapshot Interval** to start recording.

## Performance on RG DS Plus

**Smart Auto Frameskip** is enabled on fresh profiles. It waits for sustained speed below 90%, skips at most one frame in a row and stops after recovery. The game can keep time and audio can improve even when fewer frames are displayed. If motion looks uneven or effects flicker, try disabling it under **Settings → Graphics → Speed Hacks**. Standard Auto is also available.

| Scene | 0.0.4 | 0.0.5 · old settings | 0.0.5 · new defaults + Smart |
|---|---:|---:|---:|
| GTA LCS · driving + map | 23.7% / 7.23 | 100.0% / 30.04 | 100.0% / 30.04 |
| GTA LCS · stationary + map | 100.0% / 29.95 | 100.0% / 29.95 | 100.0% / 29.95 |
| WipEout Pure · companion | 62.8% / 37.54 | 76.8% / 46.0 | 100.0% / 34.25 |
| God of War: Ghost of Sparta · Dashboard | 86.0% / 51.36 | 87.6% / 52.18 | 99.4% / 44.45 |

Each cell shows **game speed / displayed FPS**. These short tests used BananaOS 0.8.1, Vulkan 1×, both screens and a separate warm shader cache per variant. In the driving scene peak process RAM fell from 476 to 333 MiB. The [full report](https://github.com/artmanul7/easypsp/blob/v0.0.5/bananaos/PERFORMANCE-0.0.5.md) includes second-screen-off tests, memory use and trade-offs. [Download the CSV](https://raw.githubusercontent.com/artmanul7/easypsp/v0.0.5/bananaos/benchmarks-0.0.5.csv).

RG DS Plus has 1 GB of RAM and two 1024×768 displays. RG DS has 3 GB and two 640×480 displays. The table covers Plus only. For demanding games, start at 1× and try Dashboard or a single screen. Experimental 0.75× and 0.5× resolutions may affect image quality.

## Help and development

For [bug reports](https://github.com/artmanul7/easypsp/issues), include the handheld, BananaOS version, game ID and revision from **Game info**, second-screen mode and steps to reproduce. A photo of the error screen helps. Logs are in `/data/banana/easypsp/userdata/logs`.

Back up `/data/banana/easypsp/userdata` before removing EasyPSP. Deleting `/data/banana/easypsp` also deletes your saves. The launcher tile is `/data/store/tiles/EasyPSP.sh`.

For ports and contributions use the [0.0.5 source](https://github.com/artmanul7/easypsp/tree/v0.0.5) and [source archive](https://github.com/artmanul7/easypsp/releases/download/v0.0.5/easypsp-0.0.5-gpl-sources.tar.gz). This repository’s default branch contains older code. The [original technical notes](docs/TECHNICAL.md) and [build notes](docs/BUILDING.md) describe that earlier version. EasyPSP uses the bundled Mali Vulkan driver while running and restores Panfrost on exit.

## Porting EasyPSP to other handhelds

These 28 models come from the [EasyCast porting list](https://github.com/artmanul7/easycast/blob/5b5982c1a944b2e35f7f189901ffd47ee6c14c28/README.md#porting-easycast). **EasyPSP has not been tested on them.** They are candidates for developers exploring a port. The RG DS package targets only RG DS and RG DS Plus. Check the SoC on your hardware revision, kernel module, Vulkan driver, display layout, input mappings and available RAM. Single-screen ports also need a way to disable Duo.

**RK3566**

- **Anbernic** — RG353M, RG353P, RG353PS, RG353V, RG353VS, RG503, RG ARC-D, RG ARC-S
- **Powkiddy** — RGB10 Max 3, RGB20 Pro, RGB20SX, RGB30, RK2023, X35H, X35S, X55
- **MINILOONG** — Pocket 1
- **Miyoo** — Flip
- **Game Kiddy** — GKD Mini Plus, GKD Mini Plus Classic
- **GameMT** — E5 Plus, E6 Plus
- **Game Console** — R40S, R46S

**RK3562**

- **AISLPC** — RG52 MINI, Pocket AIS, RG43H PRO, RG43V PRO

## Credits and licensing

- [PPSSPP](https://github.com/hrydgard/ppsspp) by Henrik Rydgård and contributors ([original README](README-ppsspp.md)). EasyPSP is distributed under [GPL-2.0 or later](LICENSE.TXT). The bundled Mali userspace driver from [ROCKNIX/libmali](https://github.com/ROCKNIX/libmali) is covered by its own EULA in the package.
- [PPSSPP Duo](https://github.com/mkaflowski/PPSSPP-Duo) provided companion designs and game data readers. [PPSSPP Aspect Ratio Mods](https://github.com/MarsInsanity/PPSSPP-Aspect-Ratio-Mods) provides the downloadable patches. [Peel-3DS](https://github.com/xjchan/Peel-3DS) inspired Smart Auto Frameskip.
- [BananaOS](https://github.com/Bananalinux/BananaLinux) · [EasyCast for Dreamcast](https://github.com/artmanul7/easycast)

Thank you to the BananaOS community for testing and reporting problems. EasyPSP is an independent fan project developed with AI assistance. It is not affiliated with Sony.
