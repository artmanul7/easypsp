# EasyPSP 0.0.5 for BananaOS

This update brings a faster second screen, lower memory use on RG DS Plus, a redesigned Dashboard and keyboard, and **Smart Auto Frameskip**. The biggest change we measured was in **GTA: Liberty City Stories**. Driving with the live map on RG DS Plus went from **7.2 to 30.0 displayed FPS**, even with frame skipping off. Standing still, both versions already reached 30 FPS.

This is the stable update for **Anbernic RG DS and RG DS Plus**, based on PPSSPP 2.0. The numbers below are from **RG DS Plus**. The two handhelds have different memory limits and displays.

## Two screens in action

<p align="center">
  <a href="bananaos/gallery/jeanne-darc.png"><img src="bananaos/gallery/jeanne-darc.png" width="32%" alt="Jeanne d’Arc in 4:3 above a panel showing ally and enemy HP and MP"></a>
  <a href="bananaos/gallery/gta-lcs.png"><img src="bananaos/gallery/gta-lcs.png" width="28%" alt="GTA Liberty City Stories in 4:3 with a full map on the lower screen"></a>
  <a href="bananaos/gallery/ghost-of-sparta.png"><img src="bananaos/gallery/ghost-of-sparta.png" width="36%" alt="God of War Ghost of Sparta in widescreen above the dark Dashboard"></a>
</p>

**Jeanne d’Arc** and **GTA: Liberty City Stories** fill the top screen in **4:3**. The second screen shows battle stats or a live map. **God of War: Ghost of Sparta** keeps the original PSP widescreen view with the **Dashboard** below. The GTA photo shows an earlier build. Version 0.0.5 removed the yellow trail.

<p align="center">
  <a href="bananaos/gallery/dashboard-light.png"><img src="bananaos/gallery/dashboard-light.png" width="48%" alt="Light Dashboard showing The Sims 2 artwork and touch controls"></a>
  <a href="bananaos/gallery/lumines.png"><img src="bananaos/gallery/lumines.png" width="48%" alt="Lumines companion showing the next three blocks, score, timer and board fill"></a>
</p>

**The Sims 2** shows the light Dashboard with touch controls. **Lumines** shows the next three blocks and the score. These two examples were rendered on PC using the 0.0.5 second-screen code and sample data.

Open **Settings → Duo and Aspect Ratio** to choose a second-screen view or find 4:3 patches for supported editions. Select any image to see it full size.

## Install or update

