# 《世界带战（Wrold War）》V1.0.0 设计稿

> 依据：[`rule_zh.md`](rule_zh.md)（V1.0.0）
> 本轮在底层类之上加入 RPS 回合引擎、控制台 UI、AI 控制器、三种模式和 debug。
> 说明：“世界带战”和“Wrold War”是刻意保留的写法，不是笔误。

## 0. 本轮更正（先看）

### 0.1 旧稿错在哪里

| 旧稿说法 | 实际规则 | 影响 |
|---|---|---|
| 己方军队不能进入有敌军的顶点 | 可以共存；双方军队可以同时在同一个顶点 | 移动、攻击、占领全部要改 |
| 攻击相邻顶点的敌军 | 攻击**同一顶点**的敌军 | 攻击不需要相邻，只需要同格 |
| 移动进入无敌军国家即占领 | 占领是**单独一步**；军队先进去，下一/后续动作再占领 | 征服一个有守军地区至少 3 步 |
| V1.0.0 用 12 领土 | V1.0.0 只做 5 个国家：3 大陆 + 2 岛，加 1 个公海顶点 | 地图、测试、README 全改 |

### 0.2 正确动作序列

打下一个有守军的敌国，典型过程：

1. **移动**：把己方军队移动到目标顶点；目标可以已有敌军，双方共存，归属不变。
2. **攻击**：在同一个顶点攻击敌方军队，消灭 1..min(己方该格军队, 敌方该格军队)；攻击方不损失，归属不变。
3. 敌人可能在轮到自己时**招募/调动/反击**；所以攻击到 0 后不一定马上能占。
4. **占领**：当己方军队在该国、该格敌方军队为 0、且该国不属于己方时，花一步把归属改成己方。

空的无主国：移动进去，再花一步占领。
空的敌国（0 敌军）：移动进去，再花一步占领。
有敌军的国家：移动进去 → 攻击到 0 → 占领；中间对手可以反抗。

### 0.3 当前实现范围

已完成：

- 5 国 + 公海地图，3 大陆 + 2 岛，8 条边。
- 底层类：`Territory`、`Player`、`GameMap`、`GameState`。
- `GameState` 的动作原语：建国、帮建国、移动、攻击、占领、建军、工业革命。
- `Action`：合法动作枚举、执行和可读描述。
- `Rps`：石头/剪刀/布、平局、赢家。
- `Console`：棋盘、RPS 输入、两级动作向导、退出。
- `Controller`：`HumanController` / `AiController`。
- `GameEngine`：RPS 回合循环、每轮一个动作、动作上限、debug 校验、结果。
- 三种模式：`pvp`、`pvai`、`aivai`；`--debug` 输出详细状态。

未完成：

- 正式单元/场景/随机测试。
- 存档/读档、终局重开、动作日志/回放。
- 联机、国家技能、完整世界地图。
- AI 的搜索/评估调优与平衡。

---

## 1. 规则形式化

### 1.1 地图：5 个国家 + 1 个公海

| id | code | 名称 | 类型 |
|---|---|---|---|
| 0 | FRA | France | 大陆 |
| 1 | GER | Germany | 大陆 |
| 2 | IND | India | 大陆 |
| 3 | JPN | Japan | 岛国 |
| 4 | AUS | Australia | 岛国 |
| 5 | OCEAN | Ocean | 公海 |

邻接：

- 大陆 3 国两两相邻：FRA-GER、FRA-IND、GER-IND。
- 岛国只连公海：JPN-OCEAN、AUS-OCEAN。
- 公海连所有国家：OCEAN-FRA、OCEAN-GER、OCEAN-IND、OCEAN-JPN、OCEAN-AUS。
- 边数：大陆 3 条 + 国家到公海 5 条 = 8 条。
- 大陆到岛国必须经公海，2 步；岛国到岛国也必须经公海，2 步。

