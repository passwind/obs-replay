# OBS Stream Monitor Plugin

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Build Status](https://github.com/passwind/obs-replay/workflows/build-project/badge.svg)](https://github.com/passwind/obs-replay/actions)

A powerful OBS Studio plugin that provides real-time stream monitoring capabilities with advanced source preview functionality, including support for hidden source dynamic content rendering.

## Features

- **Real-time Stream Monitoring**: Monitor your stream output in a dedicated dock widget
- **Source Selection**: Choose between current scene or any specific source for preview
- **Hidden Source Rendering**: Preview dynamic content from hidden sources (videos, GIFs, web sources, etc.)
- **Dynamic Content Support**: Automatically handles animated content and live updates
- **Memory Efficient**: Proper resource management with automatic cleanup
- **User-friendly Interface**: Intuitive dropdown selection with source type information

## Screenshots

### Stream Monitor Interface
![Stream Monitor Interface](docs/images/stream-monitor-interface.svg)

The main Stream Monitor dock widget showing:
- Source selection dropdown with current scene and all available sources
- Real-time preview area with live content
- Control buttons for refresh and settings
- Status indicators for monitoring state

### Hidden Source Dynamic Content Preview
![Hidden Source Preview](docs/images/hidden-source-preview.svg)

Demonstration of the plugin's ability to preview dynamic content from hidden sources:
- Hidden sources (marked with 🚫) can still be previewed
- Dynamic web content, videos, and animations continue updating
- Memory-efficient rendering without affecting the main stream
- Real-time status indicators and content updates

## Installation

### Prerequisites

- OBS Studio 30.0+ (recommended)
- Compatible with Windows, macOS, and Linux

### Download and Install

1. Download the latest release from the [Releases](https://github.com/passwind/obs-replay/releases) page
2. Extract the plugin files to your OBS plugins directory:
   - **Windows**: `%APPDATA%/obs-studio/plugins/`
   - **macOS**: `~/Library/Application Support/obs-studio/plugins/`
   - **Linux**: `~/.config/obs-studio/plugins/`
3. Restart OBS Studio
4. The Stream Monitor dock will appear in the Docks menu

### Building from Source

#### Requirements

| Platform | Tool |
|----------|------|
| Windows | Visual Studio 17 2022 |
| macOS | Xcode 16.0+ |
| Linux | GCC 9+ or Clang 10+ |
| All | CMake 3.30.5+ |

#### Build Steps

```bash
# Clone the repository
git clone https://github.com/passwind/obs-replay.git
cd obs-replay

# Configure and build
cmake --preset macos  # or windows/linux
cmake --build --preset macos --config Release

# Install (optional)
cmake --install build_macos --config Release
```

## Usage

### Basic Usage

1. **Open Stream Monitor**: Go to `Docks` → `Stream Monitor` in OBS Studio
2. **Select Source**: Use the dropdown to choose between:
   - "Current Scene" - Shows the active scene output
   - Any available source - Shows specific source content
3. **Monitor Content**: The preview window displays real-time content

### Advanced Features

#### Hidden Source Monitoring

The plugin can render dynamic content from hidden sources:

1. Hide a source in your scene (eye icon in Sources list)
2. Select the hidden source from the Stream Monitor dropdown
3. The plugin will automatically enable rendering for preview
4. Dynamic content (videos, GIFs, web sources) will update in real-time

#### Source Types Supported

- **Video Sources**: MP4, MOV, AVI files with live playback
- **Image Sources**: Static images and animated GIFs
- **Web Sources**: Browser sources with dynamic content
- **Game Capture**: Real-time game footage
- **Window Capture**: Live window content
- **Camera Sources**: Webcam and capture device feeds

## Configuration

The plugin automatically detects and lists all available sources. No additional configuration is required for basic functionality.

## Troubleshooting

### Common Issues

**Q: The source dropdown only shows "Current Scene"**
A: Click the refresh button or restart OBS Studio to reload the source list.

**Q: Hidden source preview shows black screen**
A: Ensure the source is properly configured and the media file exists.

**Q: Performance issues with multiple previews**
A: The plugin is optimized for single source preview. Avoid running multiple instances simultaneously.

### Debug Information

Enable OBS Studio debug logging for detailed plugin information:
1. Go to `Help` → `Log Files` → `Upload Current Log File`
2. Look for "stream-monitor" entries in the log

## Contributing

We welcome contributions! Please see [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

### Development Setup

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test thoroughly
5. Submit a pull request

## Acknowledgments

This plugin is built upon the excellent foundation provided by:

- **[OBS Studio](https://obsproject.com/)** - The amazing open-source streaming software
- **[OBS Plugin Template](https://github.com/obsproject/obs-plugintemplate)** - Official plugin development template

Special thanks to the OBS Studio development team and community for creating such a powerful and extensible platform.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Support

- **Issues**: [GitHub Issues](https://github.com/passwind/obs-replay/issues)
- **Discussions**: [GitHub Discussions](https://github.com/passwind/obs-replay/discussions)
- **Documentation**: [Wiki](https://github.com/passwind/obs-replay/wiki)

## Changelog

See [CHANGELOG.md](CHANGELOG.md) for a detailed history of changes.

---

**Note**: This plugin is not officially affiliated with OBS Studio. It is an independent community project.
