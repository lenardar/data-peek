---
name: data-peek
description: 在 macOS 上用 Data Peek 直接展示本地研究数据。用户说「给我看数据」「把这张表打开」「看看这个变量的分布或缺失率」「展示分组人数」、查看数据文件夹，或提到 Data Peek、DataPik、DTA Peek 时使用。适合 CHARLS 等本地 DTA、CSV、TSV、分隔 TXT、JSON、JSONL、NDJSON、RData、RDA、RDS。纯概念问答、仅要求后台计算、编辑数据或明确指定其他软件时无需打开窗口。
---

# Data Peek

目标是让用户直接在自己的 Mac 窗口里看到请求的数据。根据对话和本地文件确认路径，直接运行安装版。用户没有要求操作教程时，不要只贴命令。尊重“只在聊天里回答”或“不打开软件”的要求。

## 定位数据

- 优先用用户指定的文件、年份和模块。只有简称时，先查当前项目或已知目录。若使用分年份归档的 CHARLS 数据，在用户指定的数据目录下查找 `<年份>/data/extracted/`，常规模块在 `main`，血检在 `blood`。不同年份文件大小写和字段可能不同。先核实文件和字段，多个候选会改变结果时再询问。
- 用真实字段名传给 `--column`。中文概念不够明确时，先查变量标签、编码或问卷。可用 pandas 的 `pd.read_stata(path, iterator=True).variable_labels()` 只读 DTA 元数据。避免把跳题、未标注编码或特殊数值直接当作缺失。
- 文件夹请求只列目录，使用 `open` 加目录路径，不批量打开其中的文件。Excel 工作簿不受支持。

## 调用安装版

用命令行工具执行。GUI 和本地进程通信需要在允许访问 macOS 桌面的环境运行。使用绝对路径，正确引用空格、中文及 SQL。以下示例假定已将 CHARLS_ROOT 设为实际的 CHARLS 根目录，各行均为独立示例，按需求选一条。一个窗口会复用，最后停留在用户要看的视图。

```sh
"/Applications/Data Peek.app/Contents/MacOS/DataPeek" --cli open "$CHARLS_ROOT/2011/data/extracted/main"
"/Applications/Data Peek.app/Contents/MacOS/DataPeek" --cli open "$CHARLS_ROOT/2011/data/extracted/main/demographic_background.dta"
"/Applications/Data Peek.app/Contents/MacOS/DataPeek" --cli open "$CHARLS_ROOT/2011/data/extracted/main/demographic_background.dta" --column rgender
"/Applications/Data Peek.app/Contents/MacOS/DataPeek" --cli query "$CHARLS_ROOT/2011/data/extracted/main/demographic_background.dta" 'SELECT rgender, COUNT(*) AS n FROM data GROUP BY rgender ORDER BY n DESC'
```

- 要看单列、类别、分布、缺失率或密度图时，用 `open … --column`。程序按变量类型显示频数或密度图。列名匹配失败时，核对后重试。
- 要看筛选结果、分组或汇总时，用 `query`，只执行单条只读 SQLite SELECT，表名为 `data`，缺失为 NULL。引用带点号的 JSON 字段用双引号，比如 `"coverage.rate"`。DTA 按原始编码查询。预览最多 1,000 行、128 列，超宽表请明确指定列名。命令行没有 R 对象选择或数组展开参数，不能假定已选中某个非默认对象。
- 查看退出码和反馈。成功后简短说明已显示哪个文件、字段或查询。查询返回的行数是结果行数，不能作为样本数。若还要在聊天里报告具体结果，另行只读核实所需汇总，避免输出不必要的原始记录。失败时明确说明原因，不声称已经显示。
