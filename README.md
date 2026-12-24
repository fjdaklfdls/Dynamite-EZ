# Dynamite EZ

《Dynamite》的非官方修改版，支持分段练习、整曲变速、封面选曲和曲库迁移。

注：目前所有版本均为测试版，随时可能更新，也没有经过足够的测试。发上来只是因为有人想提前试试。

[English](README.en.md) · [反馈问题](https://github.com/fjdaklfdls/Dynamite-EZ/issues) · [构建与测试](BUILD.md)

| 平台 | 下载 | 版本与要求 |
| --- | --- | --- |
| iPhone / iPad | [**下载 iOS v1.2.0 IPA**](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/v1.2.0/Dynamite-EZ.ipa) | [更新说明与校验值](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/v1.2.0) · iOS / iPadOS 14 及以上 |
| Android | [**下载 ARM64 APK**](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/Dynamite-EZ-Android-arm64.apk) | [1.1.0-alpha.20 测试版](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/android-v1.1.0-alpha.20) · Android 8.0 及以上 · OpenGL ES 3.0 |

## Android

1. **安装或更新。** 打开上方的 APK 安装。已有 EZ 测试版的用户请先备份曲库和成绩，再选 **更新**。卸载可能会删除存档。
2. **添加第一首歌。** 进入 **Offline → Single Play → Browse**。曲库为空时，点 **Chart Store** 下载歌曲，或点 **Files → Import ZIP** 导入谱包。
3. **练习或打歌。** 选好歌曲和难度，把 PP 消耗设为 0，再点 **Practice** 分段循环或 **Custom** 整曲变速。这两种模式不保存成绩。帧率和 FPS 计数器在 **Single Play → More** 中设置。

[安卓使用与迁移指南](android/README.zh-CN.md) · [测试记录](android/TESTING.md) · [安卓源码](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/Dynamite-EZ-Android-source.zip) · [APK 校验值](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/SHA256SUMS.txt)

## iPhone 和 iPad

[iOS 1.2.0 对应源码](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/v1.2.0/Dynamite-EZ-iOS-source.zip) · [更新说明](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/v1.2.0)

安装包仅保留原版教学曲，不包含 Dynamix 谱包。曲目按需下载或从本地导入。**Browse** 可按来源筛选，点星标收藏歌曲。**Single Play → Width** 可调音符宽度和触控范围（0.10×–2.00×）。小屏设备请打开 **More**。

Practice 与 Custom 可以分别关闭 **Keep pitch**，使音调随速度变化。启用 **Auto Offset** 后，EZ 会分批分析本地谱面并保存结果。低置信度的建议也会自动应用，可为当前难度改用 0 ms。

### 安装

**下载上方的 IPA，签名后即可安装。无需另下基础游戏或自行打补丁。** 支持 iOS / iPadOS 14 及以上。

1. **先备份。** 如果已有 Dynamite 或 EZ 存档，请把两个应用的 Documents 分别备份到电脑。要带本地成绩的老玩家，请先读下方的方案 C，暂时不要导歌。
2. **签名并安装。** 在电脑上打开 Sideloadly 等签名工具，连接设备并选择下载好的 `Dynamite-EZ.ipa`，为应用和内嵌组件签名后安装。EZ 可以和 Dynamite 共存。覆盖更新 EZ 时请沿用原来的签名账号和应用标识符。
3. **打开 Single Play。** 点 **Browse → Chart Store** 搜歌，或用 **Import ZIP** 导入本地谱包。普通模式照常打歌。**Practice 和 Custom 均不保存成绩。**

<details>
<summary>可选方式 · 用已有的 Dynamite 安装包在本机生成 EZ</summary>

如果你已经下载了上面的 IPA，直接跳过这一步。

1. 在电脑上解压 [Dynamite-EZ-Patch.zip](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/v1.2.0/Dynamite-EZ-Patch.zip)，用新版 Chrome 或 Edge 打开 **Dynamite-EZ.html**。
2. 选择 [EDTA-gif 谱面仓库提供的 iOS 1.0.2（build 59）](https://github.com/EDTA-gif/dynamite-charts-repository/releases/tag/Game_executable) 未经修改、未经重签的 `Dynamite_filesharing.ipa`。
3. 点 **生成 EZ 安装包 → 保存 Dynamite-EZ.ipa**，再按上方步骤签名安装。文件只在本机处理，补丁会校验输入和输出文件。

</details>

### 在不同屏幕上找按钮

EZ 会按横屏可用空间自动排布，避开屏幕边缘的开孔和主屏幕指示条，无需选择分辨率。

- **Single Play** 里如果只看到部分按钮，点 **More** 找 **Import ZIP** 和 **Scan & Fix**。屏幕特别窄时，难度排序、Practice 和 Custom 也在这里。
- **Browse** 的紧凑布局保留搜索框和 **Chart Store**。点 **Sort & filter** 排序或筛选，点 **Files** 导入、扫描或导出。选好排序后，菜单按钮会显示当前排序。屏幕较宽时可直接点工具栏上的对应按钮。

### 练习和自定义

先选好歌曲和难度。

- **Practice** 开启后照常开歌。曲速 **0.25×–2.00×**，音符流速 **0.25×–4.00×**，判定窗口 **25%–200%**。点设置面板上的规则名称，在 Dynamite 固定时间窗和 Dynamix 按 BPM 与难度计算的时间窗之间切换。暂停时拖蓝色 A 和红色 B 设置循环，拖绿色播放头预览谱面。点 Resume 或游戏自带的继续键，从区间内的绿点继续。绿点在 A 之前或已经到达、超过 B 时，从 A 开始。Clear 清除循环。
- **Custom** 用设好的参数打完整首。点 Start 开始。结算页顶部显示曲速、流速、判定规则和判定窗口。练习和自定义均不保存成绩。
- 两种模式都可以选择 Dynamite 或 Dynamix 判定时间窗。Practice 的 Flow 和 Custom 的 Scroll factor 都以选曲页的 Speed 为基准。设为 **1.00×** 就沿用选曲页的流速。例如 Speed 为 **1.30**，自定义倍率为 **1.50×**，实际流速就是 **1.95**。结算页箭头后显示实际流速。判定窗口 **100%** 为常规设置。只想放慢音乐，直接改曲速即可，练习模式保留默认的 Keep flow 和 Keep timing 勾选。

### 第一次找歌

在 Single Play 点 **Browse**。搜歌名、按曲名或难度排序，点封面回到选曲页。角标显示最高难度。下次打开 Browse 会回到之前的位置。

- **Browse → Chart Store** 共收录 1,790 条歌曲。EDTA-gif 的 GitHub 仓库提供 1,510 首歌曲、2,136 张谱面。[Extras](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/charts-v1) 另有 280 条歌曲、377 个难度条目。安装包仅附带原版教学曲。
- 目录可离线查看。封面预览可关闭。点 **Download** 下载所选歌曲及全部难度，通过大小、SHA-256 和谱面校验后按 Unranked 导入。EDTA-gif 需要连接 raw.githubusercontent.com。Extras 需要能通过 HTTPS 访问 github.com 和 release-assets.githubusercontent.com，并支持分段请求。只会下载所选歌曲对应的数据。

### 选择一种导入方法

| 手里的文件 | 对应步骤 | 怎么确认成功 |
| --- | --- | --- |
| 谱面 ZIP | A | Import complete 后查看新歌 |
| 旧歌文件夹或散装文件，只搬歌曲 | B | Scan & Fix 后核对曲名、难度 |
| 歌曲和本地最佳成绩 | C | 在空白 EZ 迁移后核对 Best |

**如果想带成绩，请先看 C。** 不需要依次做 A、B、C。普通导入、Scan & Fix 和 Export 都不带成绩。

#### A · 在 iPhone 或 iPad 上用 Import ZIP 加歌

1. 先把 ZIP 保存到系统「文件」，不用解压。在 **Single Play** 点 **Import ZIP**（看不到时点 **More**），在「文件」里选择谱包，再点右上角的「打开」。普通谱包可以多选。
2. 在 **Add to Single Play?** 里核对曲名、难度或批次数量。例如 **Helios · TERA 18**。点 **Import** 后等待 **Import complete**。
3. 点 **Done** 回选曲页，或点 **Show in Browse** 只看刚导入的歌曲。想看整个曲库，点 **This ZIP ×**，再清空搜索框。

**普通谱包**可以把多首歌放在子文件夹或包内 ZIP 里，也可以用同名文件配对，例如 `Helios.xml`、`Helios.mp3` 和 `Helios.jpg`。封面也支持 PNG。同一首多难度可用相同曲名前缀和不同难度后缀。同名不同谱的歌曲请分文件夹放。

- 导入前会先检查再写入。重复的音乐和谱面通常会跳过。仅改标题或换封面通常不影响去重。更换音乐或修改谱面可能会被识别为另一首。
- 缺封面或音乐时选 **Import with placeholders**，用黑图或静音补齐。缺试听片段会用原曲。仍需有效的 CMap XML。
- 普通谱包每批最多 100 首，压缩合计 160 MB，展开合计 240 MB，最多 2,048 项。嵌套 ZIP 及其展开内容都会计入。遇到损坏文件可拆成小包定位。

**完整仓库 ZIP** 走单独的整库导入流程。在 Import ZIP 中**只选一个**与 EZ 内置目录匹配的[完整仓库 ZIP](https://github.com/EDTA-gif/dynamite-charts-repository/archive/00f957944b3c1a8187f240f50968443247beaa88.zip)。核对 1,510 首、2,136 张谱面，点 Import。保持前台，等待校验。曲库约 8.41 GB，ZIP 已在本机时建议另留约 18 GB 可用空间。此方式仅导入内置目录对应的歌曲。其他大型包可以先解压，保留索引和原目录结构，按 B 分批扫描。

#### B · 用爱思助手搬歌曲，回到 EZ 扫描

**第一步，电脑端复制。** 先备份两边的 Documents。

1. 连接 iPhone 或 iPad，打开爱思助手的「应用」。找到旧版 Dynamite，点「浏览」，进入 **Documents**。把要搬的歌曲文件夹和对应的 `__rena_index_2` 导出到电脑上的新文件夹，保留索引和歌曲之间的相对路径。例如，外层文件夹可以叫 `Dynamite Charts`，里面的 `Helios GIGA 15` 同时包含索引和 `Helios(Homeee)` 歌曲文件夹。
2. 在「应用」里找到 **Dynamite EZ → 浏览 → Documents**。点 **导入 → 选择文件夹**，选刚才整理好的整个外层文件夹，点 **OK**。看到「导入成功」后，确认 Documents 下有了这个新文件夹。**不要覆盖 EZ 根目录的索引。**
3. 也可以在「文件 → 我的 iPhone 或我的 iPad → Dynamite EZ」里新建子文件夹，把旧歌或散装文件复制进去，然后直接做第二步。

**第二步，在 EZ 中入库。** 在 **Single Play** 点 **Scan & Fix**（看不到时点 **More**），核对曲目，点 **Fix & Add**。看到 **Import complete** 后，点 **Done** 再打开 **Browse**，切到 **All songs** 核对曲名和难度。

扫描会建立可播放的副本并保留源文件，请预留空间。没有索引也能扫描，匹配到内置目录中的已知谱面才会补回难度。未知或改过的谱面可能仍需手动提供难度信息。如果索引里的一首歌缺少部分难度，请补齐文件后重新扫描。

#### C · 同版 iOS 存档，连歌曲和本地成绩一起迁移

1. 此办法适用于同版 iOS Dynamite（build 59）的本地存档。完全关闭两个应用，用「文件」或电脑的文件共享工具分别备份两边的 Documents。请保留原件。
2. 确认 EZ 里还没有歌曲和成绩。把 Dynamite 的 Documents 中的 `__rena_index_2`、索引引用的歌曲文件夹和自己的 `__rena_mark_store_3` 一起复制到 EZ 的 Documents 根目录，保留原相对路径。不要再套一层 Documents。
3. 重新进入 Single Play，选一首有历史最佳的歌曲，切到相同难度，核对 Best。缺少本地成绩文件时无法通过曲库找回成绩。无法合并两份成绩或迁移在线账号。已有曲库或成绩时，请勿覆盖。

### 批量导出

在 **Browse** 点 **Export**（紧凑布局中点 **Files → Export**），点选多张封面，再点 Save ZIP，选择保存位置。同一音频对应多个曲目时，EZ 按曲目编号区分。编号缺失或有冲突时，该项无法导出。如果出现谱面备注确认框，请先核对其中的文字和链接。导出包含歌曲的各个难度和音画文件，不含成绩。较大的批次会自动分成多个可独立导入的 ZIP，用 Import ZIP 逐个导回。

### EZ 功能一览

- 练习可分段循环、暂停预览、变速，并自动补偿流速和判定窗口。
- 自定义可按设置打完整首，在结算页查看四项参数。两种模式均不保存成绩。
- 封面选歌、名称搜索、最高难度角标、排序保留选曲和快速滑条。
- 曲库提供封面预览、单曲下载、完整仓库 ZIP 导入与校验。
- 本地支持多包导入、同名配对、去重、补缺、多选导出及扫描修复。
- 支持 100% 背景暗度，改善启动和快速切换排序时的稳定性。

### 修改与原作

我是报波 (UP)。我修改了 [EDTA-gif 谱面仓库](https://github.com/EDTA-gif/dynamite-charts-repository) 提供的 [Dynamite iOS 1.0.2（build 59）](https://github.com/EDTA-gif/dynamite-charts-repository/releases/tag/Game_executable)，制作了 **Dynamite EZ**。这是我的非官方修改版，原作团队没有参与 EZ 的制作。

**原作《Dynamite》** 由 omegaPi 担任总监，omegaPi 和北海若负责程序，Little_C 负责维护。完整名单见原作的 Credits。

最近比较忙，首版测试有限，没法保证完全没有 Bug。1 月过后可能会继续改进。欢迎到 [Issues](https://github.com/fjdaklfdls/Dynamite-EZ/issues) 提建议或反馈问题，也欢迎参考[构建说明](BUILD.md)直接提交改进。反馈时可附设备型号、系统版本、复现步骤和错误提示，请遮住账号等个人信息。