- **Already installed?** Make an in-game save, connect to Wi-Fi and open **Settings → System → EasyPSP → Check for updates**. Choose **Install the new version**, then **Restart EasyPSP**. Keep using the regular EasyPSP tile.
- **First install** — download [Install-EasyPSP.sh](https://github.com/artmanul7/easypsp/releases/download/v0.0.5/Install-EasyPSP.sh), copy it to `BANANA/store/tiles`, connect to Wi-Fi and run **Apps → Install-EasyPSP**. Then open **Apps → EasyPSP**. Put your PSP games in `BANANA/roms/psp`. The bundled GPU module requires kernel `7.2.7-banana`.
- Stable updates reuse `/data/banana/easypsp/userdata`. The 0.0.4 updater preserved settings, remapped controls, in-game saves and save-state files in an isolated PC upgrade test. Save states may vary in compatibility. If you have an older profile, check your settings before comparing performance.

## Smart Auto Frameskip

Go to **Settings → Graphics → Speed Hacks → Smart Auto Frameskip**. It is on by default for a fresh BananaOS profile. Existing manual or standard automatic frameskip settings take precedence. Turn Smart off to disable frame skipping, or choose PPSSPP's standard Auto Frameskip. You can also use per-game settings.

Standard Auto can skip a frame as soon as the emulator falls behind schedule. **Smart waits for sustained slowdown.** That helps avoid reacting to a single hitch and gives the game a chance to recover on its own.

- Two consecutive windows of about 250 ms below **90% speed** arm Smart. It only skips when behind schedule and never skips two frames in a row.
- It waits for eight rendered frames with a stable framebuffer layout. A blocking GPU readback temporarily prevents skipping. A single stall over 120 ms resets the timing sample.
- It leaves the active state after four windows at **98% speed or better** with at most 10% of frames skipped in each. This avoids switching off just because skipping itself restored full speed.

**The trade-off is motion smoothness.** A game can run at normal speed and sound much better while showing fewer frames. If you notice flicker, missing effects or uneven motion, try turning Smart off for that game. The measurements compare Smart with skipping disabled. We did not benchmark it head-to-head against standard Auto.

## What changed on the handheld

- **Game companions** now draw on a separate worker thread. The game thread still reads game data and handles input. The worker draws into regular memory, reducing expensive reads from display buffers. Static panels reuse unchanged content. All 11 companions share this design, with a fallback if the worker cannot start.
- **GTA: Liberty City Stories** keeps its map and markers. The misleading yellow trail of previously visited positions has been removed. It was never a route to the destination.
- **Dashboard and keyboard** have a new BananaOS-style design. The center panel shows game artwork with a fallback for missing icons. Save/load prompts appear above the artwork. The on-screen keyboard is for EasyPSP text fields.
- **Settings → Duo and Aspect Ratio** now has separate **Top screen brightness** and **Bottom screen brightness** controls with live adjustment. It also offers **Fast Fwd** in Toggle or Hold mode. Volume changes have an on-screen indicator. Brightness should return to the system setting when you leave.
- **R2** defaults to fast-forward and **L2** to rewind. Remap or clear them in **Settings → Controls → Control mapping**. Rewind recording is off by default because it uses CPU time and RAM. Enable it under **Settings → General → Rewind Snapshot Interval**. Recording needs time to build history.
- **Graphics** still default to 1×. New profiles use 2× anisotropic filtering, Low lens flare occlusion and up to two buffered graphics commands. Optional **0.75× (360×204)** and **0.5× (240×136)** reduce internal resolution. These experimental settings can soften the picture or change how effects look. The benchmarks used 1×.
- **Memory and stability** — more conservative Vulkan allocation on Plus, memory-aware shader and pipeline preloading, a check before loading an entire disc image into RAM, and more compact rewind history on Plus. Audio initialization retries a busy device. An ATRAC3+ input guard handles empty input. Improved error reports help diagnose crashes from a photo.
- **4:3 patches** still download inside EasyPSP. Open **Settings → Duo and Aspect Ratio → Find aspect ratio patches**. Use **How Duo Works** and **How Aspect Ratios Work** for supported editions and setup.

[Release notes and benchmarks](https://github.com/artmanul7/easypsp/releases/tag/v0.0.5) · [Performance engineering notes](bananaos/PERFORMANCE-0.0.5.md) · [CSV](bananaos/benchmarks-0.0.5.csv)

### Choose what appears on each screen

Open **Settings → Duo and Aspect Ratio**. **Screen** selects Top or Bottom for the game. Save progress before confirming the restart. **Use second screen** turns the other panel on or off.

**Second screen view** sets a default for all games. **Dashboard** shows game and performance information and offers pause, resume, save and load controls. **Game companion** shows a game-specific panel when the disc ID and revision match. Other editions open Dashboard. Use the pause menu to switch views for the current session. On RG DS Plus the top panel is view-only.

Open **How Duo Works** at the bottom of the settings page for the disc IDs and revisions of all 11 games: Patapon, Patapon 2, GTA: Liberty City Stories, Lumines: Puzzle Fusion, Gran Turismo, Metal Gear Ac!d, Jeanne d’Arc, WipEout Pure, Persona 3 Portable, Shin Megami Tensei: Persona and Yu-Gi-Oh! GX Tag Force. Some panels show live data only during a race, battle or round. The GTA map shows your position and markers. The old trail has been removed.

**Performance varies by game.** A live companion can add substantial load, especially the GTA map. If frame pacing or audio suffers, switch to Dashboard in pause or turn off **Use second screen**.

### Change a game's aspect ratio

1. Open your games folder, then choose **Settings → Duo and Aspect Ratio → Find aspect ratio patches**. EasyPSP scans game IDs and revisions and offers matching downloads. **AR ↓** means a patch is available for that edition. **AR ✓** means it is ready offline.
2. Choose **Global Aspect Ratio** for a default, or **Game info → Aspect ratio** for one edition. **Use global setting** restores inheritance. Available formats depend on the patch. **Original PSP** restores 16:9.
3. Modified formats use PPSSPP cheats. Other enabled cheats can also run, so turn off conflicting camera codes. Hardcore mode blocks cheats. If prompted at launch, **Original PSP this time** keeps your saved preference. Save your progress before leaving a game to change its format from pause.
4. **Remove all aspect ratio patches** clears downloaded mods, including those for games you have removed. Format choices, other cheat files and saves are kept. **How Aspect Ratios Work** explains the options in the emulator.

### Controls and text input

**Select + D-pad Up/Down** adjusts game-screen brightness. **Select + Menu (F)** exits to BananaOS. You can remap controls under **Settings → Controls → Control mapping**. This release also improves pause-menu touch, screen switching, startup when the display reports 0 Hz, and companion tracking in WipEout and Gran Turismo. The EasyPSP keyboard supports English letters, numbers and punctuation. It opens on the lower screen with Duo enabled and on the game screen in single-screen mode.

## Thanks

EasyPSP builds on [PPSSPP](https://github.com/hrydgard/ppsspp), with companion designs and game readers adapted from [PPSSPP Duo](https://github.com/mkaflowski/PPSSPP-Duo) and downloadable patches from [PPSSPP Aspect Ratio Mods](https://github.com/MarsInsanity/PPSSPP-Aspect-Ratio-Mods). [Peel-3DS](https://github.com/xjchan/Peel-3DS) inspired the adaptive skipping experiments.

Thank you to the **BananaOS community** for the test runs, crash reports, screenshots and honest feedback. Your help made this release possible.
