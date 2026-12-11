# EasyPSP 0.0.4 for BananaOS

EasyPSP 0.0.4 brings dual-screen play and downloadable aspect ratio patches to BananaOS on the **Anbernic RG DS and RG DS Plus**. Both handhelds use the same package.

### Install, update and launch

- **Already using stable EasyPSP?** Connect to Wi-Fi and open **Settings → System → EasyPSP → Check for updates**. Choose **Install the new version**, wait for completion and select **Restart EasyPSP**. Keep using the regular **EasyPSP** tile.
- **First installation:** Download [Install-EasyPSP.sh](https://github.com/artmanul7/easypsp/releases/download/v0.0.4/Install-EasyPSP.sh), copy it to `BANANA/store/tiles` and run **Install-EasyPSP** from **Apps** with Wi-Fi connected. Launch **EasyPSP** from Apps. Put your PSP games in `BANANA/roms/psp` and open that folder in the emulator. The bundled Mali GPU module requires kernel `7.2.7-banana`.
- **Saves:** Stable updates reuse `/data/banana/easypsp/userdata`, including in-game saves, save states and controls. Before upgrading, make an in-game save for any session you want to keep. Save-state compatibility can depend on the game and emulator version. The separate **Duo Test** tile has its own profile. To bring over test progress, close EasyPSP, back up both profiles and copy the desired game folders from the test profile’s `PSP/SAVEDATA` into the stable profile’s corresponding folder.

### Choose what appears on each screen

Open **Settings → Duo and Aspect Ratio**. **Screen** selects Top or Bottom for the game. Save progress before confirming the restart. **Use second screen** turns the other panel on or off.

**Second screen view** sets a default for all games. **Dashboard** shows game and performance information and offers pause, resume, save and load controls. **Game companion** shows a game-specific panel when the disc ID and revision match. Other editions open Dashboard. Use the pause menu to switch views for the current session. On RG DS Plus the top panel is view-only.

Open **How Duo Works** at the bottom of the settings page for the disc IDs and revisions of all 11 games: Patapon, Patapon 2, GTA: Liberty City Stories, Lumines: Puzzle Fusion, Gran Turismo, Metal Gear Ac!d, Jeanne d’Arc, WipEout Pure, Persona 3 Portable, Shin Megami Tensei: Persona and Yu-Gi-Oh! GX Tag Force. Some panels show live data only during a race, battle or round. The yellow line on the GTA map traces where you have travelled. Destination markers are shown separately.

**Performance varies by game.** A live companion can add substantial load, especially the GTA map. If frame pacing or audio suffers, switch to Dashboard in pause or turn off **Use second screen**. Community feedback on GTA reported performance comparable to 0.0.2 in those two modes.

### Change a game's aspect ratio

1. Open your games folder, then choose **Settings → Duo and Aspect Ratio → Find aspect ratio patches**. EasyPSP scans game IDs and revisions and offers matching downloads. **AR ↓** means a patch is available for that edition. **AR ✓** means it is ready offline.
2. Choose **Global Aspect Ratio** for a default, or **Game info → Aspect ratio** for one edition. **Use global setting** restores inheritance. Available formats depend on the patch. **Original PSP** restores 16:9.
3. Modified formats use PPSSPP cheats. Other enabled cheats can also run, so turn off conflicting camera codes. Hardcore mode blocks cheats. If prompted at launch, **Original PSP this time** keeps your saved preference. Save your progress before leaving a game to change its format from pause.
4. **Remove all aspect ratio patches** clears downloaded mods, including those for games you have removed. Format choices, other cheat files and saves are kept. **How Aspect Ratios Work** explains the options in the emulator.

### Controls and text input

**Select + D-pad Up/Down** adjusts game-screen brightness. **Select + Menu (F)** exits to BananaOS. You can remap controls under **Settings → Controls → Control mapping**. This release also improves pause-menu touch, screen switching, startup when the display reports 0 Hz, and companion tracking in WipEout and Gran Turismo. The EasyPSP keyboard supports English letters, numbers and punctuation. It opens on the lower screen with Duo enabled and on the game screen in single-screen mode.

### Credits

EasyPSP builds on [PPSSPP](https://github.com/hrydgard/ppsspp). The companion designs and game-data readers were adapted from [PPSSPP Duo](https://github.com/mkaflowski/PPSSPP-Duo). The downloadable format patches come from [PPSSPP Aspect Ratio Mods](https://github.com/MarsInsanity/PPSSPP-Aspect-Ratio-Mods). Thank you to the authors and contributors of all three projects.

The support from the **BananaOS community** has been incredible. People played through races and missions, compared builds, reported what happened on each screen and checked fixes on their own handhelds. This release exists because so many people put time into it. Thank you.
