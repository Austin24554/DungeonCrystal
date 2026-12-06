# 本版实际验证记录

验证日期：2026-12-01（北京时间）。本记录只针对本目录此次生成的工程，不引用历史 ZIP 的结果。

## 结论与限制

- 正式程序及四个独立测试已在 macOS arm64、Apple Clang 21.0.0 上实际编译成功，开启 `-Wall -Wextra -Wpedantic` 未产生警告。
- 四个测试程序实际运行全部通过，失败检查通过 CHECK 返回非零，不依赖 assert。
- 额外用 `-DNDEBUG -O2` 重新编译四个测试入口并运行，均通过；链接的模块仍是调试对象，**不能将此称为完整 Release 构建验证**。
- 整程序烟雾验证实际通过：地图尺寸、移动、撞墙、空格等待、无效输入、Q、EOF 安全退出。
- **CMake/CTest 未完成验证**：本机 PATH 中没有 cmake/ctest；已尝试所需三条命令，但无法启动。尝试在临时目录安装 CMake 因网络解析/连接失败而未成功。没有更改系统安装，也没有把直接编译说成 CTest 通过。
- Windows、Linux、MSVC、多配置生成器尚未实测；CMakeLists.txt 已按协议准备，但其配置/构建/CTest 验收仍须在装有 CMake 的环境完成。

## 实测平台

- 系统：Darwin 25.6.0 / arm64

```text
Apple clang version 21.0.0 (clang-2100.1.1.101)
Target: arm64-apple-darwin25.6.0
Thread model: posix
InstalledDir: /Library/Developer/CommandLineTools/usr/bin
```

## 本次直接编译方式

在 DungeonCrystal 目录，实际通过 Python subprocess 逐条调用下列等价命令（不是 CMake 构建）：

```sh
mkdir -p build-direct
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -I . -c ai.cpp -o build-direct/ai.o
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -I . -c map.cpp -o build-direct/map.o
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -I . -c game.cpp -o build-direct/game.o
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -I . -c ui.cpp -o build-direct/ui.o
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -I . main.cpp build-direct/ai.o build-direct/map.o build-direct/game.o build-direct/ui.o -o build-direct/DungeonCrystal
```

对 ai/map/game/ui 四组，分别将 `tests/test_模块.cpp` 与上述四个对象链接为 `build-direct/test_模块`，实际运行均输出 PASS、返回 0。再以 `-DNDEBUG -O2` 重新编译四个测试入口并运行，输出见下方原始记录。

本工作目录内当前可以直接执行 `./build-direct/DungeonCrystal`。ZIP 只交付源码与说明，不包含这些本机二进制；收到 ZIP 的成员应先安装好 CMake，再按 README 构建。

## 烟雾测试证据

使用实际可执行程序、标准输入重定向和标准输出捕获，设 5 秒超时；检查进程返回 0、地图每帧 20 行且每行 30 字符，并解析 P 的坐标和回合：

| 显示时点 | 回合 | 玩家位置 | 结果 |
| --- | --- | --- | --- |
| 初始 | 0 | (1,1) | 地图显示正常 |
| d + 回车后 | 1 | (2,1) | 向右移动 |
| w + 回车后 | 2 | (2,1) | 墙挡住，出现 Blocked. |
| 单个空格 + 回车后 | 3 | (2,1) | 等待并耗回合 |
| ? + 回车后 | 3 | (2,1) | 无效输入不耗回合 |
| q + 回车后 | 3 | (2,1) | 显示 Quit / Goodbye 并退出 |

另起一次进程，输入为空（EOF）：保持回合 0，显示 Quit 并正常退出，没有无限循环。此处是自动化文本烟雾验证，不声称做过真人 GUI 操作。

## 原始结果摘要

```json
[
  {
    "command": "cmake -S . -B build",
    "status": "BLOCKED: executable not installed/on PATH"
  },
  {
    "command": "cmake --build build --config Debug",
    "status": "BLOCKED: executable not installed/on PATH"
  },
  {
    "command": "ctest --test-dir build -C Debug --output-on-failure",
    "status": "BLOCKED: executable not installed/on PATH"
  },
  {
    "smoke": "d, w collision, space, ?, q",
    "frames": [
      [
        0,
        [
          1,
          1
        ]
      ],
      [
        1,
        [
          2,
          1
        ]
      ],
      [
        2,
        [
          2,
          1
        ]
      ],
      [
        3,
        [
          2,
          1
        ]
      ],
      [
        3,
        [
          2,
          1
        ]
      ],
      [
        3,
        [
          2,
          1
        ]
      ]
    ],
    "returncode": 0,
    "result": "PASS"
  },
  {
    "smoke": "EOF immediately",
    "returncode": 0,
    "result": "PASS"
  },
  {
    "test": "test_ai compiled with -DNDEBUG -O2 (modules debug objects)",
    "returncode": 0,
    "output": "PASS AI foundation contract (NOT perception/FSM acceptance)."
  },
  {
    "test": "test_map compiled with -DNDEBUG -O2 (modules debug objects)",
    "returncode": 0,
    "output": "PASS map foundation (pathfinding/LOS/safe-point acceptance pending)."
  },
  {
    "test": "test_game compiled with -DNDEBUG -O2 (modules debug objects)",
    "returncode": 0,
    "output": "PASS core movement/collision/turn contract (combat/items/victory pending)."
  },
  {
    "test": "test_ui compiled with -DNDEBUG -O2 (modules debug objects)",
    "returncode": 0,
    "output": "PASS UI input/EOF/text/map checks (window/debug UI pending)."
  }
]
```

## 仍需执行的验收

在安装好 CMake 的本机/队友电脑中，从本目录执行：

```sh
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

预期四项通过；实际执行后应将平台/编译器和真实输出追加到本文件，不能仅据本预期勾选完成。后续功能验收见 TODO.md，当前不证明 AI、寻路、战斗、道具或胜负正确。