初始：5 国全部无主、0 军；公海无主、0 军；双方都未建国。

### 1.2 状态模型

每个顶点（Territory）保存：

- `id_`、`code_`、`name_`、`type_`（Mainland / Island / Ocean）
- `owner_`：`Nobody` / `One` / `Two`；公海永远是 `Nobody`
- `armies_[2]`：双方各自在该顶点的军队数；**双方可以同时非零**

关键：**归属和军队是两件独立的事**。

- 一个顶点可以双方都有军队。
- 一个国家可以被 P2 拥有，但 P1 有军队在里面（入侵中，尚未占领）。
- 一个国家可以被 P1 拥有，P2 也可以有军队在里面（P2 入侵中）。
- 一个国家可以 0 军但仍归某方。
- 公海可以双方都有军队，但没有归属。

玩家（Player）保存：

- `id_`、`founded_`、`industryLevel_`（0..3）。
- 军队上限 = 工业革命次数 + 1，最大 4。
- 总军队 = 该玩家在所有顶点（含公海）的军队之和。

### 1.3 动作表

所有动作的隐含前提：动作方是当前轮猜拳的赢家；一次胜利只做一个动作。
当前代码还没有引擎，因此 `GameState` 的方法只校验动作本身，不校验“轮到谁”。

| 动作 | 前置 | 效果 |
|---|---|---|
| 建国 Found | 未建国；目标是国家；目标无主 | 归属=己方；该格己方 +1 军；己方 founded=true |
| 帮建国 HelpFound | 己方已建国；对方未建国；目标是国家；目标无主 | 归属=对方；该格对方 +1 军；对方 founded=true |
| 移动 Move | 己方在该格有 ≥1 军；目标相邻；k∈[1, 己方该格军队] | 源 -k；目标 +k；**归属不变、不触发战斗**；目标可以有敌军 |
| 攻击 Attack | 己方在该格有 ≥1 军；敌方在该格有 ≥1 军；k∈[1, min(己方, 敌方)] | 敌方该格 -k；己方不变；**归属不变**；不移动 |
| 占领 Occupy | 目标是国家；己方在该格有 ≥1 军；敌方在该格为 0；目标不属于己方 | 归属=己方；军队不变；**单独一步** |
| 工业革命 IR | 已建国；IR<3；目标是自己拥有的国家 | IR+1；上限+1；目标格己方 +1 军（免费军） |
| 建军 Recruit | 已建国；总军队<上限；目标是自己拥有的国家 | 目标格己方 +1 军 |

补充：

- 移动是一个源、一个目标、一个 k；不能分兵，不能一个动作动两个地区。
- 移动可以进入有敌军的顶点；进入后双方共存，不自动开战，也不改变归属。
- 攻击只在“当前顶点”发生，不需要相邻；攻击方不损失；攻击不移动、不占领。
- 占领要求军队已经在该国；不能从相邻地区直接“远程占领”。
- 占领对无主国和敌国都适用；只要该格没有敌方军队。
- 公海不能被建国、不能被占领；但可以驻军、被攻击、作为攻击发生地。
- 建国/帮建国只检查“目标无主”，不检查“目标没有外国军队”；因为共存是合法状态。
- 建军/工业革命的免费军只检查“目标归自己”，不检查“目标没有敌军”；被入侵的国家可以补军。
- 帮建国是可选动作；窗口很窄（见 2.5）。

**动作经济**：一次 RPS 胜利只做一件事。移动进去、攻击、占领是三个独立动作。
上限最多 4 军，攻击又不损失，所以 V1.0.0 的节奏是“少量军队、关键点、反复争夺”，不是堆兵。

### 1.4 回合流程

```
[开始] 双方未建国
   ↓
[猜拳] 平局重猜（不消耗动作）
   ↓ 赢家 = 行动方
[行动] 未建国 → 只能建国
       已建国 → 移动 / 攻击 / 占领 / 建军 / 工业革命
                + 可选：帮对方建国（仅当对方未建国）
   ↓
[结算] 执行一个动作 → 检查胜负
   ↓ 未结束
[下一轮] → 猜拳
```

