# 限时厨房（TimeKitchen）

**一款基于 C++ 与 Cocos2d-x 的二维限时厨房协作游戏**

同济大学《程序设计范式》课程期末小组项目。玩家扮演厨师，在有限时间内合理规划取料、切配、加热、装盘、交付和洗碗等操作，完成订单并争取更高的积分和星级。游戏支持单人及同屏双人模式，随着关卡推进，会逐步引入特殊订单、双炉并行加工、共享备餐台和动态工位等机制。

<p align="center">
  <img src="docs/readme-images/menu.png" alt="限时厨房主菜单" width="820">
</p>

<p align="center">实际运行画面：主菜单、模式切换、连单开关及关卡入口</p>

| 项目 | 信息 |
| --- | --- |
| 开发语言 | C++14 |
| 游戏引擎 | Cocos2d-x 3.17 |
| 构建平台 | Windows · Win32 (x86) |
| 课程交付代码 | [161d5cb](https://github.com/butterfly7019/TimeKitchen/commit/161d5cb007f595f0c3e6b6df3c3e691d93a8428b) |
| 测试 | 67 项 CTest 用例通过（交付代码实测） |
| 源码仓库 | [butterfly7019/TimeKitchen](https://github.com/butterfly7019/TimeKitchen) |

## 目录

- [游戏玩法与关卡](#一游戏玩法与关卡)
- [功能及特色机制](#二功能及特色机制)
- [总体架构与代码设计](#三总体架构与代码设计)
- [运行与构建](#四运行与构建)
- [操作说明](#五操作说明)
- [项目结构](#六项目结构)
- [测试与验证](#七测试与验证)
- [课程知识点及项目材料](#八课程知识点及项目材料)

## 一、游戏玩法与关卡

### 1. 核心玩法

玩家需要先观察订单栏，确认菜品所需食材、加工状态和剩余时间，再选择合适的操作路线。蔬菜可以切配后直接使用，肉需加热至成熟，土豆可加工为熟土豆或继续压成土豆泥。菜品组装完成后端盘，到出餐台提交。正确交付可得分；错单、超时或烧焦分别产生提示，系统保留相应统计。

~~~mermaid
flowchart TD
    A[查看订单与配方] --> B[取料台选择食材]
    B --> C{食材类型}
    C -->|蔬菜| D[切配]
    C -->|肉| E[加热]
    C -->|土豆| F[切配后加热]
    F --> G{是否需要薯泥}
    G -->|是| H[压泥]
    G -->|否| I[装盘]
    D --> I
    E --> I
    H --> I
    I --> J[端盘至出餐台]
    J --> K{交付校验}
    K -->|正确| L[获得基础分及适用奖励]
    K -->|普通错单| M[提示差异且不加分]
    K -->|超时等拒绝| N[保留餐盘]
    L --> O[回收脏盘]
    M --> O
    O --> P[洗碗后恢复净盘]
    P --> A
    N --> A
~~~

### 2. 四大关卡

四个关卡共享相同的食材、工位和订单规则，但分别配置了地图布局、交付目标和机制。

| 关卡 | 地图尺寸 | 时间 | 目标分 | 净盘数 | 洗碗时间 | 设计重点 |
| --- | --- | --- | --- | --- | --- | --- |
| 1 街角小店 | 8×10 | 180 s | 30 | 2 | 3 s | 熟悉操作、完成基础菜谱 |
| 2 繁忙餐厅 | 9×11 | 150 s | 50 | 2 | 4 s | 较长移动路径、加急订单与后续订单 |
| 3 双炉晚宴 | 9×12 | 140 s | 80 | 3 | 4 s | 双炉、并行加工与合作交接 |
| 4 流动厨房 | 10×12 | 180 s | 75 | 2 | 5 s | 压泥、VIP 订单及每 25 秒动态换位 |

<table>
<tr>
<td width="50%"><img src="docs/readme-images/level1.png" alt="第一关"><br><b>第一关：街角小店</b></td>
<td width="50%"><img src="docs/readme-images/level2.png" alt="第二关"><br><b>第二关：繁忙餐厅</b></td>
</tr>
<tr>
<td><img src="docs/readme-images/level3.png" alt="第三关"><br><b>第三关：双炉晚宴</b></td>
<td><img src="docs/readme-images/level4.png" alt="第四关"><br><b>第四关：流动厨房</b></td>
</tr>
</table>

以上为默认关卡实际运行画面。第四关也支持加载经过校验的自定义地图。

## 二、功能及特色机制

### 1. 食材加工与餐盘循环

游戏用明确的食材状态描述加工过程，并根据工位类型执行相应转换，而不是将所有操作视为相同的按键事件。加工时，玩家可以离开炉灶处理其他任务，并在成熟后及时取回菜品；成熟后再留 3 秒会烧焦，烧焦菜品不能正常装盘。

| 食材 | 合法加工路径 | 典型菜品 |
| --- | --- | --- |
| 蔬菜 | 生菜 → 切菜 | 沙拉、拼盘 |
| 肉 | 生肉 → 熟肉 | 肉排、双烤餐、肉排配薯泥 |
| 土豆 | 生土豆 → 切土豆 → 熟土豆 → 土豆泥（按需） | 拼盘、双烤餐、土豆泥 |

餐盘数量有限，正常交付及普通错单会回收为脏盘，清洗完成后才回到净盘库存。空盘、超时等拒绝情况会保留餐盘，便于玩家作出新的处理决定。

<table>
<tr>
<td width="50%"><img src="docs/readme-images/cooking.jpg" alt="炉灶加热进度"><br>炉灶加热进度与状态提示</td>
<td width="50%"><img src="docs/readme-images/washing.jpg" alt="洗碗操作"><br>洗碗过程与净盘库存</td>
</tr>
</table>

### 2. 订单、计分与特殊奖励

订单按配置投放并独立倒计时。同一菜品存在多个有效订单时，优先匹配活动订单序列中最早的合格订单，避免重复结算。配方比较同时检查种类、加工状态及数量。

总分由基础分、特殊订单奖励和连单奖励组成：

| 类型 | 规则 |
| --- | --- |
| 普通订单 | 正确交付后获得该菜品基础分 |
| 加急订单 | 剩余时间大于订单时限的一半时额外 +10 分 |
| VIP 订单 | 根据剩余时间的四分之一分段，额外奖励 15、10、5 或 0 分 |
| 连单奖励 | 开启连单后，在 20 秒内连续正确交付；第二单起每次增加 5 分，最高额外 15 分 |

错误交付和超时可中断连单。达到关卡目标分数后，可以继续完成剩余订单以争取更高星级。结算页展示得分构成、完成订单、错单、超时、烧焦与连单统计。

<table>
<tr>
<td width="50%"><img src="docs/readme-images/vip.png" alt="VIP订单奖励实测"><br>第四关 VIP 土豆泥交付：基础分 30 + 奖励 5 = 35</td>
<td width="50%"><img src="docs/readme-images/result.jpg" alt="三星结算实测"><br>第一关实测 60 分，三张订单完成，三星</td>
</tr>
</table>

### 3. 双人协作、双炉和动态工位

双人模式共享关卡与订单目标，但各自持有食材或餐盘。角色之间存在碰撞约束；共享备餐台允许一位玩家放下物品、另一位玩家取回继续加工。第三关的两台炉灶各自计时，可同时加热不同食材。第四关按照关卡配置周期性交换特定工位位置，促使玩家根据局势调整动线。

<table>
<tr>
<td width="50%"><img src="docs/readme-images/coop.png" alt="双人备餐台交接"><br>P2 取回共享备餐台上的食材</td>
<td width="50%"><img src="docs/readme-images/dynamic.png" alt="取料台与切配台动态换位"><br>第四关取料与切配台完成换位</td>
</tr>
</table>

### 4. 地图编辑器与教程

主菜单可进入第四关地图编辑器，支持交换工位、修改墙体、加载模板、保存及试玩。地图保存前调用校验器检查布局，包括关键工位及通行条件，避免明显不可玩的布局直接成为正式关卡。

单人教学不计时，按操作提示逐步完成第一份菜品。教学结束后可进入正式关卡。

<p align="center">
  <img src="docs/readme-images/editor.png" width="660" alt="第四关布局编辑器实测">
</p>

<p align="center">实际编辑界面：选中格子、工位交换、墙体修改和保存试玩</p>

## 三、总体架构与代码设计

项目将游戏规则和 Cocos2d-x 表现层分开：输入控制器负责把键盘事件转换为命令，游戏管理器统一推进关卡状态，业务对象实现各自的规则，渲染和音频读取游戏状态来表现结果。

~~~mermaid
flowchart TD
    AD[AppDelegate] --> GS[GameScene]
    GS --> IC[InputController]
    IC --> GM[GameManager]
    GS -->|每帧 dt| GM
    GM --> MAP[KitchenMap / LevelConfig / LevelMechanic]
    GM --> PI[PlayerInteraction]
    GM --> OM[OrderManager]
    PI --> PL[Player / Ingredient]
    PI --> WS[WorkStation 派生类]
    PI --> PM[PlateManager / PrepCounter]
    PI --> DS[DeliveryStation]
    DS --> OM
    OM --> RE[Recipe / Order]
    RE --> RP[RewardPolicy]
    OM --> SM[ScoreManager]
    GM -->|状态读取| GR[GameRenderer]
    GS --> GA[GameAudio]
~~~

### 1. 模块划分

| 模块 | 代表文件 | 职责 |
| --- | --- | --- |
| 应用入口与场景 | AppDelegate、GameScene | 初始化引擎、处理输入事件、逐帧驱动及切换状态 |
| 游戏控制 | GameManager | 关卡开始、更新、暂停、重开、订单投放和结算 |
| 地图与关卡 | KitchenMap、LevelConfig、LevelMechanic、MapValidator | 地图数据、关卡参数、动态机制及布局校验 |
| 玩家与交互 | Player、PlayerInteraction、InputController | 移动、碰撞、持有物品、取料及双人命令分发 |
| 食材与工位 | Ingredient、IngredientRuleManager、WorkStation 及派生类 | 保存食材状态、加工规则及工位行为 |
| 餐盘管理 | Plate、PlateManager、PrepCounter | 菜品容器、净盘/脏盘库存、洗碗及共享交接 |
| 出餐与计分 | Recipe、Order、DeliveryStation、OrderManager、RewardPolicy、ScoreManager、DishFeedback | 配方比较、交付校验、独立倒计时、奖励及差异反馈 |
| 视听表现 | GameRenderer、GameAudio | 显示地图、订单、状态、提示并播放音效 |

### 2. 关键设计思路

- **封装和职责拆分**：Player 管理角色及手中物品，Recipe 负责比较配方，OrderManager 匹配并管理订单，ScoreManager 维护计分状态，避免将所有规则集中到场景回调中。
- **继承与多态**：通过 WorkStation 的公共接口处理不同加工工位；RewardPolicy 抽象奖励算法，普通、加急、VIP 策略独立实现，无需在结算逻辑中反复判断具体类别；LevelMechanic 抽象关卡动态机制。
- **STL 与现代 C++**：使用 STL 容器保存地图、活跃订单和道具状态，使用 find_if 与 lambda 查找首个合格订单；以 unique_ptr 和 move 表达独占物品的所有权转移。
- **数据驱动关卡**：不同关卡参数集中在 LevelConfig 中，地图使用字符网格表示，减少在公共加工与交付逻辑中写死关卡信息。
- **可测试的规则层**：订单和地图等核心模块可脱离游戏画面运行，便于构造边界输入并进行自动化验证。

## 四、运行与构建

### 1. 直接运行交付包

把完整 Windows 运行包解压，进入含 **TimeKitchen.exe** 的文件夹，双击 EXE 即可。不要只复制 EXE；同目录下的 DLL、图片、OGG 音频和 fonts、res 资源是运行包的一部分。若出现 MSVC 运行库缺失提示，安装对应的 x86 Visual C++ 运行库。

### 2. 开发环境

课程交付版采用以下实际验证环境：

| 工具 | 版本 / 配置 |
| --- | --- |
| 操作系统 | Windows |
| 编译器 | MSVC 19.52.37032.0（Visual Studio Community 2026） |
| Windows SDK | 10.0.26100.0 |
| CMake | 4.2.8 |
| Cocos2d-x | 3.17，仓库内附 |
| Cocos2d-x 预编译依赖 | v3-deps-142，仓库内附 |
| C++ 标准 | C++14 |
| 构建配置 | Release / Win32 (x86) |

在 Visual Studio Installer 安装 **使用 C++ 的桌面开发** 工作负载，并安装 Git、CMake，使其可以在 PowerShell 中调用。

### 3. 下载与编译

在 PowerShell 中执行：

~~~powershell
git clone https://github.com/butterfly7019/TimeKitchen.git
cd TimeKitchen
~~~

如需严格复现课程交付时的游戏代码，可切换至以下基线（该提交不一定包含后续 README 文档更新）：

~~~powershell
git checkout 161d5cb007f595f0c3e6b6df3c3e691d93a8428b
~~~

在源码根目录配置并编译：

~~~powershell
cmake -S . -B ../TimeKitchen-build -A Win32 '-DCMAKE_POLICY_VERSION_MINIMUM=3.5' -DCMAKE_BUILD_TYPE=Release -DCMAKE_CONFIGURATION_TYPES=Release
cmake --build ../TimeKitchen-build --config Release
~~~

参数说明：

- -S . 指定源代码目录，-B 指定独立的构建目录，避免将生成文件混入源码。
- -A Win32 与本项目交付版引擎依赖的目标架构匹配。
- CMAKE_POLICY_VERSION_MINIMUM=3.5 用于兼容仓库附带的旧版 Cocos2d-x CMake 配置。
- --config Release 选择实际用于交付的构建配置。

### 4. 启动

~~~powershell
cd ../TimeKitchen-build/bin/TimeKitchen/Release
.\TimeKitchen.exe
~~~

也可打开构建目录内由 CMake 生成的 TimeKitchen.slnx，在 Visual Studio 中选择 Release / Win32，把 TimeKitchen 设为启动项目，按 Ctrl+F5 运行。请勿直接使用仓库内历史 proj.win32 解决方案进行最终版构建。

### 5. 常见问题

| 现象 | 检查方法 |
| --- | --- |
| 编译出现大量语法错误、中文相关错误 | 使用 CMake 生成的方案，确认 MSVC 编码选项 /utf-8 生效 |
| 链接错误或架构不一致 | 确认生成器平台、解决方案和引擎依赖均为 Win32 |
| CMake 提示旧版 policy 不受支持 | 使用上方兼容参数，并重新配置新的构建目录 |
| EXE 无法启动、画面或音乐缺失 | 确认运行目录包含全部 DLL 及资源，检查 x86 MSVC 运行库 |
| 第三方 libtiff 出现 LNK4075 | 已有构建曾出现此链接设置警告；若构建成功，仍应检查程序实际运行 |

## 五、操作说明

### 主菜单及关卡控制

| 按键 | 功能 |
| --- | --- |
| B | 切换单人 / 双人模式 |
| T | 切换连单模式 |
| E | 打开关卡选择 |
| 1–4 | 选择相应关卡（选关界面） |
| U | 单人选关进入教学，教学中可跳过 |
| L | 进入第四关布局编辑器（主菜单） |
| P / R / M | 暂停与继续 / 重开 / 返回主菜单 |
| N / H | 切换声音 / 打开或关闭帮助 |

### 游玩控制

| 操作 | 玩家一 | 玩家二（双人模式） |
| --- | --- | --- |
| 上下左右移动 | W / S / A / D | ↑ / ↓ / ← / → |
| 邻接工位交互 | E | 右 Shift 或 F |
| 取蔬菜、肉、土豆 | 1 / 2 / 3 | 7 / 8 / 9 |
| 丢弃食材或整盘菜品 | Q | / 或 G |
| 共享备餐台交接 | 空格 | Enter |

接近取料台后按对应数字键取料；接近切菜台、炉灶、压泥台执行交互。装盘时放入符合要求的食材，空手操作装盘台端起餐盘，然后前往出餐台提交。

### 布局编辑器控制

| 按键 | 功能 |
| --- | --- |
| W/A/S/D | 移动编辑光标 |
| E | 选择格子，再选择目标格子进行交换 |
| Q | 切换当前格子为墙体或空地 |
| 1 / 2 | 切换小图 / 中图编辑模板 |
| R | 恢复默认第四关草稿 |
| V | 校验并保存 |
| Y | 校验并保存后试玩 |
| M | 返回菜单 |

存在自定义存档时，可在选关界面按 5 游玩默认第四关。

## 六、项目结构

~~~text
TimeKitchen/
├─ Classes/                 游戏实现
│  ├─ AppDelegate.*         应用入口
│  ├─ GameScene.*           场景与输入、更新
│  ├─ GameManager.*         关卡流程
│  ├─ LevelConfig.*        关卡配置
│  ├─ KitchenMap.*         地图表示
│  ├─ Player*              玩家和交互
│  ├─ Ingredient*          食材规则
│  ├─ *Station.*           工位及加工
│  ├─ Plate*               餐盘管理
│  ├─ Order*               订单管理
│  ├─ Recipe.*             配方与匹配
│  ├─ RewardPolicy.*       特殊奖励策略
│  └─ ScoreManager.h       计分
├─ Resources/               游戏图片、音频、字体等资源
├─ cocos2d/                 引擎源码及依赖
├─ proj.win32/              Windows 平台入口
├─ tests/                   独立规则测试
├─ docs/                    开发记录及 README 图片
├─ CMakeLists.txt           项目构建配置
└─ README.md                项目说明
~~~

## 七、测试与验证

项目包含独立的 CMake 测试工程，可不启动游戏直接运行订单、地图及关卡机制测试。从仓库根目录执行：

~~~powershell
cmake -S tests -B ../TimeKitchen-tests -A Win32
cmake --build ../TimeKitchen-tests --config Debug
ctest --test-dir ../TimeKitchen-tests -C Debug --output-on-failure
~~~

交付代码基线于本机进行的 Win32 Debug 独立测试结果为 **67/67 通过，0 失败，耗时 1.14 秒**。此记录针对具体的交付代码与测试环境，并不等同于所有设备上进行完整游戏测试。

| 验证方向 | 代表测试及内容 |
| --- | --- |
| 订单匹配 | order_priority：多个同配方订单按顺序匹配 |
| 菜品诊断 | order_missing、order_quantity、order_state：缺料、多料及加工状态不同 |
| 特殊订单与连单 | order_special_fifo、order_special_combo：匹配和计分互不破坏 |
| 共享备餐台 | map_counter_handoff：双人交接食材 |
| 餐盘循环 | map_wash_cycle、map_wash_wrong：清洗恢复及普通错单回收 |
| 地图和动态机制 | map_editor、map_storage、map_moving_exchange：编辑、存档和动态换位 |
| 双炉与结算 | map_twin_cooking、map_three_stars：独立加工及星级判断 |

另外，Windows Release 版已完成构建并实际运行；本文图片均来自项目运行实测记录。建议正式交付时，在独立解压目录检查游戏能否启动，并体验至少一轮取料、加工、出餐和结算。

## 八、课程知识点及项目材料

本项目体现《程序设计范式》课程中面向对象设计、继承、多态、STL 容器及算法、现代 C++ 资源管理等知识，并在基础功能的基础上加入多类型订单奖励、双人协作与布局编辑等功能。

更完整的设计说明、实现流程、代码节选、测试证据、小组分工与 AI 使用披露见课程交付材料《限时厨房（TimeKitchen）期末项目说明文档》及附带的 AI 对话资料。游戏美术、配乐及音效由小组借助 AI 生成并整合；第三方引擎及依赖的许可记录见 cocos2d/licenses/。

