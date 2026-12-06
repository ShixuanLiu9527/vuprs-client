<p align="center">
  <img src="../ui/icons/app_icon.svg" alt="VUPRS Client 图标" width="120" height="120" />
</p>

<h1 align="center">VUPRS Client</h1>

<p align="center"><strong>Vehicle Underbody Positioning and Recognition System — Client</strong></p>

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C.svg?style=flat-square" alt="C++17" />
  <img src="https://img.shields.io/badge/Qt-6%20Widgets-064F8C.svg?style=flat-square" alt="Qt 6" />
  <img src="https://img.shields.io/badge/platform-Windows%2010%2F11-lightgrey.svg?style=flat-square" alt="Platform" />
  <img src="https://img.shields.io/badge/license-MIT-green.svg?style=flat-square" alt="MIT License" />
  <img src="https://img.shields.io/github/v/release/ShixuanLiu9527/vuprs-client?style=flat-square&amp;label=release" alt="Latest release" />
</p>

<p align="center"><a href="../README.md">English</a> &nbsp;|&nbsp; <b>简体中文</b></p>

VUPRS 上位机客户端, 基于 Qt 6 Widgets 的 Windows 桌面程序. 通过单条 TCP 连接与板端服务器通信, 实时显示波束形成波形与空间扫描热力图, 支持推理结果展示, `.vbf`/`.vscn` 录制与回放以及 CSV 导出. 属于 [VUPRS](https://github.com/ShixuanLiu9527/vuprs) 项目.

## 功能

- **单 TCP 连接** - JSON 控制命令, 服务端主动推送 BF / 扫描 / 推理二进制帧.
- **板卡与联调** - 连接板卡地址/端口可在 `设置` 中修改并保存到 `client_config.json` (默认 `192.168.50.10:8080`); 无板卡时可用 `vuprs_mock_server` 联调.
- **波束控制** - 参数读取与修改, 波束算法切换, 指向调整, 启动, 停止与复位.
- **BF 波形** - 实时绘制, 自动跟随, 冻结, 缩放平移, 光标读数, 按像素 min/max 降采样, 科学计数法纵轴和自适应/固定/零中心显示模式.
- **空间扫描** - 可选 MVDR-DL / CBF 扫描, 支持二维热力图或可拖动的三维半球视图, 左侧为 1 度插值扫描数据, 右侧为横向推理柱状图; 支持功率(dB)与线性(a.u.)显示模式.
- **界面** - 中英文界面切换, 浅色/深色主题, 微软雅黑 / Noto Sans 字体.
- **推理结果** - Q31 tensor 按帧归一化显示, 标记 argmax.
- **录制回放** - 自描述 `.vbf` BF 录制, 可选 16 bit 对称量化(默认)或 32 bit 原始采样, 支持时间段回放; `.vscn` 扫描功率录制/回放; 三列 `alt,az,power_db` CSV 导出.

## 软件界面

<div align="center">
  <img src="./images/real_scan.png" alt="VUPRS 上位机空间扫描热力图" width="44%" />
  <img src="./images/real_bf.png" alt="VUPRS 上位机 BF 波形回放" width="44%" />
  <br/>
  <em>VUPRS 上位机: 左侧为空间扫描热力图, 右侧为 BF 波形回放</em>
</div>


## 文档

| 文档 | 内容 |
| :--- | :--- |
| [使用说明](./usage_cn.md) | 连接, 控制, 显示, 录制, 回放, 设置与常见问题 |
| [`.vbf` 格式](./vbf_format_cn.md) | 逐字节文件结构, 数据类型与读取规则 |
| [`.vscn` 格式](./scan_format_cn.md) | 扫描功率录制结构与 CSV 列定义 |
| [读取录制文件](./read_recordings_cn.md) | Python(list) 与 MATLAB(矩阵) 读取示例 |
| [网络协议](./protocol_cmd_cn.md) | 控制命令, 错误码与数据帧格式 |
| [配置模板](./client_config.json) | 客户端默认配置 |
| [v1.0.0 发布说明](./releases/v1.0.0.md) | 英文功能发布文档 |

## 环境依赖

| 依赖 | 说明 |
| :--- | :--- |
| 操作系统 | Windows 10/11 |
| Qt | 6.11 MinGW 64-bit (Core, Widgets, Network, Test) |
| MinGW | 13.1 (随 Qt 安装) |
| CMake | >= 3.16 |
| Shell | Git Bash 或 MSYS2 Bash |

## 构建

在 Git Bash 中执行:

```bash
./build.sh
```

默认 Release 构建, 构建后运行测试, 产物为 `build/vuprs_client.exe`. Qt/MinGW 路径可通过 `QT_ROOT` 和 `MINGW_BIN` 覆盖.

完整流程见 [构建与打包流程](build_cn.md).

## 打包

生成可拷贝到其它 Windows 电脑的绿色版目录和 zip (包含 Qt DLL, 平台插件和 MinGW 运行库):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/package_windows.ps1
```

产物为 `build-portable/VUPRS-Client/` 和 `build-portable/VUPRS-Client-portable.zip`. 目标电脑无需安装 Qt, 拷贝或解压整个目录后运行 `vuprs_client.exe` 即可. 加 `-SkipBuild` 可直接打包当前 exe; `-BuildDir`, `-OutDir`, `-NoZip` 可覆盖默认路径或跳过压缩.

需要用户级 Windows 安装包时, 安装 Inno Setup 6.5 或更新版本, 然后运行:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build_installer.ps1
```

安装包输出到 `dist/VUPRS-Client-<版本>-x64-setup.exe`, 会创建开始菜单快捷方式, 可选桌面快捷方式, 并可关联 `.vbf` / `.vscn` 文件. 卸载会删除程序和文件关联, 但保留用户配置和录制文件. 可用 `-SkipBuild`, `-SkipPortable`, `-InnoSetupCompiler` 控制构建过程.

推送 `v*` 版本标签会由 GitHub Actions 自动构建并发布 Release, 详见 [自动发布 GitHub Release](build_cn.md).

## 运行

```bash
# 板卡直连
./build/vuprs_client.exe --connect --host 192.168.50.10 --port 8080

# 本地 mock
./build/vuprs_client.exe --connect --host 127.0.0.1 --port 18080

# BF 回放
./build/vuprs_client.exe --playback recordings/xxx.vbf

# 扫描回放
./build/vuprs_client.exe --scan-playback recordings/xxx.vscn
```

详见 [使用说明](./usage_cn.md).

## 仓库结构

| 路径 | 内容 |
| :--- | :--- |
| `app/` | 程序入口 |
| `core/` | 帧编解码, 斐波那契网格, 波形环形缓冲, 配置读写 |
| `net/` | TCP 控制/数据客户端与命令队列 |
| `record/` | `.vbf`/`.vscn` 读写, CSV 导出与录制线程 |
| `ui/` | 主窗口, 主题, 应用图标与资源 |
| `ui/widgets/` | 波形, 频谱, 半球热力图与推理控件 |
| `ui/dialogs/` | 设置与时间段对话框 |
| `3rdparty/fftw3/` | 频谱使用的 FFTW 源码 |
| `tests/` | 协议, 网格, 缓冲, 配置, 录制与回放测试 |
| `scripts/` | 打包脚本 |
| `docs/` | 使用说明, 协议与文件格式文档 |
| `build.sh` | 构建脚本 |
| `CMakeLists.txt` | 构建定义 |

## 许可证

本项目采用 [MIT License](../LICENSE) 许可协议.

---

_Shixuan Liu 2025–2026_
