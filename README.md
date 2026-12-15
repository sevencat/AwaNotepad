<p align="center">
  <img src="./logo.jpg" alt="AwaNotepad" width="640" />
</p>

# AwaNotepad

AwaNotepad 是一款运行在 **Windows** 上的轻量级多标签文本与代码编辑器，基于 [AwAUI](https://awaui.com)（纯 C# 自绘界面引擎）与 **monac**（C17 + Direct2D/DirectWrite 原生编辑器引擎）构建。界面与功能设置参照 [Notepad4](https://github.com/zufuliu/notepad4)，目标是像 Notepad4 一样快速启动、低资源占用，同时具备现代多标签编辑体验。

## 特性

- **多标签编辑**：单宿主（`NativeViewHost`）切换多个文档会话，非活动标签页保留在内存中，切换零闪烁。
- **原生编辑器内核**：`monac.dll` 提供 Direct2D 渲染、撤销/重做、多光标、代码折叠、查找/替换浮层、中文输入法、高 DPI 支持。
- **界面与语法高亮**：内置 JSON/JSONC 词法器，并通过 monac 自定义词法器 API 支持 INI、YAML、XML、Markdown、SQL、C#、C/C++、JavaScript/TypeScript、Python、CSS/SCSS、Batch、PowerShell、Java、Go、Rust 等常用语言。
- **Notepad4 风格菜单与命令**：完整的文件 / 编辑 / 搜索 / 视图 / 编码 / 行尾 / 语法 / 帮助原生菜单栏与工具栏，支持行复制/删除/移动/合并/交换、排序、去重、大小写转换、插入日期时间与 GUID 等编辑命令。
- **编码与行尾管理**：自动检测 UTF-8、UTF-8 BOM、UTF-16 LE/BE、UTF-32 LE/BE、ANSI、OEM；支持 CRLF / LF / CR 行尾切换并在保存时按当前设置写回。
- **多语言界面**：默认简体中文（`zh-CN`），支持切换英文（`en-US`），可在“视图 → 界面语言”或设置窗口中切换，选择会持久化。
- **主题与字体**：浅色 / 深色主题；界面字体与编辑器字体均可在设置窗口中从系统已安装字体下拉选择（支持筛选），编辑器字号与制表符宽度可调。
- **查找与定位**：复用 monac 内置查找/替换浮层，另有独立“转到行”窗口。
- **独立对话框**：设置、关于、转到行均为独立顶层窗口，避免被原生编辑器遮挡。
- **NativeAOT 发布**：支持发布为单文件原生可执行程序，无需安装 .NET 运行时。

## 截图

> 可以将运行截图放在 `docs/screenshots/` 并在此处引用。

## 环境要求

- Windows 10 / 11（x64）
- [.NET 10 SDK](https://dotnet.microsoft.com/download)
- `monac.dll` / `monac_lsp.dll` 已随仓库放在 `src/AwaNotepad/Native/` 下（已编译产物，无需自行构建；如需重新编译请参考 [monac](https://github.com/) 源码）。

## 快速开始

```powershell
# 运行
dotnet run --project src\AwaNotepad\AwaNotepad.csproj

# 运行并打开指定文件
dotnet run --project src\AwaNotepad\AwaNotepad.csproj -- path\to\file.cs

# 使用软件渲染 / 深色主题启动
dotnet run --project src\AwaNotepad\AwaNotepad.csproj -- --software --dark
```

命令行参数：

| 参数 | 说明 |
| --- | --- |
| `<文件路径>...` | 启动时打开这些文件 |
| `--dark` / `--light` | 强制深色 / 浅色主题启动 |
| `--software` | 使用软件渲染后端 |

## 构建与测试

```powershell
# 构建整个解决方案
dotnet build AwaNotepad.slnx

# 运行测试（含文件编码、monac 绑定、本地化与 AwAUI Headless 界面测试）
dotnet test tests\AwaNotepad.Tests\AwaNotepad.Tests.csproj
```

### NativeAOT 发布

```powershell
dotnet publish src\AwaNotepad\AwaNotepad.csproj -c Release -r win-x64 `
  --self-contained true -p:PublishAot=true -p:StripSymbols=true `
  -o publish\win-x64
```

如果在受限环境中链接阶段报 `LNK1181: 无法打开输入文件 advapi32.lib`（MSBuild 无法自动探测 Windows SDK 库目录），可显式指定 SDK 的 x64 库目录后重试：

```powershell
dotnet publish src\AwaNotepad\AwaNotepad.csproj -c Release -r win-x64 `
  --self-contained true -p:PublishAot=true -p:StripSymbols=true `
  -p:AwaNativeSdkUmLibPath="E:\Windows Kits\10\Lib\10.0.26100.0\um\x64" `
  -p:AwaNativeSdkUcrtLibPath="E:\Windows Kits\10\Lib\10.0.26100.0\ucrt\x64" `
  -o publish\win-x64
```

发布目录包含 `AwaNotepad.exe`（原生可执行文件）以及运行所需的 `monac.dll`、`monac_lsp.dll`。

## 常用快捷键

| 快捷键 | 功能 |
| --- | --- |
| `Ctrl+N` / `Ctrl+T` | 新建标签页 |
| `Ctrl+O` | 打开文件 |
| `Ctrl+S` / `Ctrl+Shift+S` | 保存 / 另存为 |
| `Ctrl+W` | 关闭当前标签页 |
| `Ctrl+Tab` / `Ctrl+Shift+Tab` | 切换标签页 |
| `F5` / `F6` | 重新加载 / 另存为 |
| `Ctrl+F` / `Ctrl+H` | 查找 / 替换（monac 内置浮层） |
| `Ctrl+G` | 转到行 |
| `Ctrl+Z` / `Ctrl+Y` | 撤销 / 重做 |
| `Ctrl+D` / `Ctrl+Shift+D` | 复制当前行 / 删除当前行 |
| `Ctrl+J` | 合并行 |
| `Alt+↑` / `Alt+↓` | 上移 / 下移当前行 |
| `Alt+S` | 交换相邻行 |
| `Alt+T` / `Alt+R` / `Alt+B` | 清除行尾空白 / 删除空行 / 合并多余空行 |
| `Alt+O` | 行升序排序 |
| `Ctrl+Shift+U` / `Ctrl+U` / `Ctrl+Alt+U` | 大写 / 小写 / 反转大小写 |
| `Ctrl+F5` | 插入日期时间 |
| `Ctrl+Shift+W` | 自动换行 |
| `Ctrl+Shift+N` | 显示行号 |
| `Ctrl+Shift+G` | 显示缩进参考线 |
| `Ctrl+F11` | 显示/隐藏工具栏 |
| `Ctrl++` / `Ctrl+-` / `Ctrl+0` | 放大 / 缩小 / 重置缩放 |
| `Ctrl+F12` | 打开设置 |

## 项目结构

```text
AwaNotepad.slnx
├─ src/
│  ├─ Monac.Interop/          # monac / monac_lsp 的 .NET P/Invoke 绑定（LibraryImport + SafeHandle）
│  │  ├─ MonacNative.cs
│  │  ├─ MonacStructs.cs
│  │  ├─ MonacEditor.cs
│  │  ├─ MonacSafeHandle.cs
│  │  └─ MonacLsp.cs
│  └─ AwaNotepad/             # AwAUI 桌面应用
│     ├─ Program.cs           # 入口与组合根
│     ├─ MainPage.awaui(.cs)  # 主界面：工具栏、标签栏、编辑器区域
│     ├─ StatusBar.awaui(.cs) # 状态栏
│     ├─ Assets/AwaNotepad.ico
│     ├─ Native/              # monac.dll / monac_lsp.dll
│     ├─ Controls/MonacEditorHost.cs
│     ├─ Interop/             # Win32 原生窗口钩子与光标处理
│     ├─ Services/            # 文档管理、编码、主题、本地化、语法、编辑命令、字体目录
│     ├─ Views/               # 设置 / 关于 / 转到行 独立对话框
│     └─ Styles/app.css       # 界面样式（浅色/深色、对话框控件）
└─ tests/
   └─ AwaNotepad.Tests/       # xUnit + AwAUI.Headless 测试
```

## 配置

设置保存在 `%APPDATA%\AwaNotepad\AwaNotepad.ini`（INI 格式，键名与 Notepad4 风格一致），包含字体、字号、Tab 宽度、缩进方式、主题、语言、工具栏显示状态与最近打开文件列表。

## 第三方组件

- **monac** — 轻量 C17 编辑器引擎（Direct2D / DirectWrite / Win32），以 DLL 形式集成。
- **AwAUI 0.2.0** — 纯 C# 自绘 UI 框架（NuGet 包）。
- 界面与快捷键设计参考 **Notepad4** / Notepad2++。

## 许可证

本项目采用 [Apache License 2.0](LICENSE)。
