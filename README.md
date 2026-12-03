# 3.25read

这是给 **HuTaoUnknow 的《明日方舟》年表 / 剧情应用（Terra Archive / arknights-qt）** 使用的公开仓库。它同时提供：

1. **Windows 应用发行包**（见下方 GitHub Release）
2. 应用在「设置 → 拉取新剧情」中使用的资料包

**这不是鹰角网络 / Hypergryph 的官方仓库或官方产品**，也不代表官方授权以官方名义发行。请不要把本仓库或本应用当作官网、官方客户端、官方启动器或官方 SDK。本仓库与发行包不包含官方商标，以及官方游戏安装目录中的图标或可执行文件。应用使用自制的六棱地块图标。

若要游玩《明日方舟》官方游戏，请前往官方渠道获取官方客户端。

## 当前发行（v1.1.0，Windows）

- 发布页：https://github.com/HuTaoUnknow/3.25read/releases/tag/v1.1.0
- 安装包：`TerraArchive-Setup-1.1.0-windows-x64.exe`
- 直链：https://github.com/HuTaoUnknow/3.25read/releases/download/v1.1.0/TerraArchive-Setup-1.1.0-windows-x64.exe

本版是在 v1.0.0 之后的新版本，**没有覆盖或删除** [v1.0.0 发行页](https://github.com/HuTaoUnknow/3.25read/releases/tag/v1.0.0)。面向 Windows 10/11 64 位。安装包已包含 Qt 6.11 MinGW 运行库与应用资料，无需另行安装 Qt。默认安装到当前用户目录，一般不需要管理员权限。发行安装包以 GitHub Release 资产发布，没有把安装包二进制写入 git 历史。

### 本版改动

- **代码整理与统一更新导入路径**：后续补新剧情、新干员、新资源或新曲子，都走同一套「读包 → 校验 → 合并到覆盖层 → 报告新增与缺口」。设置页「拉取新剧情」和本地导入共用这条路径，不必再手工改分散的 JSON。不会覆盖 `official_*` 字段。
- 相关类见应用源码中的 `UpdatePack`、`MusicCatalog`、`AssetIndex`、`StoryUpdate`（仓库 `app-src/` 中有对应文件）。包格式说明见 `data/UPDATE_PACK.md`。
- 「星星不愿入睡」中 4 个新曲子 key（`$advanture_loop` / `$advanture_intro`，官方拼法 advanture；`$enchantment_loop` / `$enchantment_intro`）已能从 story_variables 对到路径，但 PRTS / ASS 地址尚未核实（404），因此没有写入可播放对照表，避免无效链接。缺口记在 `data/music/key_gaps.json`。

## 第一版发行（v1.0.0，仍可用）

- 发布页：https://github.com/HuTaoUnknow/3.25read/releases/tag/v1.0.0
- 安装包：`TerraArchive-Setup-1.0.0-windows-x64.exe`
- 直链：https://github.com/HuTaoUnknow/3.25read/releases/download/v1.0.0/TerraArchive-Setup-1.0.0-windows-x64.exe

## 资料包内容（2026-12-02 国服更新）

- 客户端版本：**明日方舟 2.8.01**（官方 `ak-conf` version 接口 `clientVersion`，以及同期国服客户端表转存标注 `Client:2.8.01` / `Data:26-11-27-15-06-12-14016618`）。
- 新剧情：SideStory **「星星不愿入睡」**（`act56side`，19 章）。活动开放日 2026-12-02 12:00，来源官网预告 https://ak.hypergryph.com/news/4913 。
- 新干员（官网公布姓名与星级、获取途径）：
  - **莫菲丝**（6 星，寻访 / 12月03日 04:00 后常驻标准寻访）`char_4152_morphs`
  - **罗兰**（5 星，寻访 / 同期常驻标准寻访）`char_4240_roland`
  - **初旬**（5 星，仅本次活动获取）`char_4241_renatu`
- 职业与分支、`char_id` 来自国服客户端表的社区转存（Kengxxiao/ArknightsGameData，提交 `9a71210`），**不得覆盖应用里已有条目的 official_*** 字段。
- 剧情正文来自上述转存中的官方 AVG 脚本；背景/CG/角色 AVG 立牌来自 torappu.prts.wiki 对官方游戏美术的镜像。角色图是剧情 AVG 立牌，不是精二立绘或时装。本次镜像尚未提供全部新立牌（含莫菲丝等），缺图会在事件 `index.json` 的 coverage 中标明。

官网公告写明：活动期间【情报处理室】无法浏览当期剧情，结束后再收录。本包中的脚本取自客户端表转存，与情报处理室是否开放不是同一渠道。

## 目录（与应用更新导入逻辑对齐）

```
data/client_version.json
data/timeline_additions.json
data/operators_additions.json
data/unofficial/operator_professions_additions.json
data/stories/manifest.json
data/stories/events/act56side/
data/stories/_shared/          # 仅本包新增的背景/CG/立牌
data/UPDATE_PACK.md            # 更新包格式与导入路径
data/music/key_gaps.json       # 尚无已核实播放地址的 BGM key
app-src/                       # 本版整理后的应用源码摘录，不是完整游戏工程
```

应用会把本仓库的 zipball 合并进本地 `user/data` 覆盖层：只追加尚未存在的剧情 id 与干员名，失败时不改动已有本地剧情。音乐对照只增量追加带已核实 URL 的新 key。

## 来源

- 官网新闻：https://ak.hypergryph.com/news/4913 、https://ak.hypergryph.com/news/6239
- 官方 version 接口：https://ak-conf.hypergryph.com/config/prod/official/Android/version
- 国服客户端表/剧情脚本社区转存：https://github.com/Kengxxiao/ArknightsGameData/commit/9a71210244df6a1db918b9637a43418c4727a5fd
- 官方美术镜像：https://torappu.prts.wiki
