# 更新包与导入路径

本说明面向后续每一次国服/资料更新：新剧情、新资源、新曲子、新干员都应走同一套导入，而不是再手工改分散的 JSON。

这不是官方产品，也不改写、覆盖任何 `official_*` 字段或随应用分发的官方 JSON（例如 `timeline.json`、`operators.json`）。增量一律写入覆盖层 `user/data/`。

## 调用路径

无论是设置页「拉取新剧情」，还是本地导入一个已经解压的包，都走：

**读包 → 校验 → 合并 → 写覆盖层/索引 → 报告新增与缺口**

- 拉取：`StoryLibrary::pullNewStories()` 从 `HuTaoUnknow/3.25read` 下载 zipball，解压后交给 `StoryUpdate`。
- 本地：`StoryLibrary::importLocalPack(dir)` 或直接 `StoryUpdate::importDirectory(dir)` / `importPack(UpdatePack::fromDirectory(dir))`。

```
UpdatePack pack = UpdatePack::fromDirectory(extractedOrPackRoot);
StoryUpdate update(dataStore, overlayRoot); // overlayRoot 一般为应用目录下的 user/
update.setBundledDataDir(dataStore->dataDirectory());
QString error;
if (update.importPack(pack, &error))
    use update.report(); // 也可写到 user/data/update_report.json
```

相关类（均在 `src/`，与 `StoryLibrary` 并列）：

| 类 | 作用 |
| --- | --- |
| `UpdatePack` | 描述一份增量包里有哪些资料文件 |
| `MusicCatalog` | 音乐对照表的增量合并与缺口记录 |
| `AssetIndex` | 扫描脚本中的背景 / CG / 立牌 / 音乐 key，对照本地资源 |
| `StoryUpdate` | 统一导入入口与 `UpdateReport` |

## 包内目录（与现有资料包对齐）

根目录可以是仓库根，也可以是 GitHub zipball 多出来的那一层。下面的文件有则合并，没有则跳过：

```
data/client_version.json
data/timeline_additions.json
data/operators_additions.json
data/unofficial/operator_professions_additions.json
data/stories/manifest.json
data/stories/events/<reviewId>/index.json
data/stories/events/<reviewId>/avg/*.txt
data/stories/events/<reviewId>/story/*.txt
data/stories/_shared/backgrounds/
data/stories/_shared/cgs/
data/stories/_shared/stickers/
data/music/key_map.json            # 或 key_map_additions.json，只追加带可播放 URL 的新 key
data/music/story_variables.json    # 或仓库根目录的 story_variables.json
```

也兼容把上述文件放在包根（不套 `data/`）的旧布局。`timeline.json` 若出现在包里，只按其 `stories` 数组做增量追加，不会替换应用自带的官方时间线。

## 合并规则

- **剧情与时间线**：新活动目录拷入覆盖层；`manifest.json` 与 `timeline_additions.json` 按 id 并集追加。已在官方 `timeline.json` 或现有覆盖层中的 id 会被跳过，避免覆盖 `official_*`。
- **干员与职业分支**：追加到 `operators_additions.json` 与 `unofficial/operator_professions_additions.json`，按 `name_zh` / `char_id` 去重，不改官方目录。
- **背景 / CG / 立牌**：包内 `_shared` 与活动目录直接拷贝，已有文件保留；脚本里出现但本地没有的资源记入报告缺口，不会被静默丢弃。
- **音乐对照**：从包内 `key_map` 只追加带 URL 的新 key；从 `story_variables` 只收下路径。没有核实过的播放地址不会写入可播放对照表（见 `data/music/key_gaps.json`）。已有 key 的 path/url 一律保留，不会整表覆盖。
- **clientVersion**：若包内提供 `client_version.json`，写入覆盖层，供设置页显示。

导入结果写在：

- `user/data/update_report.json`
- `user/data/music/key_map_additions.json`（仅新增且带核实 URL 的 key）
- `user/data/music/key_gaps.json`（无核实地址的 key）

设置页拉取完成后，状态文本会附带这次的新增与缺口摘要。播放器会从覆盖层再读一遍音乐对照，行为与原先一致：只播 loop，缺地址时静音占位。
