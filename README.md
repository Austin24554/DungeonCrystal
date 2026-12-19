# 地牢夺晶 · 第四版策略潜行预览

**收集 3 枚晶石，活着走到右下角的紫色出口。** 这次可以试着一刀不出就通关。每局随机生成 12 个房间，连接房间的走廊有两格宽，可以引开敌人再从侧面绕过去。

这是独立的 `codex/v4-stealth-preview` 试玩分支。欢迎反馈哪张图容易堵路、哪些药水最有用，以及遇到守卫时有没有机会脱身。开局日志里的地图编号可以帮助复现问题。

## 这一版怎么玩

- 玩家有 100 点血，每击造成 8 点伤害。普通敌人有 100 点血，每次反击造成 10 点伤害。站着对打会先倒下。
- 地图上有 1 名猎人、2 名守卫、1 名伏击者和 1 名逃兵。敌人会巡逻，丢失视野后会搜索最后目击点，伏击者还会利用队友的情报尝试堵路。
- 踩到道具就会自动拾取。治疗恢复 30 点血，加速让接下来 5 回合每次最多走两格，隐身会让敌人连续 5 回合看不到你。

## 下载和启动

[下载这个分支的源码 ZIP](https://github.com/Austin24554/DungeonCrystal/archive/refs/heads/codex/v4-stealth-preview.zip)。解压后在含有 `main.cpp` 的目录里打开终端。仓库只提供源码，需要先编译。

Windows 上使用支持 C++17 的 MinGW-w64，在 PowerShell 中运行以下命令打开图形窗口。

```powershell
g++ -std=c++17 -O2 main.cpp ai.cpp map.cpp game.cpp ui.cpp -static -s -lgdi32 -o DungeonCrystal.exe
.\DungeonCrystal.exe
```

| 图形窗口按键 | 功能 |
| --- | --- |
| Enter | 开始或继续游戏 |
| W / A / S / D | 上、左、下、右移动 |
| F / 空格 | 攻击上下左右相邻的敌人 / 等待一回合 |
| V | 开关迷雾 |
| F1 / T | 查看敌人状态、记忆和路径 / 切换观察目标 |
| Esc / R | 打开菜单 / 在菜单或结算页换一张新图，放弃当前进度 |
| Q | 退出 |

macOS 和 Linux 使用控制台模式，每条指令后按回车。可在项目根目录执行以下命令编译和测试。

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/DungeonCrystal
```

<details>
<summary>查看阶段 0 的原始工程说明和小组分工（历史记录）</summary>

这是四人 C++ 课程项目的**阶段 0 地基**。当前可以在控制台查看固定地牢、移动、碰撞、等待和退出。AI、寻路、战斗、拾取与胜负仍待四人开发；本版尚不能通关。

目标玩法：探索地牢，收集 3 枚晶石并到出口；敌人最终通过“感知 → 记忆 → 决策 → 寻路 → 行动 → 重新评估”运作。本轮只统一公共数据、接口、构建和测试，不提前写完大家负责的核心算法。

## 1. 四人第一次一起做什么

1. 推选一位成员担任 C，维护公共协议和主分支；A/B/D 按下表认领模块。这里的字母是职责，不是实际姓名。
2. 四人各自获取同一份工程，用 VS Code **打开含 CMakeLists.txt 的整个文件夹**。
3. 各自在终端执行下节的三条构建/测试命令，再启动程序。不要只点“运行当前 cpp 文件”。
4. 一起试一次：D 向右移动、W 撞上边墙、空格等待、? 无效、Q 退出；每个按键后按回车。
5. C 建立私有 GitHub 仓库并上传这份地基，邀请其余三人；每人 Clone 后创建自己的分支。
6. 第一次提交只修改自己文件中的一处说明，体验 Commit → Push → PR → C 合并。随后每次做一个小功能并跑测试。

**本次实际验证结果及环境限制见 [VERIFICATION.md](VERIFICATION.md)。**

## 2. 安装与编译

必需：支持 C++17 的编译器、CMake 3.16 或更高版本、VS Code。协作还需要 Git、GitHub 账号、GitHub Desktop。CMake Tools 和 C/C++ 是 VS Code 扩展，**安装扩展不会自动安装编译器或 CMake**。

### Windows

1. 安装 Visual Studio Build Tools（或 Visual Studio），选择“使用 C++ 的桌面开发”及 Windows SDK。
2. 安装 CMake，并在安装时选择加入 PATH。重开 VS Code/终端。
3. 安装 VS Code 的 C/C++ 与 CMake Tools 扩展。CMake 选择已安装的 Visual Studio 工具链。也可以在 “Developer PowerShell for VS” 中执行下面的命令。
4. 如果已有 MinGW，可使用自己的工具链；不要在同一个 build 目录里混用 Visual Studio 和 MinGW。切换时用新的构建目录。

### macOS

1. 安装 Xcode Command Line Tools，若未安装可在终端执行 `xcode-select --install`。
2. 安装 CMake 并确保其命令行工具已加入 PATH。CMake 的图形程序与终端命令可能需要分别配置。
3. 安装相同的 VS Code 扩展。编译器选择 Apple Clang。

### Linux

安装发行版提供的 C++ 编译器（如 GCC）、CMake 和构建工具（Make 或 Ninja），再安装相同 VS Code 扩展。

### 统一构建与测试

先在终端检查 `cmake --version`。再进入本 README 所在目录，运行：

```sh
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

`-S .` 指源代码目录，`-B build` 指自动生成的构建目录；`--config Debug` 在 Visual Studio 等多配置生成器下选择 Debug。单配置生成器若也希望生成调试符号，第一次可改用 `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug`。

四个 CTest 名称应是 `test_ai`、`test_map`、`test_game`、`test_ui`，不能出现 Failed。它们是四个独立程序，每个有自己的 main；正式程序只使用根目录 main.cpp。

运行（按实际生成器选择）：

```sh
# macOS/Linux 常见单配置路径
./build/DungeonCrystal
```

```powershell
# Windows Visual Studio 常见路径
.\build\Debug\DungeonCrystal.exe
```

macOS/Linux 的多配置生成器也可能输出到 `build/Debug/DungeonCrystal`；Windows 单配置生成器可能直接输出 `build/DungeonCrystal.exe`。

单独运行某一组测试：`ctest --test-dir build -C Debug -R test_map --output-on-failure`。也可以直接运行对应测试可执行文件。

常见问题：

| 现象 | 排查 |
| --- | --- |
| cmake command not found / 不是内部命令 | CMake 尚未安装或 PATH 未配置；仅有 CMake Tools 扩展不够 |
| No CMAKE_CXX_COMPILER | 未安装编译器或选错工具链 |
| undefined reference / unresolved external symbol | 可能只编译了当前文件；使用上面的完整 CMake 构建 |
| multiple definition of main | 不要手工把 tests 下所有 cpp 和正式入口一起编译 |
| 修改后运行还是旧版本 | 先重新构建，再核对运行路径 |
| 更换生成器/移动目录后构建报错 | 使用一个新的 build 目录重新配置；不要提交构建缓存 |

## 3. 当前操作和显示

每行一个键，再按回车；大小写均可。

| 输入 | 本版行为 | 消耗回合 |
| --- | --- | --- |
| W/A/S/D | 上/左/下/右一步；检查地形和存活敌人占用 | 是，撞墙也消耗 |
| F | 写出攻击尚未实现的日志，不扣血 | 是 |
| 一个空格 | 等待，位置保持 | 是 |
| 空行、?、.、多个字符 | None，无操作 | 否 |
| Q 或输入 EOF | 立即退出 | 否 |

不要输入字面单词 Space；等待是**敲一下空格键，再回车**。命令前后不加空白；例如 ` w` 是无效输入。EOF 在输入关闭或重定向结束时自动安全退出。

地图是 30×20，坐标 `(x,y)` 从 0 开始，访问 `tiles[y][x]`。`#` 墙，`.` 地面，`P` 玩家，`H/G/A/R` 猎手/守卫/伏击者/逃兵，`*` 晶石，`E` 出口；`+ / S / I` 预留治疗/加速/隐身道具标记。当前仅放一个猎手和三枚晶石。

玩家出生 `(1,1)`，猎手 id=42、坐标 `(6,3)`，晶石 `(4,1)`、`(10,8)`、`(24,15)`，出口 `(28,18)`。边框为墙；x=15 的内部墙带在 y=5 留通道，上下也留通道。固定地图的所有可走格连通。地图不会随机变化。

本版走上晶石不会拾取、走到出口不会胜利，血量不会因战斗减少。显示出口和结果文本不代表胜负规则已实现。

## 4. 文件责任与头文件依赖

| 成员 | 自己维护的文件 | 负责内容 |
| --- | --- | --- |
| A | ai.h、ai.cpp、tests/test_ai.cpp | 感知、记忆、决策、状态、目标、敌人差异和共享 |
| B | map.h、map.cpp、tests/test_map.cpp | 地图、距离、视线、寻路、安全点/伏击点 |
| C | common.h、game.h、game.cpp、main.cpp、CMakeLists.txt、tests/test_game.cpp | 公共数据、创建世界、真实移动/伤害/道具/回合/胜负/整合 |
| D | ui.h、ui.cpp、tests/test_ui.cpp | 输入命令、显示、后续窗口/迷雾/AI 调试 |
| 协商维护 | README.md、.gitignore、TODO.md、VERIFICATION.md | 协作说明、默认决策、验证记录 |

`common.h` 不包含任何项目头文件。四个模块头文件仅包含 `common.h`；实现文件按需调用其他模块，正式 main 仅包含 game.h/ui.h。不增加旧版 entity.h/render.h 或另一套同义类型。

所有公共结构和函数签名已按附件协议建立，不得各自修改。模块头文件由相应成员维护，但签名变化仍须 C 协调；common.h 统一由 C 维护。先提出“为什么不足、兼容方案、影响哪些调用”，再同步修改全工程。

## 5. 数据写权限与接口约定

| 数据/操作 | 写入方 | 其他成员怎样使用 |
| --- | --- | --- |
| 地形 | B 生成，C 管理世界中的 Map | A/D 读取 |
| 坐标、血量、道具状态、实际路径 | C | A 只返回 Action，不直接移动/扣血 |
| 感知、记忆、状态、目标 | A | C 调用；D 可读取作调试显示 |
| 回合、结果、日志 | C | D 只读显示 |
| 玩家指令 | D 读取并返回 Command | C 执行 |

即使拿到 `Enemy&`，也不能随便写整个结构。`renderGame(const GameState&)` 只显示，不能在渲染时拾取物品或推进回合。

- `movePlayer` / `moveEnemy` 是 C 的一步移动助手：目标必须曼哈顿距离 1、可走且未占用；拒绝原地、斜走、瞬移；助手本身不推进回合。死亡敌人不阻挡。
- `moveEnemy` 使用稳定 id 查找，不把 id 当 vector 下标。创建世界必须保持 id 唯一；日后清理死亡实体不得使遍历失效。
- `Path` 有路时按行走顺序返回，不含起点、包含终点；同点/无路/非法均为空。调用方依据前置条件区分。第一版路径仅看静态地形，实体碰撞由 C 再检查。
- `Action::target` 的本轮实施默认：Move 表示最终目标格，C 调 B 的 findPath 后最多走第一步。本版寻路为空，所以 Move 意图会原地等待。Attack/Heal 的 target 含义仍待定。
- `isInside` 含形状验证：width/height 必须为正，行数和每行长度必须与声明一致。形状不合法时整张 Map 视为无效，isInside/isWalkable 均 false；UI 输出 invalid map。
- `generateMap` 任一尺寸小于 3 则返回空 Map；正尺寸应使用课程内合理小地图，不承诺无限内存。`getDistance` 对极端坐标用宽整数计算，超过 int 范围时饱和到 INT_MAX。
- `hasLineOfSight` 目前仅在两点相同且可走时返回 true，属于保守占位；并非射线检测。
- `findSafePoint` 暂返回可走的 from，否则 `{-1,-1}`；`findAmbushPoint` 暂返回可走的 target，否则 `{-1,-1}`。调用方必须检查回退点，不能把它理解为策略已完成。

## 6. 占位、默认决策与后续顺序

完整列表和成员验收任务见 [TODO.md](TODO.md)。当前真实实现的是地图基础查询、固定地图、创建世界、移动碰撞、最小回合、日志和文本输入输出。

占位是：A 感知默认不可见、记忆和共享不操作、决策 Wait；B 寻路空、视线保守、策略点回退；C 攻击只日志、拾取不操作、checkGameResult 仅返回已有结果；D 图形窗口/迷雾/AI 调试未做。

实施默认（可由团队后续协调调整，**不是用户已确认的玩法**）：撞墙/F/Wait 都耗一回合，None/Quit 不耗；玩家出生 `(1,1)`；每次一行一个键；日志全部保留、界面显示最近三条；未实现的攻击不扣血；本版仅显式 Q/EOF 退出，不自动判胜负。

现在的 updateGame：检查结束/退出/None → 玩家基础操作 → turn 加一 → 存活敌人 makeDecision/executeAction（均 Wait）。尚未完整接入感知、记忆、共享、状态时效、拾取或胜负检查。

后续整合建议：玩家动作 → 所有敌人感知并回写 → 记忆 → 决策前共享 → 决策 → C 执行（Move 调寻路再走一步）→ 战斗/道具/时效/胜负 → 下一回合重新感知。精确的 turn 递增位置与 8 回合过期比较须先统一，再写边界测试。不得读取不到玩家时仍直接用真实位置追踪；共享旧信息不得反复刷新最后见到时间。

## 7. 测试怎样使用

四组测试的 CHECK 宏在失败时返回 1，不依赖会被 NDEBUG 关闭的 assert。UI 测试使用字符串流替换输入输出，不会等真人敲键。

| 测试 | 本轮检查 | 尚不证明 |
| --- | --- | --- |
| test_ai | 默认 Wait/不越权；感知/记忆/共享占位契约 | FSM、记忆到期、情报共享算法正确 |
| test_map | 尺寸、边界、地形、距离、畸形 Map 防护、固定地图连通性 | BFS/A*、遮挡或策略点正确 |
| test_game | 合法出生、不重叠、移动、墙/边界/实体碰撞、稳定 id、回合/退出 | 战斗、拾取和胜负正确 |
| test_ui | 大小写/空格/无效/EOF/CRLF、地图中的真实实体、结果文字、只读行为 | 窗口、战争迷雾、调试可视化正确 |

test_map 内的 flood fill **只验证固定地图连通性**，没有提供生产寻路实现。没有“断言 findPath 永远为空”这种假算法验收。A 的默认 Wait 测试明确只服务阶段 0；A 实现功能后应替换为感知/记忆/决策真实行为测试。

手动烟雾检查：启动显示 20 行地图 → D 位置右移 → W 从 y=1 撞墙 → 单个空格回车回合增加 → ? 不耗回合 → Q 结束；单独再启动一次后关闭输入，确认 EOF 退出。当前实际自动执行的记录见 VERIFICATION.md。

## 8. 从零开始的 GitHub 协作

这些操作由四人在自己的账号执行；本工程没有自动建立远程仓库、邀请成员或上传任何代码。

常用词：

| 词 | 直观含义 |
| --- | --- |
| Repository（仓库） | 工程文件和修改历史 |
| Clone（克隆） | 把远程仓库复制到自己的电脑，通常只做一次 |
| Branch（分支） | 各自工作的版本线，避免直接改稳定 main |
| Commit（提交） | 把一组本地修改记成可回看的检查点，不等于上传 |
| Push（推送） | 将自己的提交上传到 GitHub |
| Fetch（获取） | 查看远程是否有新提交，不自动改变工作文件 |
| Pull（拉取） | 把远程更新同步到当前本地分支 |
| Merge（合并） | 把另一条分支的修改整合到当前分支 |
| PR（Pull Request） | 请 C 审查并合并自己的功能分支 |
| Conflict（冲突） | 同一段内容被双方修改，需要人工保留正确版本 |

### C：第一次上传

1. GitHub Desktop 登录账号，File → Add Local Repository 选择本文件夹。提示不是仓库时选择 Create a Repository here；核对最终仓库根目录直接包含 CMakeLists.txt，避免再嵌套一个空文件夹。
2. 确认当前分支是 main（如不是，在 Branch 菜单重命名），Changes 应只有源代码/文档，不能有 build、编译产物和 ZIP。
3. 在左下 Summary 填“建立阶段 0 地基”，点击 Commit to main。
4. Publish repository，名称 DungeonCrystal，**勾选 Keep this code private**，再发布。
5. GitHub 网页的仓库 Settings → Collaborators（具体菜单随账户界面可能不同）邀请 A/B/D，用他们真实 GitHub 用户名；三人接受邀请。

### 每人：第一次 Clone 和提交

1. GitHub Desktop → File → Clone repository，选择团队仓库，确认自己的本地目录。
2. Repository → Open in Visual Studio Code，执行构建与测试。
3. Branch → New Branch，从最新 main 建立自己的固定分支：A `feature/ai`，B `feature/map`，C `feature/core`，D `feature/ui`。
4. 核对 Current Branch，再改自己的文件；第一次可只改一条说明。
5. 在 Changes 看差异，确认没有误改公共头文件或别人的文件；运行完整构建和四组测试。
6. Summary 写清改了什么，Commit to 当前分支，再 Publish branch（首次）或 Push origin。
7. Create Pull Request，在网页写“做了什么、怎么测、还有哪些占位”，base 选 main，compare 选自己的 feature 分支。
8. C 拉取/检出这个 PR 分支，完整构建、跑四测并快速试运行，检查接口和权限，再合并。测试失败就退回修改，不能先合并再修。

### 每天开始与合并后

1. 如有未提交工作，先提交一个小检查点；不要带着一堆未保存修改切分支。
2. 切到 main → Fetch origin → 有更新就 Pull origin。
3. 切回自己的 feature 分支 → Branch → Merge into Current Branch，选择 main。这样把队友已合并的工作同步进来。
4. 构建与测试；再开始今天的小功能。一天内做多个小提交也可以。
5. 有冲突先查看冲突两侧，不懂就与文件负责人/C 一起处理。不要为了消除冲突盲选“全部接受自己的”。处理后重新构建和测试，再提交并 Push。

这里约定四个 feature 分支持续复用。C 合并 PR 后暂不删除它们；成员按上述步骤合入最新 main 再继续提交。若改用“每个小功能一个新分支”，由 C 统一通知，不要混着使用。

main 始终保持可运行。不要四人直接提交 main，不要在 QQ/微信传来传去拼 cpp；聊天用来沟通，GitHub 用来保存和整合代码。每天同步，每个小功能完成就 PR，不等最后一天再合并。

## 9. 给各自 AI 的固定说明

将整个最新工程（尤其公共头文件）和下面文字交给 AI，补上自己的角色与当前小任务：

> 我负责 DungeonCrystal 的【A/B/C/D】模块，本次只做【一个具体小任务】。使用 C++17、结构体/枚举/函数/STL，必要中文注释，不引入复杂继承、多线程、引擎或第三方依赖。先阅读 common.h、四个公共头文件、README/TODO 和已有实现。只修改本角色文件和测试，不擅改公共类型、函数签名或他人实现，不重复实现其他模块，不在正式模块增加 main。接口不足先给原因和兼容建议，由 C 协调。分步实现并做真实测试；明确列出修改文件、实现原理、测试命令/结果和仍是占位的部分，不把占位当已完成。遵守 README 的数据写权限。

暂时不选图形库；先通过控制台闭环。真实人选、周期、课程硬性要求尚未确定，见 TODO；这些不妨碍从同一套接口开始开发。

</details>
