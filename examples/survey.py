"""Generate a fictitious survey for local previews. Requires pandas."""
import random
import pandas as pd

rng = random.Random(17)
rows = []
for i in range(3200):
    area = rng.choices([1, 2, 3, 4, 5], weights=[36, 27, 19, 11, 7])[0]
    age = int(rng.triangular(20, 88, 52))
    score = round(rng.gauss(64 if area < 3 else 45, 9), 1)
    rows.append([f"P{i+1:04d}", area, age, score if rng.random() > .03 else None,
                 round(rng.uniform(5, 9), 1), rng.randrange(7), rng.randrange(13),
                 rng.randint(1000, 15000), rng.randint(0, 5), rng.randint(1, 4)])
labels = dict(participant="受访者编号", region="所在地区", age="年龄（岁）",
              score="健康评分", sleep="睡眠时长（小时）", exercise="每周运动天数",
              visits="全年就诊次数", steps="日均步数", household="同住人数", wave="调查轮次")
pd.DataFrame(rows, columns=labels).to_stata("Survey.dta", write_index=False, version=118,
    variable_labels=labels, value_labels={"region": {1:"东部", 2:"南部", 3:"中部", 4:"西部", 5:"北部"}})