- `GameEngine` 已实现这一层：RPS、轮到谁、每轮一个动作、平局、终局停止。
- 动作历史/日志、终局重开仍未做。

### 1.5 胜负

- 失败：某玩家已建国，且拥有的国家数为 0。
- 胜利：对方失败。
- 未建国者不会失败（没有国家可丢）。
- 即使还有军队在公海或其他顶点，只要拥有国家数为 0，就算失败。
- 归属只在“建国 / 帮建国 / 占领”时变化；只有占领可能让对手归零，所以占领后必须检查。
- 终局后不再接受动作。

### 1.6 全局不变量

1. 所有军队数 ≥ 0。
2. 公海 `owner == Nobody`；公海不能被建国/占领。
3. 国家 `owner ∈ {Nobody, One, Two}`。
4. 归属与军队独立：双方军队可以同时在同一顶点；不要求“有军就归谁”。
5. 每个玩家总军队（含公海）≤ 工业革命次数 + 1；V1.0.0 最大 4。
6. 工业革命等级 ∈ [0,3]。
7. 拥有国家数 > 0 ⇒ 已建国。
8. 非终局时，已建国 ⇒ 拥有国家数 > 0。
9. `winner != Nobody` ⇔ 终局。
10. 地图邻接对称、无自环；3 大陆两两相邻；2 岛只连公海；公海连所有国家。

这些不变量由 `GameState::validate` 和 `GameMap::validate` 检查；`--debug` 在每个动作后调用。

### 1.7 攻击的 k 选择

- 规则允许消灭 1..min(己方该格军队, 敌方该格军队)。
- 多杀永远不亏，当前最优总是最大值；保留 k 是为了规则完整和未来技能。
- UI 以后默认给最大值，但仍允许选择。

---

## 2. 边界与当前假设

### 2.1 被入侵的国家可以建军

规则原文只说“在已占领国家选择一个建 1 军”，没有要求“该地无敌军”。
本轮实现按原文：只要目标归自己、总军队<上限，就可以建军；即使该格有敌军。

同理，工业革命的免费军也可以放在有敌军驻守的己方国家。

这会让“攻击到 0 → 对方招募 → 再攻击”的拉锯合法；`GameState` 的规则和 `--debug` 对局都能观察到。

### 2.2 建国/帮建国只要求“无主”

规则的“未占领”按“没有归属”理解，不按“没有军队”理解。
因此，如果目标国家无主但已有外国军队，仍然可以建国/帮建国；建国后双方军队共存。

这是共存规则的自然结果；正常开局很少遇到。

### 2.3 公海

- 公海是普通顶点：可以移动进去、可以双方共存、可以被攻击、可以从公海攻击。
- 公海没有归属：不能被建国、不能被占领、占领条件不适用。
- 公海军队计入总军队上限。

### 2.4 占领无主国和敌国

两者用同一个动作：

- 目标是国家；
- 己方在该格有军队；
- 敌方在该格没有军队；
- 目标不属于己方。

无主国满足“不属于己方”，所以可以占领；敌国同理。

### 2.5 帮建国窗口

P1 第一次赢只能建国；从 P1 第二次赢开始、到 P2 第一次赢之前，P1 才有机会帮建国。
窗口最多几轮，取决于 P1 连赢几次。V1.0.0 按原文实现；V1.1 可考虑调整。

### 2.6 当前假设清单

