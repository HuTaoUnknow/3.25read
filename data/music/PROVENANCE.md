# 剧情 BGM 来源说明

本目录缓存明日方舟剧情背景音乐，供本仓库的本地剧情播放器按脚本逐句对应播放。

## 对应关系

官方剧情脚本中的 `[PlayMusic(intro="$…_intro", key="$…_loop", volume=…)]` / `[StopMusic]`
决定每个对白位置应播放或停止的曲子。`$key` 通过官方客户端 `story_variables.json` 映射到资源路径，
再按 ASS——明日方舟剧情站（https://ass.m-j.bond/）相同的规则解析为 PRTS 上的 MP3 地址：

`https://static.prts.wiki/music/music/{Sound_Beta_2/Music/ 之后的相对路径}.mp3`

其中目录名 `AVG` 在 PRTS 上发布为 `avg`。ASS 章节 JSON（`ASSD/zh_CN/{storyTxt}.json`）里
`type: "playmusic"` 的 `key` 字段即为该解析后的 URL；播放器与 ASS 使用同一地址，并按当前章节、当前脚本位置切换。

若某 key 不在本地表中，会按该章 `storyTxt` 拉取 ASS JSON，按 PlayMusic 出现次序补全 URL。下载 404 时静音并保留「纯音乐」控件。

## 来源

- 键表：官方客户端 `gamedata/story/story_variables.json`（通过 Kengxxiao/ArknightsGameData 的非官方转储取得，与 PRTS「微件:Data_Audio」同源）。此转储仅作键→路径索引，不覆盖也不写入任何 official_* 字段。
- 音频文件：PRTS `static.prts.wiki/music/` 再发布的官方 Hypergryph / 塞壬唱片（MSR）BGM，与 ASS 播放地址一致。
- 未扫描、未复制、未解包官方游戏安装目录（例如 `E:\鹰角网络\...`）。

`cache/` 下的 MP3 为运行时按需缓存，请勿把官方安装目录中的音频放进来。

若某 key 已能从 story_variables 对到资源路径，但 PRTS / ASS 地址尚未核实（例如 404），不会写入 `key_map.json`，而是记入同目录的 `key_gaps.json`，避免播放器去请求无效链接。后续更新导入会按同一规则增量合并对照表，并刷新缺口报告。
