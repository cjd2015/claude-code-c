cmake_minimum_required(VERSION 3.20)

project(claude_code_c VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(Python3 COMPONENTS Interpreter REQUIRED)

add_custom_target(generate_port_artifacts ALL
  COMMAND ${Python3_EXECUTABLE} tools/generate_port_manifest.py
  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  VERBATIM
)

add_executable(claude-code-c
  src/app.c
  src/core/port_status.c
  src/core/provider.c
  src/core/session_store.c
  mirror/src/main.c
  mirror/src/bootstrap/state.c
  mirror/src/cost-tracker.c
  mirror/src/commands.c
  mirror/src/QueryEngine.c
  mirror/src/context.c
  mirror/src/state/AppStateStore.c
  mirror/src/state/onChangeAppState.c
  mirror/src/state/store.c
  mirror/src/state/selectors.c
  mirror/src/tools.c
  mirror/src/hooks/useApiKeyVerification.c
  mirror/src/query.c
  mirror/src/Tool.c
  mirror/src/bridge/bridgeEnabled.c
  mirror/src/bridge/pollConfig.c
  mirror/src/bridge/jwtUtils.c
  mirror/src/bridge/sessionRunner.c
  mirror/src/utils/envUtils.c
  mirror/src/utils/error.c
  mirror/src/utils/string.c
  mirror/src/tui.c
  mirror/src/todo.c
  mirror/src/llm.c
  mirror/src/tool_system.c
  mirror/src/stream.c
  mirror/src/transcript.c
  mirror/src/config.c
  mirror/src/hooks/useSettings.c
  mirror/src/hooks/useClipboardImageHint.c
  mirror/src/hooks/useExitOnCtrlCD.c
  mirror/src/hooks/useElapsedTime.c
  mirror/src/services/lsp/lsp_jsonrpc.c
  mirror/src/services/lsp/lsp_client.c
  mirror/src/services/lsp/lsp_manager.c
  mirror/src/services/mcp/mcp_config.c
  mirror/src/services/mcp/mcp_client.c
  mirror/src/services/mcp/mcp_utils.c
  mirror/src/services/mcp/mcp_service.c
  src/commands/builtin_commands.c
  src/tools/builtin_tools.c
  src/codegen/codegen_simple.c
  lib/cJSON.c
)

add_dependencies(claude-code-c generate_port_artifacts)

target_include_directories(claude-code-c PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/generated
  ${CMAKE_CURRENT_SOURCE_DIR}/mirror/include
  ${CMAKE_CURRENT_SOURCE_DIR}/mirror/include/ccode/state
  ${CMAKE_CURRENT_SOURCE_DIR}/mirror/src/hooks
  ${CMAKE_CURRENT_SOURCE_DIR}/mirror/src/services/mcp
  ${CMAKE_CURRENT_SOURCE_DIR}/mirror/src/services/lsp
  ${CMAKE_CURRENT_SOURCE_DIR}/mirror/src/services/notifier
  ${CMAKE_CURRENT_SOURCE_DIR}/mirror/src/utils
  ${CMAKE_CURRENT_SOURCE_DIR}/mirror/src/state
  ${CMAKE_CURRENT_SOURCE_DIR}/lib
)

if(MSVC)
  target_compile_options(claude-code-c PRIVATE /W4)
  target_compile_definitions(claude-code-c PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_link_options(claude-code-c PRIVATE /DELAYLOAD:winhttp.dll)
else()
  target_compile_options(claude-code-c PRIVATE -Wall -Wextra -Wpedantic)
endif()
