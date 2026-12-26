# Data Peek

轻量级 macOS 原生数据预览器，支持 Stata、分隔文本、JSON 和常见 R 数据文件。

[![构建 macOS DMG](https://github.com/lenardar/data-peek/actions/workflows/macos.yml/badge.svg)](https://github.com/lenardar/data-peek/actions/workflows/macos.yml)

![Data Peek 中的模拟调查表，左侧显示变量缺失率，右侧显示健康评分密度曲线和中位数](docs/screenshots/density.png)

点击列名就能看分布。示例中有 3,200 条模拟记录，健康评分缺失 119 条，右侧曲线使用其余 3,081 条记录。所有截图均使用虚构数据。

<details>
<summary>分类变量　查看地区频数和有效占比</summary>

![地区类别与频数条形图](docs/screenshots/categories.png)

</details>

<details>
<summary>只读 SQL　按年龄分组，查看人数和平均评分</summary>

![SQL 查询编辑框及分组结果](docs/screenshots/query.png)

</details>

<details>
<summary>JSON 树形视图　展开保障条款和嵌套数组</summary>

![JSONL 示例的记录树和数组字段路径](docs/screenshots/tree.png)

</details>

## 下载与安装

在 [GitHub Actions](https://github.com/lenardar/data-peek/actions/workflows/macos.yml) 打开最近一次成功的构建，登录 GitHub 后从 **Artifacts** 下载 `Data-Peek-macOS-universal`。解压后可在同一目录执行以下命令核对文件，然后打开 DMG，将 Data Peek 拖入 Applications。

```sh
shasum -a 256 -c Data-Peek-macOS-universal.dmg.sha256
```

支持 macOS 13.3 及以上，安装包包含 Apple Silicon 和 Intel 两种架构。当前构建使用 ad hoc 签名，未经 Apple 公证，macOS 可能阻止首次打开。也可以按下文从源码构建。

推送到 `main`、推送 `v*` 标签或在 Actions 手动运行都会生成 DMG 和 SHA-256 校验文件，构建产物保留 30 天。可使用 `bash scripts/package.sh` 在本地生成同样的通用安装包，输出到 `dist/`。

## 快速开始

在装有 Xcode Command Line Tools 的 Mac 上，从仓库根目录运行以下命令，用模拟数据体验预览和变量分布。

```sh
sh build.sh
./datapeek open examples/示例.jsonl --column coverage.rate
```

要复现截图中的模拟调查表，可在安装了 pandas 的 Python 环境运行 `python3 examples/survey.py`，再用 `./datapeek open Survey.dta --column score` 查看。

在 Finder 用「打开方式 → Data Peek」打开文件，或在 macOS 顶部菜单选「文件 → 打开…」（⌘O）。应用只读原文件，不改动 Stata 的默认关联。退出用 ⌘Q。

- 左侧按原始变量名或标签筛选，单击查看统计，缺失率按全表行数计算。空字符串和 Stata 数值缺失（含扩展缺失）统一为空。问卷自定义的拒答、不知道等数字仍作有效值。
- 上方占比以非缺失数为分母。数值不超过 60 种或标签字典大小至少约为唯一值数量的一半且不超过 2,000 种取值时列频数，其余数值显示高斯核密度曲线，虚线标记中位数。标准差是样本标准差。文本最多显示前 500 类，类别表超过内存预算则仅报告缺失。超过 50 万个有效数值时保留汇总，略去分布和分位数。
- 中间是全高数据表。点列名或左侧变量，在右侧查看统计。点右侧 × 关闭分布，点左上角「变量」折叠或展开搜索栏。每组最多 24 列，右下角箭头换组。勾选切换取值标签。点号表示空值。
- SQL 使用 SQLite 单条只读 SELECT，表名 data，列值为原始编码，缺失为 NULL。自动示例根据首次进入 SQL 时的变量生成。双击左侧变量插入列名。结果最多显示 128 列、1,000 行且受约 6 MB 预览预算限制。CSV 只保存预览，分批可用 LIMIT 和 OFFSET。超过 1,900 列的表请明确指定列，星号只支持 COUNT(*)。

例如在 2011 年基本信息表运行

```sql
SELECT rgender, COUNT(*) AS n, COUNT(ba002_1) AS with_birth_year
FROM data GROUP BY rgender ORDER BY n DESC
```

## 兼容与测试

支持小端 DTA 113–115、117–119 的固定长度字段，不支持 strL。旧格式非 ASCII 字符按 GB18030 优先解码，其他语种可能乱码。格式 119 未在本批文件验证。面向本地可信研究文件。只在本机 Apple Silicon 上编译测试。

按块读取，统计和 SQL 在后台运行，有内存保护阈值。200 MB 是设计预算，系统窗口、缓存与查询开销随使用情况变化，无进程级硬限制。首次读取外接盘可能慢于热缓存测试。

在本目录运行 `sh build.sh` 生成本机签名的应用。无需安装包或后台服务。`sh smoke.sh` 是可选的 GUI 自动测试，依赖本地 CHARLS 数据及特定的归档结构。运行前设置 `export CHARLS_ROOT="/path/to/CHARLS"`。引擎检查可运行

```sh
clang++ -std=c++17 -O2 -fobjc-arc -framework Foundation -lsqlite3 -lz test.mm -o /tmp/dpeektest
find "$CHARLS_ROOT" -iname '*.dta' -exec /tmp/dpeektest {} +
```


密度图使用全部非缺失值，带宽按 Silverman 经验公式确定。极端值拉长横轴时会优先展示 Q1 − 3×IQR 到 Q3 + 3×IQR 的主体范围，图下方标注图外记录数，勾选「全范围」即可切回。核平滑的尾部可能延伸到实际最小值或最大值之外。均值、分位数等显示约 5 位有效数字，不改变查询值。

## CSV、TSV 和 TXT

选择「文件 → 打开…」或按 ⌘O。第一条非空记录作为列名，支持逗号、Tab、分号和竖线分隔。可读取 UTF-8（含 BOM），无效 UTF-8 会尝试 GB18030。允许双引号字段内的分隔符和换行，用两个双引号表示一个双引号。空列名补为 column_N，重复名称追加编号。记录列数不一致时显示出错的记录号。

- 只把空字段（含空引号）视为缺失。忽略空白行，保留空格、NA、NULL、点号等文本。全列的非空值均为数字才推断为数值。前导零编号、超过 15 位的整数按文本读取。预览保留原始格式。SQL 数值采用双精度，列名有空格或标点时请用双引号括起。
- 后台顺序扫描一次建立稀疏行索引、推断列类型并统计缺失，完成后即可浏览。文件不导入数据库，不生成源文件旁的缓存。第一版支持最多 20,000 列，记录不超过 2 MiB，索引最多 50 万个定位点。无表头、UTF-16、Excel 工作簿请先转为带列名的 UTF-8 CSV。
- 可用 `clang++ -std=c++17 -O2 -fobjc-arc -framework Foundation -lsqlite3 -lz TestCSV.mm -o /tmp/testpeekcsv && /tmp/testpeekcsv` 测试解析、查询与百万行跳转。测试会临时写入约 61 MB 合成数据，完成后移除。

## JSON 与 JSONL

打开 `examples/示例.jsonl` 即可试用，内容为虚构示例。支持 UTF-8 的 .json、.jsonl、.ndjson。顶层数组的元素各占一行，单个对象占一行。对象字段合并，嵌套路径用点号分隔。键本身的点、方括号和反斜线会转义。字符串保留为文本，缺少字段、null 和空字符串在表格中统一计作缺失，在树形视图中可查看原始类型。

- 单击数组单元格，或选中行并点「树形」。点击节点展开或收起，可切换记录、搜索本记录的路径或内容、复制路径。每页 150 个节点，数组下标从 0 开始。树形视图读取原文件，因此预览期间请保持源文件可用且不变。
- 在原始表格中右键数组选「展开为表格」，也可以从顶部菜单选择数组。一次展开一个数组，保留父记录字段，每个元素一行。空数组、字段缺失或非数组的记录不产生展开行。数组元素内部的子数组仍显示摘要。切回「原始记录」恢复。展开后树形显示对应的原始父记录。
- 点击「导出整表」可导出当前全部表格行，包括超过 1,000 行的展开结果。SQL 页的「导出 CSV」仍然只保存预览。SQL 引用带点号的列名需要双引号，例如 `SELECT city, AVG("drugs.rate") FROM data GROUP BY city`。
- 首次打开需要扫描并写入匿名临时缓存，关闭或切换文件后释放。最多 4,096 个合并字段、80 层以内、单字符串上限 512 KiB、单行约 2 MiB。树形展示超长文本时截短。极大嵌套数组可分页浏览，切页需重扫当前记录。

## RData、RDA 与 RDS

使用应用内置的只读解析器，无需安装或启动 R。支持常见的 XDR 二进制版本 2、3（gzip 或无压缩）。多对象文件从上方菜单选择数据框、二维矩阵或原子向量。因子转为标签，逻辑值显示 TRUE / FALSE，常见 Date 转为日期，NA 计入缺失。行名和自定义属性不保留，特殊类可能显示底层值。

这是表格预览器，不能恢复完整 R 工作空间。含函数、环境、复杂列表、特殊 ALTREP 或其他不支持的对象时可能无法打开；不支持 ASCII、xz 或 bzip2 序列化。R 解压缓存上限 1 GiB，单个临时表缓存上限 2 GiB。切换对象会重新扫描文件。200 MB 是单进程预算，有内存保护检查，不是系统硬上限。

本机回归测试使用 `Rscript --vanilla examples/fixtures.R` 生成合成数据，再执行 `IMPORT_TEST=1 sh smoke.sh`（还需设置 CHARLS_ROOT）。独立引擎测试用 `clang++ -std=c++17 -O2 -fobjc-arc -framework Foundation -lsqlite3 -lz TestPages.mm -o /tmp/peekpages && /tmp/peekpages`。

## 文件夹浏览

从屏幕顶部选「文件 → 打开文件夹…」（⇧⌘O）。左侧「文件」按名称显示当前目录，点小三角展开子目录，可同时展开多个分支。单击只选中，双击支持的数据文件才会加载它。切换目录保留当前表格，成功打开另一张表后替换当前数据。切换「文件 / 变量」保留展开状态。向上箭头进入上一级，刷新按钮重新列出已展开的目录。

搜索只匹配已列出的文件名，不扫描未展开目录或文件内容。隐藏文件不显示，不支持的文件及符号链接显示为灰色。为控制内存，目录树累计最多列出 20,000 项，遇到限制可直接打开所需子目录。回归测试用 `FOLDER_TEST=1 sh smoke.sh`，需设置 CHARLS_ROOT。

## 从 Agent 或终端控制窗口

在项目目录运行 `./datapeek`，也可以从其他目录用启动脚本的绝对路径。文件路径支持绝对路径、相对路径和空格。无需安装后台服务或修改 PATH。

```sh
folder="$CHARLS_ROOT/2011/data/extracted/main"
file="$folder/demographic_background.dta"
./datapeek open "$folder"
./datapeek open "$file"
./datapeek open "$file" --column rgender
./datapeek open "$file" --column ba002_1
./datapeek query "$file" 'SELECT rgender, COUNT(*) AS n FROM data GROUP BY rgender ORDER BY n DESC'
./datapeek open examples/示例.jsonl --column coverage.rate
```

打开目录只列文件名。文件命令会读取指定表，替换当前预览。列名按原始字段名定位，优先精确匹配，其次允许大小写不同的唯一匹配。查询在 SQL 页执行，使用与手动查询相同的只读限制。结果表只在窗口内显示，终端返回状态、行数或选中列的汇总。成功退出码为 0，错误为非零。

窗口运行时通过 macOS 当前用户私有临时目录内的 Unix 域套接字接收本地命令，不监听网络端口。同一用户的本地程序可以发起请求。退出应用后停止接收。首次运行时如果没有可用的新版本窗口，会启动一个新窗口，不关闭已打开的旧版。请求串行执行，客户端最长等待响应 180 秒，超时不会主动终止窗口。
