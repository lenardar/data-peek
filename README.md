# Data Peek

English · [简体中文](README.zh-CN.md)

**If AI runs the code, why open RStudio or Stata just to peek at the data?**

Data Peek is a lightweight, native macOS viewer for research data. Click a column to see missing values and its distribution alongside the original table. Or ask Codex with the [Data Peek skill](skills/data-peek):

> Show me the health scores. How many are missing, and what does the distribution look like?

**[Download for Mac](https://github.com/lenardar/data-peek/releases/latest/download/Data-Peek-macOS-universal.dmg)** · [Releases](https://github.com/lenardar/data-peek/releases) · [User guide (中文)](docs/guide.md)

![Data Peek showing a simulated survey, missing rates by column, and a density curve for health scores](docs/screenshots/density.png)

Open DTA, CSV, TSV, delimited text, JSON, JSONL, and common RData and RDS files. Filter and summarize data with read-only SQL. Files stay on your Mac.

Requires macOS 13.3 or later on Apple silicon or Intel. The app is not notarized by Apple, so macOS may block it on first launch.

[More screenshots](docs/guide.md#界面截图) · [Build from source](docs/guide.md#从源码构建) · [CLI examples](docs/guide.md#从-agent-或终端控制窗口)
