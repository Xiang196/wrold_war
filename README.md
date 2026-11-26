# 世界带战（Wrold War）V1.0.0

[![CI](https://github.com/Xiang196/wrold_war/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Xiang196/wrold_war/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

> “世界带战”和“Wrold War”是刻意保留的写法，不是笔误；请保持原样。

2 人、石头剪刀布驱动的回合制策略对战。目标是操作军队，占领对方所有领土。

当前仓库已经是**可玩的 V1.0.0 原型**：RPS 回合引擎、控制台 UI、AI 和三种模式都已接上。
正式测试套件、存档/读档和国家技能还没做；`make test` 只覆盖基本 CLI 契约。

## 背景

为了纪念我的初中生活，我把当年课间玩的那个有趣游戏做成了电脑可玩版。

## 本轮更正

上一版设计对战斗和占领理解有误，已按实际规则更正：

1. **双方军队可以共存于同一个顶点。**
   - 移动可以进入有敌军的顶点；进入后双方军队同格，归属不变，不自动开战。
2. **攻击是“同一顶点”的攻击。**
   - 不要求相邻；只要求己方和敌方在该顶点都有军队。
   - 攻击方不损失；消灭数 1..min(己方该格军队, 敌方该格军队)；归属不变。
3. **占领是单独一步。**
   - 条件：己方军队已经在该国；该格敌方军队为 0；该国不属于己方。
   - 无主国和敌国都用这个动作；占领只改归属，不移动军队。
4. **V1.0.0 只做 5 个国家：3 个大陆 + 2 个岛，加 1 个公海顶点。**
   - 大陆：France、Germany、India。
   - 岛：Japan、Australia。
   - 公海：Ocean。

所以打下一个有守军的国家，典型是：

```
移动进入（共存） -> 攻击到 0 -> 占领
```

中间对手可以招募、调动或反击，所以“杀到 0”不等于“已经占领”。

## 当前实现

已实现：

- C++17 + Makefile，零第三方依赖。
- 5 国 + 公海地图，邻接关系与地图校验。
- `Territory`：归属、双方军队、占领条件。
- `Player`：建国状态、工业革命、军队上限。
- `GameMap`：顶点、邻接、国家列表、公海。
- `GameState`：建国、帮建国、移动、攻击、占领、建军、工业革命、胜负、校验、重置。
- `Action`：枚举全部合法动作、执行动作、生成可读描述。
- `Rps`：石头/剪刀/布、平局判定、赢家判定。
- `Console`：棋盘渲染、RPS 输入、两级动作向导、退出。
- `Controller`：`HumanController` 和 `AiController`。
- `GameEngine`：RPS 回合循环、每轮一个动作、最多动作数、debug 校验、结果输出。
- 三种模式：`pvp`、`pvai`、`aivai`。
- AI：随机 RPS + 启发式动作评分（占领 > 攻击 > 入侵/扩张 > 工业革命/建军）。
- `--debug`：每轮打印棋盘、RPS 选择、合法动作数，并在每个动作后校验状态。

未实现：

- 正式单元测试/场景测试/随机测试（目前只有 `make test` 冒烟测试）。
- 存档/读档、终局重开、动作日志、回放。
- 联机、国家技能、完整世界地图。
- AI 的更强搜索/评估与平衡调优。

## 构建与运行

需要支持 C++17 的 `g++`（CI 同时用 `clang++` 验证）和 GNU Make。

```sh
git clone git@github.com:Xiang196/wrold_war.git
cd wrold_war
make
make run                          # pvp
make run ARGS="--mode pvai"       # human P1 vs AI
make run ARGS="--mode pvai --human 2"
make run ARGS="--mode aivai --seed 1"
make run ARGS="--mode pvai --debug"
make test                         # 冒烟测试
make clean
```

也可以直接运行 `./build/wroldwar --help` 查看全部参数。

### 测试

```sh
make test
```

`tests/smoke.sh` 检查 `--help`、非法参数、`q`/EOF 退出、固定种子 AI 对局可复现，以及 `--debug` 的状态校验。
GitHub Actions 会在 `g++` 和 `clang++` 下以 `-Werror` 构建，并额外运行 ASan/UBSan 与纯 ASCII 检查。

### clangd / 编辑器

仓库根目录的 `compile_flags.txt` 提供 `-xc++`、`-std=c++17` 和 `-Iinclude`。
`-xc++` 是为了让 clangd 把 `.h` 也按 C++ 解析，而不是按 C 头文件解析。
如果 clangd 仍报 `'GameMap.h' file not found`，重启语言服务器或重新打开窗口。

## 模式与操作

- `pvp`：同一终端热座，两位玩家轮流输入 RPS；赢家先选动作类型，再按需选择起点、目标或数量。
- `pvai`：默认 P1 人类、P2 AI；`--human 2` 换成 P1 AI、P2 人类。
- `aivai`：两个 AI 自动对局；用 `--seed N` 复现同一局。
- `--debug`：每轮打印完整棋盘、双方 RPS 选择、合法动作数，并在每个动作后跑 `validate`。

RPS 输入：`1=Rock`、`2=Scissors`、`3=Paper`；平局自动重来。
动作向导只显示当前合法的类型和目标；数量提示处输入 `a` 表示全部，`b` 返回上一步。
在 RPS 或动作提示处输入 `q` 可退出；输入结束（EOF）也会安全退出。
`--max-actions` 是防卡死上限，达到时判平局。

## 地图

| id | code | 名称 | 类型 |
|---|---|---|---|
| 0 | FRA | France | 大陆 |
| 1 | GER | Germany | 大陆 |
| 2 | IND | India | 大陆 |
| 3 | JPN | Japan | 岛国 |
| 4 | AUS | Australia | 岛国 |
| 5 | OCEAN | Ocean | 公海 |

邻接：

- 大陆 3 国两两相邻。
- 岛国只连公海。
- 公海连所有国家。
- 总边数：3 + 5 = 8。

## 规则速查

| 动作 | 前置 | 效果 |
|---|---|---|
| 建国 | 未建国；目标无主国 | 归属=己方；+1 军；founded=true |
| 帮建国 | 己方已建国；对方未建国；目标无主国 | 归属=对方；对方 +1 军；对方 founded=true |
| 移动 | 源格己方≥1；目标相邻；k=1..源格己方军队 | 源 -k；目标 +k；归属不变；目标可以有敌军 |
| 攻击 | 同格己方≥1、敌方≥1；k=1..min | 敌方 -k；己方不变；归属不变；不移动 |
| 占领 | 目标是国家；己方在该格有军；敌方在该格为 0；非己方 | 归属=己方；军队不变；单独一步 |
| 工业革命 | 已建国；IR<3；目标归己 | IR+1；上限+1；目标格 +1 免费军 |
| 建军 | 已建国；总军队<上限；目标归己 | 目标格 +1 军 |

补充：

- 一次 RPS 胜利只做一个动作；`GameState` 只提供动作原语，`GameEngine` 负责 RPS、轮到谁和每轮一个动作。
- 攻击方不损失，消灭数上限是 `min(己方该格军队, 敌方该格军队)`。
- 公海可以驻军、被攻击、发生攻击；公海不能被建国/占领。
- 被入侵的己方国家可以建军、放工业革命的免费军（按原文没有“无敌军”限制）。
- 无主国即使有外国军队，也可以建国/帮建国（“未占领”按“无归属”理解）。
- 已建国且有 0 个国家 = 失败；公海残军不能阻止失败。

## 代码结构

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

## 代码规范

- 所有 `.h`、`.cpp`、`Makefile` 只用纯 ASCII；不在代码里写中文注释/字符串。
- 类名 PascalCase；方法/变量 camelCase；私有成员 camelCase + 后缀 `_`；不使用 snake_case。
- 头文件用 `#ifndef` / `#define` 保护，不用 `#pragma once`。
- `std::array` 不使用 `[]`，统一用 `.at()`。
- 只读字符串参数/返回值用 `std::string_view`。
- 所有 class 属性都是 `private`，通过方法访问。
- 缩进 2 空格，列宽 120；仓库里有 `.clang-format`。
- 查询/动作方法返回 `bool` 或标 `[[nodiscard]]`；非法动作返回 false，不改状态。
- 规则错误用返回值，不用异常；异常只用于非法 id/程序错误。

## 下一步

1. 正式测试：动作枚举、RPS、AI 评分、三种模式、随机不变量。
2. 存档/读档、终局重开、动作日志/回放。
3. AI 搜索/评估调优与平衡试玩。
4. 国家技能、完整世界地图、联机等更大版本内容。

## 文档

- 原始规则：`docs/rule_zh.md`
- 设计与更正记录：`docs/design_v1.md`
- 英文说明：`README.en.md`
- 变更记录：`CHANGELOG.md`

## 许可证

本项目使用 MIT 许可证，见 [LICENSE](LICENSE)。
