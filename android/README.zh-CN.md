# Dynamite EZ 安卓版

编译本版请下载 [配套源码 ZIP](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/Dynamite-EZ-Android-source.zip)，其中包含本版所需的计时文件。仓库主分支中的安卓代码属于较早版本。

[**下载 ARM64 APK**](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/Dynamite-EZ-Android-arm64.apk) · [版本说明](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/android-v1.1.0-alpha.20) · [SHA-256 校验值](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/SHA256SUMS.txt) · [English](README.md)

**1.1.0-alpha.20 测试版** · ARM64 · Android 8.0 及以上 · OpenGL ES 3.0

安装包仅保留原版教学曲，不包含 Dynamix 谱包。曲目按需下载或从本地导入。

## 安装与更新

下载后打开 `Dynamite-EZ-Android-arm64.apk`，按系统提示安装。EZ 使用独立包名 `org.dynamiteez.android`，可与原版共存，曲库和成绩分别保存。

**更新前先备份。** 如果已安装同一签名的 EZ 测试版，打开新 APK 后选择 **更新**，曲库、成绩和设置会保留。卸载可能会清除曲库与成绩。自行编译时请保留并沿用自己的签名密钥。

## 第一次找歌

1. 进入 **Offline → Single Play → Browse**。首次进入时曲库可能为空。
2. 在 **Chart Store** 按曲名、曲师或谱师搜索，点封面后选 **Download**。目录共 1,790 首，随应用提供。下载新歌和未缓存的封面需要能访问 `raw.githubusercontent.com`，Extras 曲目还需要能访问 GitHub 的发布文件服务。封面加载失败时，联网后点 **Retry covers**。
3. 已有 ZIP 谱包时，点 **Files → Import ZIP**，在系统文件选择器中选包。回到 Browse 点封面，选择难度后即可打歌。

**✓ Installed** 表示曲库中已有这首歌。点 **Show in Single Play** 可定位歌曲。若找不到，先清除游戏内的筛选条件。

**Sort & filter** 可按来源、难度、安装状态和收藏筛选。点封面上的星标收藏歌曲。在 Chart Store 点 **Repos** 可以添加自己的 GitHub 谱面仓库，请只添加信任的来源。

## 选歌与返回

- 在列表里连续点歌，或在 Browse 点封面后马上点列表，都以**最后一次选择**为准。alpha.20 之前，快速点两首歌可能让画面在两首之间来回切换。
- **系统返回键**可以关闭 EZ 的菜单和 Browse，也能暂停 Practice 和 Custom。普通模式中返回键仍由游戏处理。
- 没有网络时点 **Ranking** 会打开空白面板，点左上角箭头或返回键即可回到成绩和歌曲。
- 封面文件缺失或损坏时，画面可能停留在上一首歌。封面损坏还可能让之后选的歌无法显示，需要重新进入 Single Play。原版也是如此。重新导入该曲或更换封面即可。

## 练习、自定义与显示

- **Practice** 和 **Custom** 都需要先选歌、选难度，并把 PP 消耗设为 0。**这两种模式不保存或提交成绩。** 按原游戏方式启动即可正常打歌。
- **Practice** 中拖动蓝色 A 和红色 B 设置循环范围，拖动绿色游标预览。**Restart A** 会重置本次练习并从 A 开始。**Clear A–B** 恢复整曲。
- 两种模式都可调整曲速（0.25–2.00×）、流速倍率（0.50–3.00×）和判定窗口（50–200%）。**Keep pitch** 决定变速时是否保持音调。点 **Judge** 切换 Dynamite 或 Dynamix 的判定时间。
- **Single Play → More → Note width** 可调音符宽度和触控范围（0.10–2.00×），下次开始游戏时生效。音符的位置、厚度和判定时间不变。
- 在 **More** 中可以打开 **FPS counter**，或选择 **Auto、60、90、120 fps**。实际帧率受屏幕刷新率和设备性能影响。在 **Options** 中可以把 **BG Dim** 调到 100%。

## 自动偏移

**More → Auto Offset → Turn On** 会在本地分析谱面和音乐，下次开始游戏时自动应用建议值。默认关闭，无需麦克风。低置信度的建议也会应用，听感不对时点该数值，选择 **Use 0 ms for this chart**。详细说明见 [自动偏移](README.md#自动偏移)。

## 导入、迁移与导出

| 需要做什么 | 在 Browse → Files 中选择 |
| --- | --- |
| 导入普通谱包 | **Import ZIP**。一次最多 100 首、压缩后 160 MB、解压后 240 MB。支持多个 ZIP、子目录和最多三层嵌套 ZIP。 |
| 导入完整曲库 | **Full repository ZIP**。选择[与目录匹配的仓库压缩包](https://github.com/EDTA-gif/dynamite-charts-repository/archive/00f957944b3c1a8187f240f50968443247beaa88.zip)，预留约 18 GB 空间，保持亮屏并让应用留在前台。 |
| 扫描本地曲目 | **Scan & Fix**。将旧曲库的歌曲文件夹和对应的 `__rena_index_2` 一起复制到本应用 `files/Explode` 下的**新子文件夹**。切勿覆盖正在使用的索引。若系统限制访问，请直接导入 ZIP。 |
| 导出歌曲 | **Export songs**。点选最多 100 首，再点 **Save ZIP**。若提示过大，请分批导出。默认省略歌曲备注，确认可以分享后再勾选 **Include song notes**。 |

普通谱包可以使用 `Sun.mp3`、`Sun.jpg`、`Sun_G15.xml` 和 `Sun_M12.xml` 这样的同名文件。多首歌使用相同文件名时，每首歌独立放一个文件夹。也可用 [info.json 指定文件和难度](README.md#chart-files)。缺少音频或封面时可勾选生成静音或黑图，仍需有效的 XML 谱面。

扫描可修复能唯一匹配已知谱面的 `−1` 等级。导入与导出只处理歌曲资源，成绩和设置留在原设备。核对曲目和难度后再处理原始文件。

## 测试与反馈

alpha.20 在电脑和 Android 15 模拟器上测试过，**尚未在真机上验证**。音频同步、帧率和手动打歌手感请以自己的设备为准。[反馈问题](https://github.com/fjdaklfdls/Dynamite-EZ/issues)时请注明设备型号、Android 版本、EZ 版本和复现步骤，避免上传个人存档。

[测试记录](TESTING.md) · [与 iOS 版的差异](PARITY.md) · [构建说明](README.md#rebuild) · [安卓源码包](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/Dynamite-EZ-Android-source.zip) · [原作与谱面来源](README.md#credits)
