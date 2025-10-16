# OBS 流监控插件

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Build Status](https://github.com/passwind/obs-replay/workflows/build-project/badge.svg)](https://github.com/passwind/obs-replay/actions)

一个强大的 OBS Studio 插件，提供实时流监控功能和高级源预览功能，包括对隐藏源动态内容渲染的支持。

[English](README.md) | 中文

## 功能特性

- **实时流监控**：在专用停靠窗口中监控您的流输出
- **源选择**：在当前场景或任何特定源之间选择进行预览
- **隐藏源渲染**：预览隐藏源的动态内容（视频、GIF、网页源等）
- **动态内容支持**：自动处理动画内容和实时更新
- **内存高效**：适当的资源管理和自动清理
- **用户友好界面**：直观的下拉选择，包含源类型信息

## 截图展示

### 流监控界面
![流监控界面](docs/images/stream-monitor-interface.svg)

主要的流监控停靠窗口显示：
- 源选择下拉菜单，包含当前场景和所有可用源
- 实时预览区域，显示动态内容
- 刷新和设置控制按钮
- 监控状态指示器

### 隐藏源动态内容预览
![隐藏源预览](docs/images/hidden-source-preview.svg)

演示插件预览隐藏源动态内容的能力：
- 隐藏源（标记为🚫）仍可预览
- 动态网页内容、视频和动画持续更新
- 内存高效渲染，不影响主流
- 实时状态指示器和内容更新

## 安装说明

### 系统要求

- OBS Studio 30.0+（推荐）
- 兼容 Windows、macOS 和 Linux

### 下载安装

1. 从 [Releases](https://github.com/passwind/obs-replay/releases) 页面下载最新版本
2. 将插件文件解压到您的 OBS 插件目录：
   - **Windows**: `%APPDATA%/obs-studio/plugins/`
   - **macOS**: `~/Library/Application Support/obs-studio/plugins/`
   - **Linux**: `~/.config/obs-studio/plugins/`
3. 重启 OBS Studio
4. 流监控停靠窗口将出现在停靠菜单中

### 从源码构建

#### 构建要求

| 平台 | 工具 |
|------|------|
| Windows | Visual Studio 17 2022 |
| macOS | Xcode 16.0+ |
| Linux | GCC 9+ 或 Clang 10+ |
| 全平台 | CMake 3.30.5+ |

#### 构建步骤

```bash
# 克隆仓库
git clone https://github.com/passwind/obs-replay.git
cd obs-replay

# 配置和构建
cmake --preset macos  # 或 windows/linux
cmake --build --preset macos --config Release

# 安装（可选）
cmake --install build_macos --config Release
```

## 使用方法

### 基本使用

1. **打开流监控**：在 OBS Studio 中转到 `停靠` → `Stream Monitor`
2. **选择源**：使用下拉菜单在以下选项中选择：
   - "Current Scene" - 显示活动场景输出
   - 任何可用源 - 显示特定源内容
3. **监控内容**：预览窗口显示实时内容

### 高级功能

#### 隐藏源监控

插件可以渲染隐藏源的动态内容：

1. 在场景中隐藏一个源（源列表中的眼睛图标）
2. 从流监控下拉菜单中选择隐藏的源
3. 插件将自动启用渲染进行预览
4. 动态内容（视频、GIF、网页源）将实时更新

#### 支持的源类型

- **视频源**：MP4、MOV、AVI 文件的实时播放
- **图像源**：静态图像和动画 GIF
- **网页源**：具有动态内容的浏览器源
- **游戏捕获**：实时游戏画面
- **窗口捕获**：实时窗口内容
- **摄像头源**：网络摄像头和捕获设备源

## 配置说明

插件自动检测并列出所有可用源。基本功能无需额外配置。

## 故障排除

### 常见问题

**问：源下拉菜单只显示"Current Scene"**
答：点击刷新按钮或重启 OBS Studio 重新加载源列表。

**问：隐藏源预览显示黑屏**
答：确保源配置正确且媒体文件存在。

**问：多个预览导致性能问题**
答：插件针对单源预览进行了优化。避免同时运行多个实例。

### 调试信息

启用 OBS Studio 调试日志以获取详细的插件信息：
1. 转到 `帮助` → `日志文件` → `上传当前日志文件`
2. 在日志中查找 "stream-monitor" 条目

## 贡献指南

我们欢迎贡献！请查看 [CONTRIBUTING.md](CONTRIBUTING.md) 了解指南。

### 开发环境设置

1. Fork 仓库
2. 创建功能分支
3. 进行更改
4. 彻底测试
5. 提交拉取请求

## 致谢

本插件基于以下优秀项目构建：

- **[OBS Studio](https://obsproject.com/)** - 令人惊叹的开源流媒体软件
- **[OBS Plugin Template](https://github.com/obsproject/obs-plugintemplate)** - 官方插件开发模板

特别感谢 OBS Studio 开发团队和社区创建了如此强大且可扩展的平台。

## 许可证

本项目采用 MIT 许可证 - 详情请参阅 [LICENSE](LICENSE) 文件。

## 支持

- **问题反馈**：[GitHub Issues](https://github.com/passwind/obs-replay/issues)
- **讨论交流**：[GitHub Discussions](https://github.com/passwind/obs-replay/discussions)
- **文档说明**：[Wiki](https://github.com/passwind/obs-replay/wiki)

## 更新日志

详细的更改历史请参阅 [CHANGELOG.md](CHANGELOG.md)。

---

**注意**：本插件与 OBS Studio 官方无关联。这是一个独立的社区项目。