| # | 问题 | 当前实现 | 如果不对，怎么改 |
|---|---|---|---|
| 1 | 被入侵的己方国家能否建军 | 能 | `canRecruit`/`canIndustrialize` 加“敌方军队为 0”检查 |
| 2 | 无主国但有外国军队，能否建国 | 能 | `canFound`/`canHelpFound` 加“双方军队为 0”检查 |
| 3 | 公海能否发生攻击 | 能 | 攻击/移动加 `isOcean` 限制 |
| 4 | 能否在非自己拥有的顶点攻击 | 能 | 攻击加“目标归自己/无主”等限制 |
| 5 | 攻击方是否可能损失 | 不损失（按原文） | 改攻击结算 |
| 6 | 占领是否必须相邻 | 不必须；军队已在当地 | 改占领前置 |
| 7 | 行动方是否只能移动一次 | 是；API 单源/单目标 | 已实现 |

---

## 3. 代码结构

### 3.1 分层

```
+------------------------------------------+
| GameEngine (RPS, turn loop, modes)       |
+------------------------------------------+
| Controller (Human/AI) + Console          |
+------------------------------------------+
| Action + GameState                       |
+------------------------------------------+
| GameMap / Territory / Player / Types     |
+------------------------------------------+
```

四层都已实现：`GameEngine` 负责轮次和模式，`Action` 负责合法动作，`GameState` 负责规则原语，底层类是状态。

### 3.2 类与职责

| 类 | 私有状态 | 关键方法 |
|---|---|---|
| `Territory` | id、code、name、type、owner、双方军队 | `getArmyCount`、`addArmy`、`removeArmy`、`canBeOccupiedBy`、`hasEnemyArmy` |
| `Player` | id、founded、IR 等级 | `getArmyLimit`、`canIndustrialize`、`increaseIndustryLevel` |
| `GameMap` | 顶点表、邻接表、国家列表、公海 id | `getTerritory`、`areAdjacent`、`getNeighborIds`、`validate` |
| `GameState` | 地图、两名玩家、胜者 | `found`、`helpFound`、`moveArmies`、`attack`、`occupy`、`recruit`、`industrialize`、`validate` |
| `Action` | 类型、目标/源、数量 | 工厂方法、getter、`operator==` |
| `Console` | 输入/输出指针、debug、quit | `renderState`、`promptRps`、`promptAction`（两级向导）、`print*` |
| `PlayerController` | 抽象接口 | `isHuman`、`chooseRps`、`chooseAction` |
| `HumanController` | `Console` 指针 | 委托控制台输入 |
| `AiController` | RNG 指针 | 随机 RPS、启发式动作评分 |
| `GameEngine` | 对局、两个控制器、控制台、动作上限 | `run`、`playTurn`、`resolveRps` |

`ActionType`、`RpsChoice` 是枚举；`collectActions`、`applyAction`、`describeAction`、`rpsWinner` 是自由函数。
所有 class 的属性都是 `private`；只通过方法访问。方法名用 camelCase，类名用 PascalCase，私有成员用 camelCase + 后缀 `_`。

### 3.3 关键实现点

- `Territory::canBeOccupiedBy`：国家 + 己方军队>0 + 敌方军队=0 + 归属≠己方。
- `GameState::canAttack`：同一顶点上己方≥k、敌方≥k；不检查相邻、不检查归属。
- `GameState::canMove`：源己方≥k、目标相邻、k>0；不检查目标敌军。
- `GameState::canOccupy`：委托 `canBeOccupiedBy`；不移动军队。
- `GameState::canRecruit`：已建国 + 总军队<上限 + 目标归己；不检查敌军。
- `GameState::canIndustrialize`：已建国 + IR<3 + 目标归己；不检查总军队。
- `GameState::checkVictory`：已建国且国家数=0 的玩家失败；占领后调用。
- `GameMap::validate`：6 顶点、5 国家、3 大陆、2 岛、1 公海、8 条边、邻接对称、岛只连公海、公海连所有国家。

### 3.4 上层：RPS、模式、AI、debug

- RPS：1=Rock、2=Scissors、3=Paper；相同为平局，重投；赢家做一个动作。
- 模式：
  - `pvp`：同一终端热座，两个 `HumanController`。
  - `pvai`：`HumanController` + `AiController`，`--human 1|2` 选边。
  - `aivai`：两个 `AiController` 自动对局。
