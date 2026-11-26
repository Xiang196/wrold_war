# Changelog

当前版本：1.0.0。
Current version: 1.0.0.

All notable changes to this project are documented here.

## [Unreleased]

### 中文

#### 变更

- 人类动作输入改为两级向导：先选动作类型，再按需选择起点、目标或数量。
- 只展示当前合法的类型和目标；移动/攻击的数量用范围输入，`a` 表示全部。
- 动作提示支持 `b` 返回上一步、`q` 退出和 EOF 安全退出。
- 不再把同一个移动/攻击的每个数量都平铺成一行。
- 冒烟测试补充向导路径：建国、移动、攻击、返回、非法输入、向导内退出/EOF。

### English

#### Changed

- Human action input is now a two-level wizard: choose an action type, then a source, target, or count as needed.
- Only currently legal types and targets are shown; move/attack counts use a range prompt, with `a` for the maximum.
- The action prompt supports `b` (back one step), `q` (quit), and safe EOF handling.
- No longer lists every count variant of the same move/attack as a separate row.
- Smoke tests now cover wizard paths: found, move, attack, back, invalid input, and quit/EOF inside the wizard.

## [1.0.0] - 2026-11-26

### 中文

首个公开发布版本：可玩的 V1.0.0 原型。

#### 新增

- MIT `LICENSE`。
- GitHub Actions CI：`g++`/`clang++` 的 `-Werror` 构建、ASan/UBSan、纯 ASCII 检查。
- `.gitignore`、`.editorconfig`、`.gitattributes`。
- `tests/smoke.sh` 与 `make test` 冒烟测试。

#### 变更

- 汇总 0.2.0 的全部玩法功能，版本号统一为 1.0.0。
- 原始规则从 `rule_zh.md` 移到 `docs/rule_zh.md`，相关链接同步更新。
- 中英文 README 补充徽章、克隆步骤、测试和许可证说明。

#### 未完成

- 正式单元/场景/随机测试。
- 存档/读档、终局重开、动作日志/回放。
- 联机、国家技能、完整世界地图。
- 更强 AI 搜索/评估与平衡调优。

### English

First public release: a playable V1.0.0 prototype.

#### Added

- MIT `LICENSE`.
- GitHub Actions CI: `-Werror` builds with `g++`/`clang++`, ASan/UBSan, and a pure-ASCII check.
- `.gitignore`, `.editorconfig`, `.gitattributes`.
- `tests/smoke.sh` and the `make test` smoke tests.

#### Changed

- Consolidated all 0.2.0 gameplay features into the 1.0.0 release and aligned the version number.
- Moved the original rules from `rule_zh.md` to `docs/rule_zh.md`; updated all links.
- Added badges, clone steps, testing, and license notes to both READMEs.

#### Not done yet

- Formal unit/scenario/randomized tests.
- Save/load, restart after game over, action log/replay.
- Networking, country skills, full world map.
- Stronger AI search/evaluation and balance tuning.

## [0.2.0] - 2026-11-26

### 中文

#### 新增

- `Action`：合法动作枚举、执行、可读描述。
- `Rps`：石头/剪刀/布、平局、赢家判定。
- `Console`：棋盘渲染、RPS 输入、编号动作菜单、退出。
- `PlayerController` / `HumanController` / `AiController`：人类与 AI 控制器。
- `GameEngine`：RPS 回合循环、每轮一个动作、动作上限、debug 校验、结果输出。
- 三种模式：`pvp`、`pvai`、`aivai`；`--human 1|2` 选择人类侧。
- AI：随机 RPS + 启发式动作评分（占领 > 攻击 > 入侵/扩张 > 工业革命/建军）。
- `--debug`：棋盘、RPS 选择、合法动作数、每个动作后的状态校验。
- CLI：`--mode`、`--human`、`--debug`、`--seed`、`--max-actions`、`--help`。
- `Makefile` 的 `ARGS` 变量：`make run ARGS="--mode aivai --seed 1"`。

#### 变更

- `main.cpp` 从固定 ASCII demo 改为交互式 CLI。
- 默认 `make run` 是 `pvp`；`aivai` 自动对局，`pvai` 人类对 AI。
- README、英文 README、设计稿同步更新。

#### 未完成

- 正式单元/场景/随机测试。
- 存档/读档、终局重开、动作日志/回放。
- 联机、国家技能、完整世界地图。
- 更强 AI 搜索/评估与平衡调优。

### English

#### Added

- `Action`: legal-action enumeration, application, and readable descriptions.
- `Rps`: rock/scissors/paper, ties, and winner resolution.
- `Console`: board rendering, RPS input, numbered action menu, and quit handling.
- `PlayerController` / `HumanController` / `AiController`: human and AI controllers.
- `GameEngine`: RPS turn loop, one action per turn, action limit, debug validation, and result reporting.
- Three modes: `pvp`, `pvai`, `aivai`; `--human 1|2` selects the human side.
- AI: random RPS plus heuristic action scoring (occupy > attack > invade/expand > industry/recruit).
- `--debug`: board, RPS choices, legal-action count, and state validation after every action.
- CLI: `--mode`, `--human`, `--debug`, `--seed`, `--max-actions`, `--help`.
- `Makefile` `ARGS` variable: `make run ARGS="--mode aivai --seed 1"`.

#### Changed

- `main.cpp` changed from a fixed ASCII demo to an interactive CLI.
- The default `make run` is `pvp`; `aivai` plays automatically, `pvai` is human vs AI.
- README, English README, and design document updated.

#### Not done yet

- Formal unit/scenario/randomized tests.
- Save/load, restart after game over, action log/replay.
- Networking, country skills, full world map.
- Stronger AI search/evaluation and balance tuning.

