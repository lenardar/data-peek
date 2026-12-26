# Data Peek

[English](README.md) · 简体中文

**代码都交给 AI 跑了，想看一眼数据，还得自己打开 RStudio 或 Stata 吗？**

Data Peek 是一款轻量的 Mac 原生数据查看器。点一下列名，就能对照原表看缺失率和分布。也可以通过 [Data Peek 技能](skills/data-peek) 直接问 Codex：

> 给我看看健康评分这一列，缺了多少，分布长什么样？

**[下载 Mac 版 DMG](https://github.com/lenardar/data-peek/releases/latest/download/Data-Peek-macOS-universal.dmg)**　[版本记录](https://github.com/lenardar/data-peek/releases)　[使用指南](docs/guide.md)

![Data Peek 显示模拟调查数据、各列缺失率和健康评分的密度曲线](docs/screenshots/density.png)

支持 DTA、CSV、TSV、分隔文本、JSON、JSONL 和常见 RData / RDS 文件。数据在本机只读打开，可用 SQL 筛选和汇总。

支持 macOS 13.3 及以上，适用于 Apple Silicon 和 Intel。安装包未经 Apple 公证，首次打开可能受到系统限制。

[更多截图](docs/guide.md#界面截图)　[从源码构建](docs/guide.md#从源码构建)　[命令行用法](docs/guide.md#从-agent-或终端控制窗口)