- AI：RPS 随机；动作评分优先级约为占领 > 攻击 > 入侵/扩张 > 工业革命/建军；同分随机。
- debug：每轮打印棋盘、RPS 选择、合法动作数；每个动作后调用 `GameState::validate`。
- `--max-actions` 防卡死；达到上限判平局；RPS 连续平局也有上限。
- 仍未做：动作历史/日志、终局重开、存档、正式测试。
- 性能/内存不需要担心：6 个顶点、2 名玩家。

---

## 4. 构建与代码规范

### 4.1 目录

```
wrold_war/
├─ .github/workflows/ci.yml
├─ .clang-format
├─ .clang-tidy
├─ .editorconfig
├─ .gitattributes
├─ .gitignore
├─ LICENSE
├─ Makefile
├─ compile_flags.txt
├─ README.md
├─ README.en.md
├─ CHANGELOG.md
├─ docs/
│  ├─ design_v1.md
│  └─ rule_zh.md
├─ include/
│  ├─ Types.h
│  ├─ Territory.h
│  ├─ Player.h
│  ├─ GameMap.h
│  ├─ GameState.h
│  ├─ Action.h
│  ├─ Rps.h
│  ├─ Console.h
│  ├─ Controller.h
│  └─ GameEngine.h
├─ src/
│  ├─ Territory.cpp
│  ├─ Player.cpp
│  ├─ GameMap.cpp
│  ├─ GameState.cpp
│  ├─ Action.cpp
│  ├─ Rps.cpp
│  ├─ Console.cpp
│  ├─ Controller.cpp
│  ├─ GameEngine.cpp
│  └─ main.cpp
└─ tests/
   └─ smoke.sh
```

### 4.2 命令

```
make
make run                          # pvp
make run ARGS="--mode pvai"       # P1 human, P2 AI
make run ARGS="--mode pvai --human 2"
make run ARGS="--mode aivai --seed 1"
make run ARGS="--mode pvai --debug"
make test                         # 冒烟测试
make clean
```

`compile_flags.txt` 给 clangd/编辑器提供 `-xc++`、`-std=c++17` 和 `-Iinclude`；`-xc++` 让 `.h` 按 C++ 解析，而不是按 C 头文件解析。如果仍报找不到 `GameMap.h`，重启语言服务器或重新打开窗口。

- C++17；`g++`；`-Wall -Wextra -Wpedantic`。
- `pvp` 两位玩家输入 RPS，赢家通过两级动作向导选择动作；`pvai` 人类/AI 对战；`aivai` 自动对局。
- `--debug` 打印完整棋盘、RPS 选择、合法动作数，并在每个动作后跑 `validate`。
- `q` 在 RPS/动作提示处退出；`--max-actions` 防止卡死。

### 4.3 代码规范

- 所有 `.h`、`.cpp`、`Makefile` 只用纯 ASCII；注释和字符串也用英文 ASCII。
- 类名 PascalCase；方法/变量 camelCase；私有成员 camelCase + 后缀 `_`；不使用 snake_case。
- 头文件用 `#ifndef` / `#define` 保护，不用 `#pragma once`。
- `std::array` 不使用 `[]`，统一用 `.at()`。
- 只读字符串参数/返回值用 `std::string_view`。
- 所有 class 属性 private。
- 缩进 2 空格；列宽 120；风格参考仓库里的 `.clang-format`。
- 布尔查询用 `[[nodiscard]]`，调用方必须处理结果。
- 规则错误用 `bool` 返回值表示；异常只用于非法 id/程序错误。

---

## 5. 当前状态与下一步

### 5.1 已完成

