# 构建与打包流程

本文说明 VUPRS Client 从源码到 Windows 安装包的完整流程。

## 总流程

```text
CMake 配置
      ↓
编译 / 链接  ->  build/vuprs_client.exe
      ↓
运行测试     ->  vuprs_client_tests
      ↓
windeployqt  ->  build-portable/VUPRS-Client/
      ↓
Inno Setup   ->  dist/VUPRS-Client-<版本>-x64-setup.exe
```

## 环境要求

| 依赖 | 说明 |
| :--- | :--- |
| 系统 | Windows 10/11 64 位 |
| Qt | 6.11 MinGW 64 位 (Core, Widgets, Network, Test, Svg) |
| MinGW | 13.1, 随 Qt 安装 |
| CMake | 3.16 或更新版本 |
| Shell | Git Bash 或 MSYS2 Bash 用于构建 |
| PowerShell | Windows PowerShell 5.1 或更新版本用于打包 |
| Inno Setup | 6.5 或更新版本, 仅生成安装包时需要 |

默认工具路径:

```text
QT_ROOT   = D:/QT6.11/6.11.0/mingw_64
MINGW_BIN = D:/QT6.11/Tools/mingw1310_64/bin
```

Qt 或 MinGW 安装在其他位置时, 设置 `QT_ROOT` 和 `MINGW_BIN`.

## 1. 配置与编译

在仓库根目录使用 Git Bash:

```bash
./build.sh
```

`build.sh` 会:

1. 在 `build/` 下运行 CMake 配置.
2. 从 `CMakeLists.txt` 读取版本号 (当前为 `1.0.0`).
3. 生成 `app_version.h`.
4. 生成 Windows 资源文件, 写入 exe 图标和版本信息.
5. 编译 `vuprs_client_core`, 静态 FFTW3 和 `vuprs_client`.
6. 编译并运行 `vuprs_client_tests`.

产物:

```text
build/vuprs_client.exe
build/vuprs_client_tests.exe
```

常用参数:

```bash
./build.sh --clean      # 删除 build/ 后重新配置
./build.sh --debug      # Debug 构建
./build.sh --no-tests   # 跳过测试
BUILD_TYPE=Release ./build.sh
```

`app_version.h` 和 Windows `.rc` 文件生成在 build 目录, 不需要手动修改.

## 2. 运行测试

`build.sh` 默认会在末尾运行测试. 也可以单独运行:

```bash
ctest --test-dir build --output-on-failure
```

## 3. 生成绿色版

在 PowerShell 中运行:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/package_windows.ps1
```

打包脚本会:

1. 构建 `vuprs_client` (使用 `-SkipBuild` 时跳过).
2. 复制 exe 到 `build-portable/VUPRS-Client/`.
3. 用 `windeployqt` 部署 Qt DLL 和所需插件.
4. 补齐 MinGW 运行库.
5. 检查 `vuprs_client.exe`, `Qt6Core.dll` 和 `platforms\qwindows.dll`.
6. 写入绿色版 README.
7. 生成 `build-portable/VUPRS-Client-portable.zip`.

产物:

```text
build-portable/VUPRS-Client/              绿色版目录
build-portable/VUPRS-Client-portable.zip  绿色版压缩包
```

常用参数:

```powershell
-SkipBuild              # 直接打包当前 exe
-BuildDir build         # 指定 CMake 构建目录
-OutDir build-portable  # 指定输出目录
-NoZip                  # 不生成 zip
```

## 4. 生成 Windows 安装包

先安装 Inno Setup 6.5 或更新版本:

```powershell
winget install JRSoftware.InnoSetup
```

然后运行:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build_installer.ps1
```

脚本会:

1. 从 `CMakeLists.txt` 读取版本号, 也可用 `-Version` 覆盖.
2. 在 `PATH`, `Program Files` 或 `%LOCALAPPDATA%\Programs` 中查找 `ISCC.exe`.
3. 调用 `package_windows.ps1` 生成绿色版; 使用 `-SkipPortable` 时跳过.
4. 把版本号, 绿色版目录和输出目录传给 `installer/windows/vuprs_client.iss`.
5. 用 Inno Setup 编译安装包.

产物:

```text
dist/VUPRS-Client-<版本>-x64-setup.exe
```

安装包行为:

