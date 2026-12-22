# TimeKitchen 第二阶段验收

基线 a38db3a，Windows、VS 2026、Win32 Release。客户端使用 CMake 生成的工程。独立测试使用 Win32 Debug。
从仓库根目录执行以下 PowerShell 命令。

    cmake -S . -B ../tk-client -A Win32 '-DCMAKE_POLICY_VERSION_MINIMUM=3.5' -DCMAKE_BUILD_TYPE=Release -DCMAKE_CONFIGURATION_TYPES=Release
    cmake --build ../tk-client --config Release --parallel 5
    cmake -S tests -B ../tk-tests -A Win32
    cmake --build ../tk-tests --config Debug --parallel 3
    ctest --test-dir ../tk-tests -C Debug --output-on-failure

程序位于 bin/TimeKitchen/Release/TimeKitchen.exe。解压验证 68 个文件一致，窗口启动后 4 秒有响应。59 项逻辑测试通过，新增 map_shift_cycles、map_save_retry。

## 设计与答辩

- GameScene 组合 GameManager、SceneEffects、GameAudio、GameRenderer，通过 InputController 转换键盘事件。GameRenderer 持有只读引用，绘制节点由场景树管理。场景先构造模型和显示状态，再构造引用它们的渲染器。
- LevelConfig 集中布局、餐盘、洗碗时间、订单和换位周期。修改第四关换位速度只需调整配置中的 25 秒。静态厨房和移动厨房通过 LevelMechanic 虚函数分派，重开时由 unique_ptr 替换实例。切换关卡无需手工释放对象。
- STL 容器保存订单、布局与绘制缓存。移动厨房跨过多个周期时逐次执行换位，保留剩余时间。暂停由 GameManager 统一阻止推进。
- 渲染仍由同一个 GameRenderer 承担厨房和 HUD，尚未独立为两个类。题目特殊提示、地图校验及编辑入口仍有按关卡区分的逻辑。

## 验收边界

本机引擎默认 XML 存储无法写入。已处理空指针、保存失败提示和重试，独立探针验证了便携文件写入后重读。程序旁已有有效 TimeKitchen.layout 时优先使用它，否则读取默认存档，最后在 Windows 尝试旧 TemplateCpp 布局。更换试玩目录时请保留便携文件。没有验证实际旧存档迁移和完整跨进程操作。

建议手测四关单人达标、双人交接、静音与帮助页、换位动画、编辑器 V 保存后退出重进、Y 保存并试玩。未验证其他平台或旧版原生工程。