- 规则更正：共存、同格攻击、独立占领、5 国地图。
- `Types.h`：类型、玩家、顶点 id、常量。
- `Territory`：归属 + 双方军队 + 占领条件。
- `Player`：建国、工业革命、军队上限。
- `GameMap`：5 国 + 公海、邻接、校验。
- `GameState`：7 个动作原语、总数/领土数、胜负、校验、重置。
- `Action` / `Rps`：合法动作枚举、动作执行/描述、RPS 判定。
- `Console` / `Controller`：棋盘、输入、两级动作向导、人类/AI 控制器。
- `GameEngine`：RPS 回合循环、每轮一个动作、动作上限、debug 校验。
- 三种模式：`pvp`、`pvai`、`aivai`；AI 启发式评分。
- `Makefile`、README（中/英）、Changelog。
- 仓库工程化：MIT LICENSE、GitHub Actions CI、冒烟测试、`.gitignore`/`.editorconfig`/`.gitattributes`。

### 5.2 下一步

1. 正式测试：动作枚举、RPS、AI 评分、三种模式、随机不变量。
2. 存档/读档、终局重开、动作日志/回放。
3. AI 搜索/评估调优与平衡试玩。
4. 国家技能、完整世界地图、联机等更大版本内容。

---

## 6. 测试计划（下一轮）

### 6.1 地图/状态

- 6 顶点、5 国、3 大陆、2 岛、1 公海、8 条边。
- 大陆两两相邻；岛只连公海；公海连所有国家；邻接对称、无自环。
- 初始全无主、0 军、双方未建国。

### 6.2 动作

- 建国：只能无主国；+1 军；founded。
- 帮建国：己方已建国、对方未建国；对方 +1；对方不能再次建国。
- 移动：目标可以有敌军；不改变归属；k 边界；不能分兵；可搬空。
- 攻击：目标必须有敌军；k 边界；攻击方不变；归属不变；公海也能打。
- 占领：己方有军、敌方 0 军、非己方；无主/敌国都可；占领后归属改变、胜利检查。
- 建军：总军队<上限；可在被入侵的己方国家建军。
- 工业革命：3 次封顶；上限+1；免费军；可在被入侵的己方国家放。
- 胜负：最后一块领土被占领；公海残军不阻止失败；未建国者不判负。

### 6.3 场景

- 共存 → 攻击到 0 → 对方招募 → 再攻击 → 占领 → 胜利（当前规则已支持）。
- 移动进敌国但 0 敌军 → 不自动占领 → 下一步占领。
- 公海 2 步到岛国；公海双方共存/攻击。
- 帮建国 + 工业革命。
- 非法动作返回 false 且状态不变。

### 6.4 不变量/随机

- 随机执行合法动作，每次后 `validate`。
- 随机非法动作必须返回 false 且状态快照不变。
- `canX` 与 `X` 的一致性：can 为真时 X 应成功。

### 6.5 RPS / 模式 / AI

- RPS：三种胜负关系、平局重投、赢家只能做一个动作。
- 模式：`pvp` 双人脚本输入；`pvai` 人类/AI 交替；`aivai` 自动跑完或达到动作上限。
- AI：`chooseAction` 必须返回合法动作；同分随机但固定 seed 可复现。
- CLI：`--help`、`--seed`、`--max-actions`、`--human 1|2`、非法参数。
- debug：每个动作后 `validate` 不报错；棋盘/RPS/合法动作数输出存在。

---

## 7. 风险与取舍

| 风险 | 影响 | 应对 |
|---|---|---|
| 3 步征服节奏慢 | 体验拖沓 | 5 国小地图；测试实际动作数；必要时调地图/规则 |
| 共存状态复杂 | bug 多 | 状态不变量 + `--debug` + 测试覆盖 |
| 攻击方零损失 | 先手强 | 按原文实现；试玩后再讨论变体 |
| 被入侵国可建军 | 拉锯 | 先按原文；如果太拖，加“无敌军才能建军” |
| 建国目标有外国军队 | 少见但怪 | 先允许；如果不符合预期，加检查 |
| 代码 ASCII/文档中文 | 维护成本 | 代码统一 ASCII；文档中英分开 |
| 过度设计 | 进度慢 | 本轮只做底层类，不做引擎/UI |

