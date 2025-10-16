# Changelog

All notable changes to the OBS Stream Monitor Plugin will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- Initial release of OBS Stream Monitor Plugin
- Real-time stream monitoring in dedicated dock widget
- Source selection dropdown with current scene and all available sources
- Hidden source dynamic content rendering support
- Memory-efficient resource management with automatic cleanup
- Support for various source types (video, image, web, game capture, etc.)
- Comprehensive documentation in English and Chinese
- MIT license for open source distribution

### Features
- **Stream Monitor Dock**: Dedicated UI widget for monitoring stream content
- **Source Selection**: Dropdown menu to choose between current scene or specific sources
- **Hidden Source Rendering**: Ability to preview dynamic content from hidden sources
- **Dynamic Content Support**: Real-time updates for videos, GIFs, and web sources
- **Cross-platform Support**: Compatible with Windows, macOS, and Linux
- **User-friendly Interface**: Intuitive controls with source type information

### Technical Implementation
- `VideoPreviewWidget` with `setSourceByName` method for source-specific rendering
- `obs_source_inc_showing/dec_showing` for proper hidden source handling
- Qt-based UI with `QComboBox` for source selection
- Automatic source enumeration from both global sources and scene items
- Proper memory management and resource cleanup

### Documentation
- Comprehensive README.md with installation and usage instructions
- Chinese documentation (README_CN.md) for Chinese users
- Contributing guidelines (CONTRIBUTING.md) for developers
- MIT license for open source distribution
- Acknowledgments to OBS Studio and OBS Plugin Template projects

## [1.0.0] - 2024-12-XX

### Added
- Initial public release
- Core functionality for stream monitoring and source preview
- Support for hidden source dynamic content rendering
- Cross-platform compatibility
- Complete documentation and open source licensing

---

## Release Notes

### Version 1.0.0

This is the initial release of the OBS Stream Monitor Plugin, providing essential stream monitoring capabilities with advanced source preview functionality.

**Key Features:**
- Real-time stream monitoring
- Source selection and preview
- Hidden source dynamic content rendering
- Memory-efficient implementation
- Cross-platform support

**Supported Platforms:**
- Windows 10/11 with OBS Studio 30.0+
- macOS 12+ with OBS Studio 30.0+
- Linux (Ubuntu 20.04+) with OBS Studio 30.0+

**Installation:**
Download the appropriate package for your platform from the releases page and follow the installation instructions in the README.

**Known Issues:**
- None reported in initial release

**Acknowledgments:**
Special thanks to the OBS Studio development team and the OBS Plugin Template project for providing the foundation for this plugin.