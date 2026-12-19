<p align="center"><img src="media/easypsp-logo.png" width="180" alt="EasyPSP 标志"></p>

<h1 align="center">EasyPSP 0.0.5</h1>

[English](README.md) · [Русский](README.ru.md) · **简体中文**

**在运行 BananaOS 的 Anbernic RG DS 和 RG DS Plus 上玩 PSP 游戏。** EasyPSP 基于 [PPSSPP 2.0](https://github.com/hrydgard/ppsspp)。你可以任选一块屏幕玩游戏，用另一块屏幕显示触控面板、实时地图或战斗数据。部分游戏版本支持 **4:3** 全屏显示，补丁可以直接在模拟器内下载。

[版本说明](https://github.com/artmanul7/easypsp/releases/tag/v0.0.5) · [安装脚本](https://github.com/artmanul7/easypsp/releases/download/v0.0.5/Install-EasyPSP.sh) · [性能测试](https://github.com/artmanul7/easypsp/blob/v0.0.5/bananaos/PERFORMANCE-0.0.5.md) · [源代码](https://github.com/artmanul7/easypsp/tree/v0.0.5) · [反馈问题](https://github.com/artmanul7/easypsp/issues)

## 安装与更新

两款掌机使用同一个安装包。随附的 Mali 驱动模块需要 64 位 ARM 版 BananaOS，内核版本必须为 `7.2.7-banana`。

- **商店安装** — 连接 Wi-Fi，在 BananaOS Store 中找到并安装 EasyPSP，然后打开 **Apps → EasyPSP**。
- **手动安装** — 如果商店中找不到 EasyPSP，请将 [Install-EasyPSP.sh](https://github.com/artmanul7/easypsp/releases/download/v0.0.5/Install-EasyPSP.sh) 复制到 `BANANA/store/tiles`。保持 Wi-Fi 连接，运行 **Apps → Install-EasyPSP**。安装完成后打开 **Apps → EasyPSP**。
- **添加游戏** — 将自己的 `.iso`、`.cso` 或 `.chd` 游戏镜像放入 `BANANA/roms/psp`。在掌机上用模拟器打开 `/data/roms/psp`。
- **更新** — 请先在游戏内存档。打开 **Settings → System → EasyPSP → Check for updates**，选择 **Install the new version**，完成后选择 **Restart EasyPSP**。正式版更新会沿用原有设置、按键映射和存档。即时存档可能无法跨版本读取。

## 双屏实机展示

<p align="center">
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/jeanne-darc.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/jeanne-darc.png" width="32%" alt="《圣女贞德》4:3 游戏画面与敌我双方数据"></a>
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/gta-lcs.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/gta-lcs.png" width="28%" alt="《侠盗猎车手：自由城故事》与实时地图"></a>
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/ghost-of-sparta.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/ghost-of-sparta.png" width="36%" alt="《战神》与深色控制面板"></a>
</p>

**《圣女贞德》** 和 **《侠盗猎车手：自由城故事》** 以 4:3 比例铺满上屏，下屏分别显示战斗数据和实时地图。GTA 照片拍摄于早期版本，0.0.5 已移除黄色行驶轨迹。**《战神：斯巴达之魂》** 保留了 PSP 原有的宽屏比例，下屏显示 Dashboard 控制面板。

<p align="center">
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/dashboard-light.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/dashboard-light.png" width="48%" alt="《模拟人生 2》浅色控制面板"></a>
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/lumines.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/lumines.png" width="48%" alt="《音乐方块》的方块预览与分数"></a>
</p>

左图为《模拟人生 2》的浅色 **Dashboard**，右图为 **《音乐方块》** 的辅助面板，可以预览接下来的三个方块。两张预览图均在电脑上使用 0.0.5 的副屏渲染代码和示例数据生成。点击图片可查看原图。

## 设置第二块屏幕

打开 **Settings → Duo and Aspect Ratio**。

- 在 **Screen** 中选择游戏画面所在的屏幕。确认重启前请先存档。**Top screen brightness** 和 **Bottom screen brightness** 分别调节上下屏亮度。选择 **System** 即可沿用 BananaOS 的亮度设置。
- **Second screen view** 用于设置所有游戏的默认副屏模式。**Dashboard** 提供暂停、快进、即时存档和读档等功能。**Game companion** 显示受支持游戏的专属信息。在暂停菜单中切换模式只对本次游戏生效。
- **How Duo Works** 列出了全部 11 款支持的游戏、游戏 ID 和版本号。其他版本会显示 Dashboard。RG DS Plus 的上屏不支持触控，如需触控操作，请将 Dashboard 放在下屏。
- 取消勾选 **Use second screen** 即可使用单屏模式。此时，EasyPSP 输入框调用的屏幕键盘会显示在游戏所在的屏幕上。

## 使用 4:3 画面比例

1. 打开游戏目录，进入 **Settings → Duo and Aspect Ratio → Find aspect ratio patches**。扫描游戏并下载匹配的补丁。**AR ↓** 表示可以下载，**AR ✓** 表示已下载，可离线使用。
2. 在 **Global Aspect Ratio** 中选择全局比例，也可在 **Game info → Aspect ratio** 中单独设置某款游戏。选择 **Original PSP (16:9)** 可恢复宽屏画面。
3. 补丁需要启用金手指功能。其他已启用的金手指也可能生效，请注意镜头相关代码是否冲突。RetroAchievements 的 Hardcore 模式会禁用金手指。**Remove all aspect ratio patches** 可清除已下载的画面比例补丁，游戏存档会保留。

在 Duo 设置页面底部可查看 **How Duo Works** 和 **How Aspect Ratios Work** 两份指南。

## 按键操作

| 默认按键 | 功能 |
|---|---|
| Menu (F) | 打开暂停菜单 |
| Select + Menu | 退出并返回 BananaOS |
| Select + 十字键上 / 下 | 调节游戏屏幕亮度 |
| R2 | 快进 |
| L2 | 倒带，需先启用历史记录 |

使用组合键时先按住 Select。在 **Settings → Controls → Control mapping** 中可以修改按键映射。Duo 设置中的 **Fast Fwd** 可选择按一次切换（**Toggle**）或按住快进（**Hold**）。为节省内存，倒带记录默认关闭。请在 **Settings → General → Rewind Snapshot Interval** 中设置记录间隔来启用此功能。

## RG DS Plus 性能测试

新配置默认开启 **Smart Auto Frameskip**（智能自动跳帧）。当模拟速度持续低于 90% 时，模拟器会按需跳帧，且不会连续跳过两帧。速度稳定恢复后，跳帧会停止。这样有助于保持游戏节奏并减少声音断续，但动作可能显得不够流畅。如果发现画面闪烁或特效异常，可以在 **Settings → Graphics → Speed Hacks** 中关闭 Smart。原版 Auto 模式也可使用。

| 测试场景 | 0.0.4 | 0.0.5 · 原设置 | 0.0.5 · 新默认设置 + Smart |
|---|---:|---:|---:|
| GTA LCS · 驾车与地图 | 23.7% / 7.23 | 100.0% / 30.04 | 100.0% / 30.04 |
| GTA LCS · 静止与地图 | 100.0% / 29.95 | 100.0% / 29.95 | 100.0% / 29.95 |
| WipEout Pure · 辅助面板 | 62.8% / 37.54 | 76.8% / 46.0 | 100.0% / 34.25 |
| God of War: Ghost of Sparta · Dashboard | 86.0% / 51.36 | 87.6% / 52.18 | 99.4% / 44.45 |

表格中每项为 **模拟速度 / 屏幕实际显示帧率（FPS）**。短时测试使用 BananaOS 0.8.1、Vulkan 1× 和双屏显示，每种配置均单独预热着色器缓存。GTA 驾车场景中，进程的峰值内存占用从 476 MiB 降至 333 MiB。[详细报告](https://github.com/artmanul7/easypsp/blob/v0.0.5/bananaos/PERFORMANCE-0.0.5.md) 包含关闭副屏后的对比、内存占用和各项优化的取舍。[下载 CSV](https://raw.githubusercontent.com/artmanul7/easypsp/v0.0.5/bananaos/benchmarks-0.0.5.csv)。

RG DS Plus 配备 1 GB 内存和两块 1024×768 屏幕。RG DS 配备 3 GB 内存和两块 640×480 屏幕。上表仅为 Plus 的测试结果。对于负载较高的游戏，建议先使用 1× 分辨率，尝试切换到 Dashboard 或单屏模式。实验性的 0.75× 和 0.5× 分辨率可能影响画质。

## 问题反馈与开发

[反馈问题](https://github.com/artmanul7/easypsp/issues) 时，请提供掌机型号、BananaOS 版本、**Game info** 中的游戏 ID 和版本号、副屏模式以及复现步骤。错误画面的照片也很有帮助。日志目录为 `/data/banana/easypsp/userdata/logs`。

卸载前请备份 `/data/banana/easypsp/userdata`。删除 `/data/banana/easypsp` 会同时删除存档。启动脚本位于 `/data/store/tiles/EasyPSP.sh`。

如需移植或参与开发，请使用 [0.0.5 版代码](https://github.com/artmanul7/easypsp/tree/v0.0.5) 和 [源码压缩包](https://github.com/artmanul7/easypsp/releases/download/v0.0.5/easypsp-0.0.5-gpl-sources.tar.gz)。仓库默认分支仍保留较早版本的代码。[技术说明](docs/TECHNICAL.md) 和 [构建指南](docs/BUILDING.md) 对应早期版本。EasyPSP 运行时加载随附的 Mali Vulkan 驱动，退出时恢复 Panfrost 驱动。

## 移植到其他掌机

以下 28 款机型来自 [EasyCast 移植候选列表](https://github.com/artmanul7/easycast/blob/5b5982c1a944b2e35f7f189901ffd47ee6c14c28/README.md#porting-easycast)。**EasyPSP 尚未在这些机型上测试。** 该列表仅供开发者评估移植可行性。现成安装包仅适用于 RG DS 和 RG DS Plus。移植前请核对具体硬件版本的芯片、内核模块、Vulkan 驱动、屏幕布局、按键映射和可用内存。单屏设备还需要适配关闭 Duo 后的显示方式。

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

## 致谢与许可

- [PPSSPP](https://github.com/hrydgard/ppsspp) 由 Henrik Rydgård 和其他贡献者开发。参见[原版 README](README-ppsspp.md)。EasyPSP 采用 [GPL-2.0 或更高版本](LICENSE.TXT) 许可。随附的 Mali 用户空间驱动来自 [ROCKNIX/libmali](https://github.com/ROCKNIX/libmali)，适用安装包内独立的最终用户许可协议。
- 游戏辅助面板的设计与数据读取代码改编自 [PPSSPP Duo](https://github.com/mkaflowski/PPSSPP-Duo)。画面比例补丁来自 [PPSSPP Aspect Ratio Mods](https://github.com/MarsInsanity/PPSSPP-Aspect-Ratio-Mods)。智能自动跳帧的灵感来自 [Peel-3DS](https://github.com/xjchan/Peel-3DS)。
- [BananaOS](https://github.com/Bananalinux/BananaLinux) · [Dreamcast 模拟器 EasyCast](https://github.com/artmanul7/easycast)

感谢 BananaOS 社区的测试和反馈。EasyPSP 是由爱好者在 AI 辅助下开发的独立项目，与索尼公司无隶属关系。