---

## 8. 待确认

1. 被入侵的己方国家能否**建军/放免费军**？当前实现：能（按原文没有禁止）。
2. 无主国里已有外国军队时，能否**建国/帮建国**？当前实现：能（“未占领”=无归属）。
3. 公海能否发生**攻击**？当前实现：能（公海也是顶点，只是不能占领）。
4. 能否在**自己拥有的国家**攻击入侵的敌军？当前实现：能（同格攻击，不看归属）。
5. 攻击方是否真的**零损失**？当前实现：是（按原文“仅减少敌方军队”）。
6. 行动顺序/RPS 规则是否按“猜拳直到非平局，赢家做一个动作”实现？当前 `GameEngine` 按此实现。

---

## 附录 A：地图邻接

```
FRA -- GER
 | \  / |
 |  \/  |
 |  /\  |
 | /  \ |
IND    |
 |     |
 +-- OCEAN -- JPN
      |
     AUS
```

更准确地：

- FRA: GER, IND, OCEAN
- GER: FRA, IND, OCEAN
- IND: FRA, GER, OCEAN
- JPN: OCEAN
- AUS: OCEAN
- OCEAN: FRA, GER, IND, JPN, AUS

边数 8。

## 附录 B：动作日志语法（草案）

```
# Each line is one action. R=round, P1/P2=actor.
R1  P1  FOUND      FRA
R1  P2  FOUND      GER
R2  P1  MOVE       FRA GER 1
R2  P2  ATTACK     GER 1
R3  P1  OCCUPY     GER
R3  P2  RECRUIT    GER
R4  P1  IR         FRA
R4  P2  HELPFOUND  JPN
```

- `MOVE from to count`
- `ATTACK territory count`（同格攻击）
- `OCCUPY territory`
- `RECRUIT territory`
- `IR territory`
- `FOUND territory`
- `HELPFOUND territory`

## 附录 C：V1.0.0 范围

**做**：

- 2 人热座、玩家 vs AI、AI vs AI；5 国 + 公海；RPS 驱动；每轮一个动作。
- 建国、帮建国、移动、攻击、占领、建军、工业革命。
- 共存、同格攻击、独立占领；军队上限/免费军/3 次 IR。
- 控制台 UI、AI 启发式、debug 模式、胜负、退出、非法输入。
- 中文/英文 README、设计稿、Changelog。

**不做**：

- 存档/读档、联机、国家技能、图形界面、动画、撤销。
- 完整世界地图、多公海顶点、地图编辑器。
- 国际化运行时切换（文档中英分文件）。
- 正式测试套件仍留待下一轮；本轮只加冒烟测试与 CI，不伪造通过结果。

## 附录 D：规则覆盖

| `rule_zh.md` 条目 | 实现 |
|---|---|
| 5 国 + 公海、3 陆 2 岛 | `GameMap` + `validate` |
| 双方军队共存 | `Territory::armies_[2]` |
| 移动/不能分兵 | `GameState::moveArmies` |
| 同格攻击/不损兵 | `GameState::attack` |
| 占领（敌国/无主） | `GameState::occupy` + `canBeOccupiedBy` |
| 军队上限/免费军 | `Player::getArmyLimit` + `industrialize` |
| 常规建军 | `GameState::recruit` |
| 建国/帮建国 | `GameState::found`/`helpFound` |
| 胜负 | `GameState::checkVictory` |
| 猜拳/回合 | `Rps` + `GameEngine` |
| 玩家 vs 玩家 / 玩家 vs AI / AI vs AI | `GameEngine` + `Controller` + CLI |
| debug | `Console` 详细输出 + `GameState::validate` |
