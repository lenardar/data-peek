# Data Peek

**代码都交给 AI 跑了，想看一眼数据，还得自己打开 RStudio 或 Stata 吗？**

> 给我看看健康评分这一列，缺了多少，分布长什么样？

装好 Data Peek 和 [Codex Skill](skills/data-peek)，在聊天里说一句，Codex 就能在 Mac 上调出原表，定位到这一列，把缺失率和分布图放在旁边。

**[下载 Mac 版 DMG](https://github.com/lenardar/data-peek/releases/latest/download/Data-Peek-macOS-universal.dmg)**　[版本记录](https://github.com/lenardar/data-peek/releases)　[使用指南](docs/guide.md)

支持 macOS 13.3 及以上，适用于 Apple Silicon 和 Intel。安装包未经 Apple 公证，首次打开可能受到系统限制。

![Data Peek 显示模拟调查数据、各列缺失率和健康评分的密度曲线](docs/screenshots/density.png)

支持 DTA、CSV、TSV、分隔文本、JSON、JSONL 和常见 RData / RDS 文件。也可以独立使用，点列名看分布，用只读 SQL 筛选和汇总。

[更多截图](docs/guide.md#界面截图)　[从源码构建](docs/guide.md#从源码构建)　[命令行用法](docs/guide.md#从-agent-或终端控制窗口)
