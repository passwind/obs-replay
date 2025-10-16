# Contributing to OBS Stream Monitor Plugin

Thank you for your interest in contributing to the OBS Stream Monitor Plugin! We welcome contributions from the community and are grateful for any help you can provide.

## Table of Contents

- [Code of Conduct](#code-of-conduct)
- [Getting Started](#getting-started)
- [Development Setup](#development-setup)
- [Making Changes](#making-changes)
- [Submitting Changes](#submitting-changes)
- [Coding Standards](#coding-standards)
- [Testing](#testing)
- [Documentation](#documentation)

## Code of Conduct

This project adheres to a code of conduct that we expect all contributors to follow. Please be respectful and constructive in all interactions.

## Getting Started

### Prerequisites

- Basic knowledge of C++ and Qt framework
- Familiarity with OBS Studio plugin development
- Understanding of CMake build system

### Development Environment

- **Windows**: Visual Studio 2022 with C++ development tools
- **macOS**: Xcode 16.0+ with command line tools
- **Linux**: GCC 9+ or Clang 10+ with development packages
- **All platforms**: CMake 3.30.5+, Git

## Development Setup

1. **Fork the repository** on GitHub
2. **Clone your fork** locally:
   ```bash
   git clone https://github.com/YOUR_USERNAME/obs-replay.git
   cd obs-replay
   ```

3. **Set up the upstream remote**:
   ```bash
   git remote add upstream https://github.com/passwind/obs-replay.git
   ```

4. **Install OBS Studio** (development version recommended)

5. **Configure the build**:
   ```bash
   cmake --preset macos  # or windows/linux
   ```

6. **Build the project**:
   ```bash
   cmake --build --preset macos --config Debug
   ```

## Making Changes

### Branch Strategy

- Create a new branch for each feature or bug fix
- Use descriptive branch names (e.g., `feature/source-filtering`, `fix/memory-leak`)
- Keep branches focused on a single issue

```bash
git checkout -b feature/your-feature-name
```

### Development Workflow

1. **Keep your fork updated**:
   ```bash
   git fetch upstream
   git checkout main
   git merge upstream/main
   ```

2. **Create a feature branch**:
   ```bash
   git checkout -b feature/your-feature
   ```

3. **Make your changes** following the coding standards

4. **Test your changes** thoroughly

5. **Commit your changes**:
   ```bash
   git add .
   git commit -m "feat: add descriptive commit message"
   ```

## Submitting Changes

### Pull Request Process

1. **Push your branch** to your fork:
   ```bash
   git push origin feature/your-feature
   ```

2. **Create a Pull Request** on GitHub with:
   - Clear title and description
   - Reference to related issues
   - Screenshots/videos for UI changes
   - Test results

3. **Respond to feedback** and make necessary changes

4. **Ensure CI passes** before requesting final review

### Commit Message Format

Use conventional commit format:

```
type(scope): description

[optional body]

[optional footer]
```

Types:
- `feat`: New feature
- `fix`: Bug fix
- `docs`: Documentation changes
- `style`: Code style changes
- `refactor`: Code refactoring
- `test`: Adding tests
- `chore`: Maintenance tasks

Examples:
```
feat(ui): add source selection dropdown
fix(memory): resolve memory leak in video widget
docs(readme): update installation instructions
```

## Coding Standards

### C++ Guidelines

- Follow modern C++ practices (C++17+)
- Use RAII for resource management
- Prefer smart pointers over raw pointers
- Use const correctness
- Follow OBS Studio coding conventions

### Code Style

- Use 4 spaces for indentation (no tabs)
- Maximum line length: 100 characters
- Use descriptive variable and function names
- Add comments for complex logic

### File Organization

```cpp
// Header files (.hpp)
#pragma once

#include <system_headers>
#include <obs_headers>
#include <qt_headers>
#include "local_headers.hpp"

class ClassName {
private:
    // Private members first
    
public:
    // Public interface
    
private slots:
    // Qt slots
};
```

### Memory Management

- Always pair `obs_source_inc_showing()` with `obs_source_dec_showing()`
- Use Qt's parent-child relationship for automatic cleanup
- Check for null pointers before use
- Release OBS resources in destructors

## Testing

### Manual Testing

1. **Build and install** the plugin
2. **Test basic functionality**:
   - Plugin loads without errors
   - UI elements work correctly
   - Source selection functions properly
3. **Test edge cases**:
   - Empty source lists
   - Hidden sources
   - Dynamic content updates
4. **Performance testing**:
   - Memory usage
   - CPU impact
   - Multiple source switching

### Automated Testing

- Add unit tests for new functionality
- Ensure existing tests pass
- Test on multiple platforms when possible

## Documentation

### Code Documentation

- Document public APIs with clear comments
- Explain complex algorithms
- Update header comments when changing interfaces

### User Documentation

- Update README.md for new features
- Add usage examples
- Include screenshots for UI changes
- Update troubleshooting section

### Changelog

- Add entries to CHANGELOG.md
- Follow semantic versioning
- Include migration notes for breaking changes

## Issue Reporting

### Bug Reports

Include:
- OBS Studio version
- Plugin version
- Operating system
- Steps to reproduce
- Expected vs actual behavior
- Log files (if applicable)

### Feature Requests

Include:
- Clear description of the feature
- Use cases and benefits
- Possible implementation approach
- Mockups or examples (if applicable)

## Getting Help

- **GitHub Discussions**: For questions and general discussion
- **GitHub Issues**: For bug reports and feature requests
- **Code Review**: Ask for feedback on complex changes

## Recognition

Contributors will be acknowledged in:
- CHANGELOG.md for significant contributions
- README.md contributors section
- Git commit history

Thank you for contributing to the OBS Stream Monitor Plugin!