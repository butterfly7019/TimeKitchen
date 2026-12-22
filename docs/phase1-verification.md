# TimeKitchen 第一阶段验收

基线为 `437b2d9`。Windows 使用 Visual Studio 2026、MSVC 19.52、CMake 4.2.8，目标平台为 Win32。以下 PowerShell 命令从仓库根目录运行。

## 客户端

```powershell
cmake -S . -B ../tk-client -A Win32 '-DCMAKE_POLICY_VERSION_MINIMUM=3.5' -DCMAKE_BUILD_TYPE=Release -DCMAKE_CONFIGURATION_TYPES=Release
cmake --build ../tk-client --config Release --parallel 5
```

修复 Win32 音频头文件缺少 functional 及应用目标编码设置不一致的问题后，Release 构建成功。运行 bin/TemplateCpp/Release/TemplateCpp.exe 后观察 5 秒，窗口有响应，输出目录包含原有资源。部分源文件仍有 C4828 编码警告。

## 核心逻辑

```powershell
cmake -S tests -B ../tk-tests -A Win32
cmake --build ../tk-tests --config Debug --parallel 3
ctest --test-dir ../tk-tests -C Debug --output-on-failure
```

本次 57 项全部通过。原有 49 项涵盖订单、计分、地图、交接和洗碗等规则。新增 8 项分别覆盖四关的单人和双人模式，检查选关、暂停 20 秒时关卡及订单和换位计时冻结、恢复、重开、无人操作结算、再次重开和返回菜单。

仍需实机验证四关达标难度、双人键盘冲突、加工中暂停、编辑器跨进程读档、音效和不同缩放比例下的界面显示。
