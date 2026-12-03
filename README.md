# 3.25read

这是给 **HuTaoUnknow 的《明日方舟》年表 / 剧情应用（Terra Archive / arknights-qt）** 使用的公开仓库。它同时提供：

1. **Windows 应用发行包**（见下方 GitHub Release）
2. 应用在「设置 → 拉取新剧情」中使用的资料包

**这不是鹰角网络 / Hypergryph 的官方仓库或官方产品**，也不代表官方授权以官方名义发行。请不要把本仓库或本应用当作官网、官方客户端、官方启动器或官方 SDK。本仓库与发行包不包含官方商标，以及官方游戏安装目录中的图标或可执行文件。应用使用自制的六棱地块图标。

若要游玩《明日方舟》官方游戏，请前往官方渠道获取官方客户端。

## 当前发行（v1.3.0，Windows）

- 发布页：https://github.com/HuTaoUnknow/3.25read/releases/tag/v1.3.0
- 安装包：`TerraArchive-Setup-1.3.0-windows-x64.exe`
- 直链：https://github.com/HuTaoUnknow/3.25read/releases/download/v1.3.0/TerraArchive-Setup-1.3.0-windows-x64.exe

本版是在 v1.2.0 之后的新版本，**没有覆盖或删除** [v1.2.0](https://github.com/HuTaoUnknow/3.25read/releases/tag/v1.2.0)、[v1.1.0](https://github.com/HuTaoUnknow/3.25read/releases/tag/v1.1.0) 与 [v1.0.0](https://github.com/HuTaoUnknow/3.25read/releases/tag/v1.0.0)。面向 Windows 10/11 64 位。安装包已包含 Qt 6.11 MinGW 运行库与应用资料，无需另行安装 Qt。默认安装到当前用户目录，一般不需要管理员权限。发行安装包以 GitHub Release 资产发布，没有把安装包二进制写入 git 历史。

### 本版改动

- 以本机官方游戏为权威，对照并补全线上未收录、但游戏回顾表与曲谱中已有的剧情：**主线 EP00–EP04、EP07「苦难摇篮」**，故事集 **「洪炉示岁」「踏寻往昔之风」**，以及官网已公布的联动 SideStory **「月行水上」**。时间轴现为 96 条。无官网开放日的条目不编造 official_date。曲谱注明联动不编入乐章，故「月行水上」不写入曲谱连线，但正文已按游戏收录。
- 「月行水上」8 首剧情 BGM（PRTS 为 404）以及该活动缺失的 15 张 AVG 立牌，从本机官方客户端的只读副本按 LZ4AK 解码入库为本地 OGG / PNG+WebP。不把无效 404 外链当作可播放地址。官方游戏安装目录未被修改。
- 没有改写已有条目的 official_* 字段。这是非官方观赏器与资料包，不是官方产品。

## 上一版发行（v1.2.0，仍可用）

- 发布页：https://github.com/HuTaoUnknow/3.25read/releases/tag/v1.2.0
- 安装包：`TerraArchive-Setup-1.2.0-windows-x64.exe`
- 直链：https://github.com/HuTaoUnknow/3.25read/releases/download/v1.2.0/TerraArchive-Setup-1.2.0-windows-x64.exe

## 上一版发行（v1.1.0，仍可用）

- 发布页：https://github.com/HuTaoUnknow/3.25read/releases/tag/v1.1.0
- 安装包：`TerraArchive-Setup-1.1.0-windows-x64.exe`
- 直链：https://github.com/HuTaoUnknow/3.25read/releases/download/v1.1.0/TerraArchive-Setup-1.1.0-windows-x64.exe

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
- 剧情正文来自上述转存中的官方 AVG 脚本；背景/CG 仍来自 torappu.prts.wiki 对官方游戏美术的镜像。v1.2.0 起，本活动原先缺失的 AVG 立牌改为从本机官方客户端只读副本解码入库。角色图是剧情 AVG 立牌，不是精二立绘或时装。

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
app-src/                       # 应用源码摘录，不是完整游戏工程
```

应用会把本仓库的 zipball 合并进本地 `user/data` 覆盖层：只追加尚未存在的剧情 id 与干员名，失败时不改动已有本地剧情。音乐对照只增量追加带已核实可播放地址的新 key（本版这四首曲子的可播放地址是安装包内的本地文件，不是 PRTS 外链）。

## 来源

- 官网新闻：https://ak.hypergryph.com/news/4913 、https://ak.hypergryph.com/news/6239
- 官方 version 接口：https://ak-conf.hypergryph.com/config/prod/official/Android/version
- 国服客户端表/剧情脚本社区转存：https://github.com/Kengxxiao/ArknightsGameData/commit/9a71210244df6a1db918b9637a43418c4727a5fd
- 官方美术镜像：https://torappu.prts.wiki
- v1.2.0 / v1.3.0 本地解码曲目与立牌：用户本机官方客户端安装目录的只读副本（未改游戏目录）