- 用户级安装, 不需要管理员权限.
- 默认安装到 `%LOCALAPPDATA%\Programs\VUPRS Client`.
- 中文/英文安装界面.
- 开始菜单快捷方式, 可选桌面快捷方式.
- 可选 `.vbf` / `.vscn` 文件关联:
  - `.vbf` 使用 `--playback` 打开;
  - `.vscn` 使用 `--scan-playback` 打开.
- 在 Windows“应用和功能”中注册卸载程序.
- 卸载时删除程序和文件关联, 但保留用户配置和录制文件.

常用参数:

```powershell
-SkipBuild                     # 复用当前 exe
-SkipPortable                  # 复用 build-portable/VUPRS-Client
-Version 1.0.0                 # 覆盖版本号
-InnoSetupCompiler <path>      # 指定 ISCC.exe
```

## 产物说明

| 路径 | 说明 |
| :--- | :--- |
| `build/vuprs_client.exe` | Release 可执行文件 |
| `build/app_version.h` | 生成的版本头文件 |
| `build-portable/VUPRS-Client/` | 绿色版目录 |
| `build-portable/VUPRS-Client-portable.zip` | 绿色版压缩包 |
| `dist/VUPRS-Client-<版本>-x64-setup.exe` | 安装包 |

`build*` 和 `dist/` 已被 Git 忽略.

## 版本号

版本号只在 `CMakeLists.txt` 中定义:

```cmake
project(vuprs_client VERSION 1.0.0 LANGUAGES CXX)
```

它会同时用于:

- `app_version.h` 和 `vuprs_client.exe --version`;
- Windows exe 版本资源;
- 绿色版 README;
- 安装包文件名和“应用和功能”中的版本.

发布新版本时修改这个值并更新 `docs/releases/` 后重新构建即可.

## 干净重建

```bash
./build.sh --clean
```

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build_installer.ps1 -SkipBuild
```

如果 `build-portable` 或 `dist` 里还有旧产物, 可以先删除, 或谨慎使用 `-SkipBuild` / `-SkipPortable`.

## 自动发布 GitHub Release

GitHub Actions 工作流位于 `.github/workflows/windows-release.yml`, 推送版本标签时会自动构建并发布 GitHub Release.

发布标签要求:

- 标签必须为 `v<版本号>`, 且与 `CMakeLists.txt` 中的版本一致.
- 发布说明文件必须存在: `docs/releases/<标签>.md`.

工作流会:

1. 安装 Qt 6.11 MinGW 64 位和对应的 MinGW 工具链.
2. 运行 `./build.sh` (构建并运行测试).
3. 安装 Inno Setup, 运行 `scripts/build_installer.ps1 -SkipBuild`.
4. 生成 `dist/SHA256SUMS.txt`.
5. 把安装包, 绿色版 zip 和校验文件上传为工作流产物.
6. 使用对应发布说明创建或更新该标签的 GitHub Release.

示例:

```bash
git tag v1.0.0
git push origin v1.0.0
```

当前工作流不包含代码签名; 如果需要签名, 可加入证书和 `signtool` 步骤.

## 常见问题

- **找不到 Qt**: 设置 `QT_ROOT` 为 Qt 的 `mingw_64` 目录.
- **找不到 MinGW**: 设置 `MINGW_BIN` 为 Qt 的 `Tools/mingw1310_64/bin` 目录.
- **链接时报 `cannot open output file vuprs_client.exe`**: 先关闭正在运行的 `vuprs_client.exe`.
- **找不到 `ISCC.exe`**: 安装 Inno Setup 6.5+ 或用 `-InnoSetupCompiler` 指定路径.
- **安装包触发 SmartScreen**: 当前安装包未签名; 代码签名需要证书和 `signtool`.
- **升级安装时文件被占用**: 先关闭旧版本程序.

## 发布检查清单

1. 修改 `project(... VERSION ...)` 并更新发布说明.
2. 运行 `./build.sh`, 确认测试通过.
3. 运行 `scripts/build_installer.ps1`.
4. 在干净的 Windows 10/11 x64 虚拟机上以普通用户安装.
5. 验证快捷方式, 中英文安装界面, `.vbf` / `.vscn` 关联, 回放和卸载.
6. 可选: 对 exe 和安装包进行代码签名.