## [0.1.0] - 2026-11-26

### 中文

#### 更正

- 更正战斗逻辑：己方与敌方军队可以共存于同一顶点；攻击是“同一顶点”的攻击，不要求相邻。
- 更正值占领逻辑：攻击不移动、不改变归属；占领是单独一步，条件是己方军队已在该国、该格无敌方军队、且该国不属于己方。
- 更正移动逻辑：移动可以进入有敌军的顶点；移动不改变归属、不触发战斗。
- 地图从 12 领土改为 V1.0.0 的 5 个国家：3 个大陆（France、Germany、India）+ 2 个岛（Japan、Australia），加 1 个公海顶点。
- 保留刻意写法：“世界带战”和“Wrold War”不改成常规拼写。

#### 新增

- `Makefile`：C++17、`-Wall -Wextra -Wpedantic`、`make`/`make run`/`make clean`。
- `compile_flags.txt`：给 clangd/编辑器提供 `-xc++`、`-Iinclude`，修复 `'GameMap.h' file not found` 以及 `.h` 被当作 C 头文件解析的问题。
- `include/Types.h`：类型、顶点/玩家 id、常量。
- `include/Territory.h` + `src/Territory.cpp`：归属、双方军队、共存、占领条件。
- `include/Player.h` + `src/Player.cpp`：建国、工业革命、军队上限。
- `include/GameMap.h` + `src/GameMap.cpp`：5 国 + 公海地图、邻接、校验。
- `include/GameState.h` + `src/GameState.cpp`：建国、帮建国、移动、攻击、占领、建军、工业革命、胜负、校验、重置。
- `src/main.cpp`：ASCII demo，演示共存、同格攻击、被入侵国招募、占领、胜利、帮建国、工业革命。
- `README.md`（中文）、`README.en.md`（英文）。

#### 代码风格

- 头文件保护从 `#pragma once` 改为 `#ifndef` / `#define`。
- 私有成员从 `m` 前缀改为 camelCase + 后缀 `_`。
- `std::array` 统一使用 `.at()`，不使用 `[]`。
- 只读字符串参数/返回值改用 `std::string_view`。

#### 约束

- 所有 `.h`、`.cpp`、`Makefile` 只用纯 ASCII。
- 类名 PascalCase；方法/变量 camelCase；私有成员 camelCase + 后缀 `_`；不使用 snake_case。
- 头文件用 `#ifndef` / `#define` 保护，不用 `#pragma once`。
- `std::array` 不使用 `[]`，统一用 `.at()`。
- 只读字符串参数/返回值用 `std::string_view`。
- 所有 class 属性都是 private。
- 规则错误用返回 `bool` 表示；异常只用于非法 id/程序错误。

#### 未完成

- 猜拳（RPS）、平局、当前行动方、每轮一个动作。
- 控制台 UI、动作日志、终局重开。
- 正式单元/场景/随机测试。
- AI、存档/读档、联机、国家技能。

### English

#### Changed

- Corrected combat: both players' armies may coexist in one vertex; attacks target enemy armies in the same vertex, not an adjacent vertex.
- Corrected occupation: attacks do not move armies or change ownership; occupation is a separate action that requires own armies in the country, zero enemy armies there, and a country not owned by the actor.
- Corrected movement: a move may enter a vertex containing enemy armies; it does not change ownership and does not start combat.
- Reduced the map from 12 territories to five V1.0.0 countries: three mainland (France, Germany, India) and two islands (Japan, Australia), plus one ocean vertex.
- Kept the intentional names "世界带战" and "Wrold War" unchanged.

#### Added

- `Makefile`: C++17, `-Wall -Wextra -Wpedantic`, `make`/`make run`/`make clean`.
- `compile_flags.txt`: provides `-xc++` and `-Iinclude` for clangd/editors, fixing both `'GameMap.h' file not found` and `.h` files being parsed as C headers.
- `include/Types.h`: types, territory/player ids, constants.
- `include/Territory.h` + `src/Territory.cpp`: ownership, both players' armies, coexistence, occupation predicate.
- `include/Player.h` + `src/Player.cpp`: founding, industry, army limit.
- `include/GameMap.h` + `src/GameMap.cpp`: five-country map plus ocean, adjacency, validation.
- `include/GameState.h` + `src/GameState.cpp`: found, help-found, move, attack, occupy, recruit, industrialize, victory, validation, reset.
- `src/main.cpp`: ASCII demo for coexistence, same-vertex attack, contested recruitment, occupation, victory, help-found, and industry.
- `README.md` (Chinese) and `README.en.md` (English).

#### Code style

- Header guards changed from `#pragma once` to `#ifndef` / `#define`.
- Private members changed from an `m` prefix to camelCase with a trailing underscore.
- `std::array` uses `.at()` instead of `[]`.
- Read-only string parameters and returns use `std::string_view`.

#### Constraints

- All `.h`, `.cpp`, and `Makefile` content is pure ASCII.
- PascalCase classes; camelCase methods/variables; private members use camelCase with a trailing underscore; no snake_case.
- Headers use `#ifndef` / `#define` include guards, not `#pragma once`.
- `std::array` is accessed with `.at()`, not `[]`.
- Read-only string parameters and returns use `std::string_view`.
- All class attributes are private.
- Rule failures use `bool` return values; exceptions are reserved for invalid ids/programmer errors.

#### Not done yet

- Rock-paper-scissors, ties, current actor, one action per turn.
- Console UI, action log, restart after game over.
- Unit/scenario/randomized tests.
- AI, save/load, networking, country skills.
