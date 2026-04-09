# claude-code-c

A C language port of [claude-code](https://github.com/anthropics/claude-code), implementing a CLI tool for AI assistance with multi-provider support.

## Build

```powershell
.\build.ps1
```

Requires:
- CMake 3.20+
- MSVC compiler (Visual Studio Build Tools)
- Python 3 (for manifest generation)

## Quick Start

```powershell
# Anthropic Claude
$env:ANTHROPIC_API_KEY = "sk-ant-..."
.\build\Debug\claude-code-c.exe repl

# DeepSeek
$env:CCODE_BASE_URL = "https://api.deepseek.com/v1"
$env:CCODE_API_KEY = "your-deepseek-key"
$env:CCODE_MODEL = "deepseek-chat"
.\build\Debug\claude-code-c.exe repl
```

## Multi-Provider Support

### Environment Variables

| Variable | Description |
|----------|-------------|
| `CCODE_BASE_URL` | API endpoint URL |
| `CCODE_API_KEY` | API key |
| `CCODE_MODEL` | Model name |
| `CCODE_PROVIDER_TYPE` | Provider type (openai_compatible, anthropic) |

### Supported Providers

| Provider | URL | Model |
|----------|-----|-------|
| Anthropic | `api.anthropic.com` | claude-sonnet-4 |
| DeepSeek | `api.deepseek.com/v1` | deepseek-chat |
| OpenAI | `api.openai.com/v1` | gpt-4o-mini |
| Qwen | `dashscope.aliyuncs.com` | qwen-plus |
| Moonshot | `api.moonshot.cn/v1` | moonshot-v1-8k |

## Usage

```bash
# Interactive REPL
.\build\Debug\claude-code-c.exe repl

# Single prompt
.\build\Debug\claude-code-c.exe prompt "Hello"

# Tool commands
.\build\Debug\claude-code-c.exe invoke-tool bash "echo hello"
.\build\Debug\claude-code-c.exe invoke-tool file-read README.md
.\build\Debug\claude-code-c.exe invoke-tool glob "*.c"

# Commands
/help           - Show help
/tools          - List tools
/commands       - List commands
/status         - Show status
/quit           - Exit
```

## Features

- **55 Tools**: Read, write, edit, search, execute commands
- **Interactive TUI**: Terminal UI with command history
- **Multi-Provider**: Support for Anthropic, DeepSeek, OpenAI, Qwen, Moonshot
- **Session Management**: Persistent conversation history
- **MCP Support**: Model Context Protocol client framework
- **Permission System**: Interactive permission prompts
- **Signal Handling**: Clean Ctrl+C handling

## Architecture

```
src/                  - Main application
  app.c               - Entry point, REPL loop
  commands/          - Built-in commands
  tools/              - Built-in tools
  core/               - Core utilities
mirror/               - Ported TypeScript modules
  src/llm.c           - LLM client (multi-provider)
  src/tui.c           - Terminal UI
  src/stream.c        - SSE streaming
  src/transcript.c    - Session recording
  src/mcp.c           - MCP protocol
  src/config.c        - Configuration
  src/services/       - LSP, MCP, compact services
  src/utils/          - File, path, git utilities
lib/                  - Third-party libraries (cJSON)
```

## Configuration Files

- `providers.json` - Provider configuration
- `settings.json` - User preferences (in %APPDATA%)
- `permissions.json` - Tool permissions

## Status

- 1902 mapped source files
- 114 registered commands
- 55 registered tools
- 11 core modules
- Multi-provider LLM support
- Code generation engine prototype
- Docker and CI/CD ready

## Version

v1.0 - Initial release with multi-provider support

## Repository

https://github.com/cjd2015/claude-code-c
