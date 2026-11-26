# Wrold War V1.0.0

[![CI](https://github.com/Xiang196/wrold_war/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Xiang196/wrold_war/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

> The spelling "Wrold War" is intentional. Please keep it as-is.

A two-player, rock-paper-scissors-driven turn-based strategy game. The goal is to occupy all of the opponent's territories.

This repository now contains a **playable V1.0.0 prototype**: the RPS turn engine, console UI, AI, and three modes are wired together.
The formal test suite, save/load, and country skills are not implemented yet; `make test` only covers the basic CLI contract.

## Background

In honor of my middle school days, I turned the fun game we played during class breaks into a computer-playable version.

## Corrections in this round

The previous design misunderstood combat and occupation. The corrected rules are:

1. **Both players' armies may coexist in the same vertex.**
   - A move may enter a vertex that already contains enemy armies. The armies coexist; ownership does not change and combat does not start automatically.
2. **An attack targets enemy armies in the same vertex.**
   - Adjacency is not required. The attacker and the defender must both have armies in that vertex.
   - The attacker loses nothing. The defender loses 1..min(attacker armies, defender armies) armies.
   - Ownership does not change.
3. **Occupation is a separate action.**
   - Preconditions: the country contains at least one of your armies, contains zero enemy armies, and is not owned by you.
   - Neutral and enemy countries use the same action. Occupation changes ownership only; it does not move armies.
4. **V1.0.0 uses five countries: three mainland and two islands, plus one ocean vertex.**
   - Mainland: France, Germany, India.
   - Islands: Japan, Australia.
   - Ocean: Ocean.

A typical conquest of a defended country is:

```
move in (coexist) -> attack to zero -> occupy
```

The defender may recruit, move, or counterattack between those actions. Reducing defenders to zero does not mean the country is already occupied.

## Current implementation

Implemented:

- C++17 + Makefile, no third-party dependencies.
- Five-country map plus one ocean vertex, adjacency, and map validation.
- `Territory`: ownership, both players' armies, occupation predicate.
- `Player`: founded flag, industry level, army limit.
- `GameMap`: vertices, adjacency, country list, ocean.
- `GameState`: found, help-found, move, attack, occupy, recruit, industrialize, victory, validation, reset.
- `Action`: legal-action enumeration, application, and readable descriptions.
- `Rps`: rock/scissors/paper choices, ties, and winner resolution.
- `Console`: board rendering, RPS prompts, two-level action wizard, quit handling.
- `Controller`: `HumanController` and `AiController`.
- `GameEngine`: RPS loop, one action per turn, action limit, debug validation, result reporting.
- Three modes: `pvp`, `pvai`, `aivai`.
- AI: random RPS plus heuristic action scoring (occupy > attack > invade/expand > industry/recruit).
- `--debug`: board, RPS choices, legal-action count, and state validation after every action.

Not implemented yet:

- Formal unit/scenario/randomized tests (only the `make test` smoke tests exist).
- Save/load, restart after game over, action log/replay.
- Networking, country skills, full world map.
- Stronger AI search/evaluation and balance tuning.

## Build and run

Requires a C++17 `g++` (CI also builds with `clang++`) and GNU Make.

```sh
git clone git@github.com:Xiang196/wrold_war.git
cd wrold_war
make
make run                          # pvp
make run ARGS="--mode pvai"       # human P1 vs AI
make run ARGS="--mode pvai --human 2"
make run ARGS="--mode aivai --seed 1"
make run ARGS="--mode pvai --debug"
make test                         # smoke tests
make clean
```

You can also run `./build/wroldwar --help` for all options.

### Tests

```sh
make test
```

`tests/smoke.sh` checks `--help`, invalid options, `q`/EOF shutdown, reproducibility of a seeded AI match, and `--debug` state validation.
GitHub Actions builds with `g++` and `clang++` under `-Werror`, and additionally runs ASan/UBSan and a pure-ASCII check.

### clangd / editor

The root `compile_flags.txt` provides `-xc++`, `-std=c++17`, and `-Iinclude`.
`-xc++` forces clangd to parse `.h` files as C++ instead of as C headers.
If clangd still reports `'GameMap.h' file not found`, restart the language server or reopen the window.

## Modes and controls

- `pvp`: local hotseat; both players enter RPS choices, and the winner first picks an action type, then a source, target, or count as needed.
- `pvai`: P1 is human and P2 is AI by default; `--human 2` makes P1 AI and P2 human.
- `aivai`: two AIs play automatically; use `--seed N` to reproduce a match.
- `--debug`: print the full board, both RPS choices, legal-action count, and run `validate` after every action.

RPS input: `1=Rock`, `2=Scissors`, `3=Paper`; ties are re-thrown.
The action wizard only shows currently legal types and targets; enter `a` at a count prompt to select the maximum, and `b` to go back one step.
Enter `q` at an RPS or action prompt to quit; end of input (EOF) also exits safely.
`--max-actions` is a draw guard against stalled games.

## Map

| id | code | name | type |
|---|---|---|---|
| 0 | FRA | France | Mainland |
| 1 | GER | Germany | Mainland |
| 2 | IND | India | Mainland |
| 3 | JPN | Japan | Island |
| 4 | AUS | Australia | Island |
| 5 | OCEAN | Ocean | Ocean |

Adjacency:

- The three mainland countries are pairwise adjacent.
- Each island is adjacent only to the ocean.
- The ocean is adjacent to all countries.
- Total edges: 3 + 5 = 8.

## Rule summary

| Action | Preconditions | Effect |
|---|---|---|
| Found | Not founded; target is a neutral country | Owner = self; +1 army; founded = true |
| Help-found | Self founded; opponent not founded; target is a neutral country | Owner = opponent; opponent +1 army; opponent founded = true |
| Move | Source has >=1 own army; target is adjacent; k = 1..source own armies | Source -k; target +k; ownership unchanged; target may contain enemy armies |
| Attack | Same vertex has >=1 own army and >=1 enemy army; k = 1..min | Enemy -k; attacker unchanged; ownership unchanged; no movement |
| Occupy | Target is a country; own army present; zero enemy armies; not owned by self | Owner = self; armies unchanged; separate action |
| Industrialize | Founded; IR < 3; target owned by self | IR +1; army limit +1; +1 free army in target |
| Recruit | Founded; total armies < army limit; target owned by self | +1 army in target |

Notes:

- One RPS win allows exactly one action. `GameState` only provides action primitives; `GameEngine` owns RPS, turn order, and the one-action rule.
- The attacker loses nothing. The maximum number of eliminated enemy armies is `min(own armies in the vertex, enemy armies in the vertex)`.
- The ocean can hold armies, be attacked, and host attacks. It cannot be founded or occupied.
- A contested country owned by you can still recruit and receive the free industry army; the rule text does not require "zero enemy armies".
- A neutral country can be founded even if foreign armies are present; "unoccupied" means "no owner".
- A founded player with zero countries loses. Armies in the ocean do not prevent the loss.

## Code layout

```
wrold_war/
|-- .github/workflows/ci.yml
|-- .clang-format
|-- .clang-tidy
|-- .editorconfig
|-- .gitattributes
|-- .gitignore
|-- LICENSE
|-- Makefile
|-- compile_flags.txt
|-- README.md
|-- README.en.md
|-- CHANGELOG.md
|-- docs/
|   |-- design_v1.md
|   `-- rule_zh.md
|-- include/
|   |-- Types.h
|   |-- Territory.h
|   |-- Player.h
|   |-- GameMap.h
|   |-- GameState.h
|   |-- Action.h
|   |-- Rps.h
|   |-- Console.h
|   |-- Controller.h
|   `-- GameEngine.h
|-- src/
|   |-- Territory.cpp
|   |-- Player.cpp
|   |-- GameMap.cpp
|   |-- GameState.cpp
|   |-- Action.cpp
|   |-- Rps.cpp
|   |-- Console.cpp
|   |-- Controller.cpp
|   |-- GameEngine.cpp
|   `-- main.cpp
`-- tests/
    `-- smoke.sh
```

## Code conventions

- All `.h`, `.cpp`, and `Makefile` content is pure ASCII. No Chinese comments or string literals in code.
- Class names use PascalCase; methods and variables use camelCase; private members use camelCase with a trailing underscore; no snake_case.
- Headers use `#ifndef` / `#define` include guards, not `#pragma once`.
- `std::array` is accessed with `.at()`, not `[]`.
- Read-only string parameters and returns use `std::string_view`.
- All class attributes are private and accessed through methods.
- Two-space indentation, 120-column limit; a `.clang-format` file is included.
- Queries/actions return `bool` or are marked `[[nodiscard]]`; invalid actions return false and leave the state unchanged.
- Rule failures use return values, not exceptions. Exceptions are reserved for invalid ids/programmer errors.

## Next steps

1. Formal tests: action enumeration, RPS, AI scoring, three modes, randomized invariants.
2. Save/load, restart after game over, action log/replay.
3. Stronger AI search/evaluation and balance playtesting.
4. Country skills, full world map, networking, and larger-version features.

## Documents

- Original rules: `docs/rule_zh.md`
- Design and correction log: `docs/design_v1.md`
- Chinese README: `README.md`
- Changelog: `CHANGELOG.md`

## License

This project is released under the MIT License. See [LICENSE](LICENSE).
