#!/usr/bin/env python3

from __future__ import annotations

import json
import re
from collections import Counter
from pathlib import Path


SOURCE_FILE_EXTENSIONS = {".ts", ".tsx", ".js"}
GENERATED_STUB_MARKER = "ccode-generated-stub"
CORE_MODULES = (
    ("main", "main.tsx"),
    ("commands", "commands.ts"),
    ("tools", "tools.ts"),
    ("query-engine", "QueryEngine.ts"),
    ("tool-contract", "Tool.ts"),
    ("context", "context.ts"),
    ("query", "query.ts"),
    ("cost-tracker", "cost-tracker.ts"),
    ("bootstrap-state", "bootstrap/state.ts"),
    ("app-state-store", "state/AppStateStore.ts"),
    ("app-state-reducer", "state/onChangeAppState.ts"),
)


def camel_to_kebab(name: str) -> str:
    text = name
    if text.endswith("Tool"):
        text = text[:-4]
    if text == "PowerShell":
        return "powershell"
    text = re.sub(r"([a-z0-9])([A-Z])", r"\1-\2", text)
    text = re.sub(r"([A-Z]+)([A-Z][a-z])", r"\1-\2", text)
    return text.replace("_", "-").lower()


def sanitize_identifier(text: str) -> str:
    return re.sub(r"[^A-Za-z0-9]+", "_", text).strip("_").lower()


def classify_module(relative_path: Path) -> str:
    if len(relative_path.parts) == 1:
        if relative_path.suffix == ".tsx":
            return "ui"
        return "core"
    head = relative_path.parts[0] if relative_path.parts else "root"
    if relative_path.suffix == ".tsx" or head in {"components", "screens", "ink"}:
        return "ui"
    if head == "commands":
        return "command"
    if head == "tools":
        return "tool"
    if head == "services":
        return "service"
    if head in {"constants", "utils", "types", "state", "schemas"}:
        return "support"
    return head


def c_mapping(relative_path: Path) -> tuple[str, str]:
    stem = relative_path.with_suffix("")
    mapped_source = (Path("mirror/src") / stem).with_suffix(".c").as_posix()
    mapped_header = (Path("mirror/include/ccode") / stem).with_suffix(".h").as_posix()
    return mapped_source, mapped_header


def header_guard_for(mapped_header: str) -> str:
    return f"CCODE_{sanitize_identifier(mapped_header).upper()}_H"


def stub_symbol_for(relative_path: Path) -> str:
    return f"ccode_stub_{sanitize_identifier(relative_path.with_suffix('').as_posix())}"


def is_generated_stub_file(path: Path) -> bool:
    text = ""
    if not path.exists():
        return False
    text = path.read_text(encoding="utf-8", errors="ignore")
    if GENERATED_STUB_MARKER in text:
        return True
    if "Generated stub for" in text and "ccode_stub_" in text:
        return True
    if "void ccode_stub_" in text:
        return True
    return False


def core_module_status(project_root: Path, mapped_source: str, mapped_header: str) -> str:
    source_path = project_root / mapped_source
    header_path = project_root / mapped_header

    if source_path.exists() and not is_generated_stub_file(source_path):
        return "manual-port"
    if header_path.exists() and not is_generated_stub_file(header_path):
        return "manual-port"
    return "generated-stub"


def collect_source_files(source_root: Path) -> list[Path]:
    files = []
    for path in source_root.rglob("*"):
        if path.is_file() and path.suffix in SOURCE_FILE_EXTENSIONS:
            files.append(path.relative_to(source_root))
    return sorted(files)


def extract_commands(source_root: Path) -> list[tuple[str, str]]:
    commands_ts = source_root / "commands.ts"
    text = commands_ts.read_text(encoding="utf-8", errors="ignore")
    command_map: dict[str, str] = {}

    for match in re.finditer(r"""['"]\./commands/([^'"]+)\.js['"]""", text):
        module_path = match.group(1)
        module_name = module_path.split("/index")[0].split("/")[-1]
        command_map[module_name] = f"src/commands/{module_path}.js"

    command_map.setdefault("insights", "src/commands/insights.js")
    command_map.setdefault("help", "builtin")
    command_map.setdefault("commands", "builtin")
    command_map.setdefault("tools", "builtin")
    command_map.setdefault("doctor", "builtin")
    command_map.setdefault("status", "builtin")
    command_map.setdefault("module", "builtin")
    command_map.setdefault("prompt", "builtin")
    command_map.setdefault("invoke-tool", "builtin")
    command_map.setdefault("version", "builtin")

    return sorted(command_map.items())


def extract_tools(source_root: Path) -> list[tuple[str, str]]:
    tools_ts = source_root / "tools.ts"
    text = tools_ts.read_text(encoding="utf-8", errors="ignore")
    tool_map: dict[str, str] = {}

    for match in re.finditer(r"""['"]\./tools/([^'"]+)\.js['"]""", text):
        module_path = match.group(1)
        stem = Path(module_path).stem
        if stem == "index":
            stem = Path(module_path).parent.name
        if not stem.endswith("Tool"):
            continue
        tool_map[camel_to_kebab(stem)] = f"src/tools/{module_path}.js"

    return sorted(tool_map.items())


def build_module_manifest(source_root: Path, files: list[Path]) -> dict:
    records = []
    for relative_path in files:
        mapped_source, mapped_header = c_mapping(relative_path)
        records.append(
            {
                "source": f"src/{relative_path.as_posix()}",
                "kind": relative_path.suffix.lstrip("."),
                "category": classify_module(relative_path),
                "mapped_source": mapped_source,
                "mapped_header": mapped_header,
                "status": "todo",
            }
        )
    return {"source_root": source_root.as_posix(), "modules": records}


def build_core_module_records(project_root: Path, source_root: Path) -> list[dict[str, str]]:
    records = []
    for key, relative in CORE_MODULES:
        relative_path = Path(relative)
        source_path = source_root / relative_path
        if not source_path.exists():
            raise SystemExit(f"core module not found: {source_path}")
        mapped_source, mapped_header = c_mapping(relative_path)
        records.append(
            {
                "key": key,
                "source": f"src/{relative_path.as_posix()}",
                "mapped_source": mapped_source,
                "mapped_header": mapped_header,
                "category": classify_module(relative_path),
                "status": core_module_status(project_root, mapped_source, mapped_header),
                "stub_symbol": stub_symbol_for(relative_path),
            }
        )
    return records


def write_registry_include(path: Path, macro_name: str, entries: list[tuple[str, str]]) -> None:
    lines = ["/* generated by tools/generate_port_manifest.py */"]
    for name, source_module in entries:
        lines.append(f'{macro_name}("{name}", "{source_module}")')
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def write_core_module_registry(path: Path, records: list[dict[str, str]]) -> None:
    lines = ["/* generated by tools/generate_port_manifest.py */"]
    for record in records:
        lines.append(
            'CCODE_CORE_MODULE_ENTRY('
            f'"{record["key"]}", '
            f'"{record["source"]}", '
            f'"{record["mapped_source"]}", '
            f'"{record["mapped_header"]}", '
            f'"{record["category"]}", '
            f'"{record["status"]}", '
            f'"{record["stub_symbol"]}"'
            ')'
        )
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def write_manifest_stats(
    path: Path,
    file_count: int,
    extension_counter: Counter,
    command_count: int,
    tool_count: int,
    core_module_count: int,
    manifest_path: str,
    summary_path: str,
) -> None:
    content = f"""#ifndef CCODE_GENERATED_MANIFEST_STATS_H
#define CCODE_GENERATED_MANIFEST_STATS_H

#define CCODE_PORT_SOURCE_FILE_COUNT {file_count}
#define CCODE_PORT_TS_FILE_COUNT {extension_counter.get('.ts', 0)}
#define CCODE_PORT_TSX_FILE_COUNT {extension_counter.get('.tsx', 0)}
#define CCODE_PORT_JS_FILE_COUNT {extension_counter.get('.js', 0)}
#define CCODE_PORT_COMMAND_COUNT {command_count}
#define CCODE_PORT_TOOL_COUNT {tool_count}
#define CCODE_PORT_CORE_MODULE_COUNT {core_module_count}
#define CCODE_PORT_MANIFEST_PATH "{manifest_path}"
#define CCODE_PORT_SUMMARY_PATH "{summary_path}"

#endif
"""
    path.write_text(content, encoding="utf-8")


def write_summary(
    path: Path,
    source_root: Path,
    files: list[Path],
    extension_counter: Counter,
    top_level_counter: Counter,
    commands: list[tuple[str, str]],
    tools: list[tuple[str, str]],
    core_modules: list[dict[str, str]],
) -> None:
    lines = [
        "# Claude Code C Port Summary",
        "",
        f"- source_root: {source_root.as_posix()}",
        f"- mapped_source_files: {len(files)}",
        f"- generated_commands: {len(commands)}",
        f"- generated_tools: {len(tools)}",
        f"- core_modules: {len(core_modules)}",
        "",
        "## By Extension",
        "",
    ]

    for extension, count in sorted(extension_counter.items()):
        lines.append(f"- {extension}: {count}")

    lines.extend(["", "## By Top-Level Directory", ""])
    for directory, count in top_level_counter.most_common():
        lines.append(f"- {directory}: {count}")

    lines.extend(["", "## Core Modules", ""])
    for record in core_modules:
        lines.append(
            f'- {record["key"]}: {record["source"]} -> {record["mapped_source"]}'
        )

    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def write_core_stubs(project_root: Path, records: list[dict[str, str]]) -> None:
    mirror_root = project_root / "mirror"
    readme_lines = [
        "# Mirror",
        "",
        "This directory is generated by `tools/generate_port_manifest.py`.",
        "It contains compile-safe placeholder C/H files for the highest-value",
        "Claude Code modules selected for early manual porting.",
        "",
        "## Core Stub Modules",
        "",
    ]

    for record in records:
        mapped_header = record["mapped_header"]
        mapped_source = record["mapped_source"]
        source_module = record["source"]
        stub_symbol = record["stub_symbol"]
        header_path = project_root / mapped_header
        source_path = project_root / mapped_source
        header_include = Path(mapped_header).relative_to("mirror/include").as_posix()
        header_guard = header_guard_for(mapped_header)

        header_path.parent.mkdir(parents=True, exist_ok=True)
        source_path.parent.mkdir(parents=True, exist_ok=True)

        header_text = f"""#ifndef {header_guard}
#define {header_guard}

/*
 * {GENERATED_STUB_MARKER}
 * Generated stub for {source_module}
 * Category: {record["category"]}
 * Status: {record["status"]}
 */

void {stub_symbol}(void);

#endif
"""
        source_text = f"""#include "{header_include}"

/* {GENERATED_STUB_MARKER} */

void {stub_symbol}(void) {{
}}
"""

        if not header_path.exists() or is_generated_stub_file(header_path):
          header_path.write_text(header_text, encoding="utf-8")
        if not source_path.exists() or is_generated_stub_file(source_path):
          source_path.write_text(source_text, encoding="utf-8")
        readme_lines.append(
            f'- `{record["key"]}`: `{source_module}` -> `{mapped_source}`'
        )

    mirror_root.mkdir(parents=True, exist_ok=True)
    (mirror_root / "README.md").write_text("\n".join(readme_lines) + "\n", encoding="utf-8")


def main() -> int:
    project_root = Path(__file__).resolve().parents[1]
    source_root = project_root.parent / "claude-code-main" / "src"
    output_root = project_root / "generated"
    header_root = project_root / "include" / "ccode" / "generated"

    if not source_root.exists():
        raise SystemExit(f"source root not found: {source_root}")

    output_root.mkdir(parents=True, exist_ok=True)
    header_root.mkdir(parents=True, exist_ok=True)

    files = collect_source_files(source_root)
    commands = extract_commands(source_root)
    tools = extract_tools(source_root)
    core_modules = build_core_module_records(project_root, source_root)

    extension_counter = Counter(path.suffix for path in files)
    top_level_counter = Counter(path.parts[0] if path.parts else "root" for path in files)

    manifest = build_module_manifest(source_root, files)
    manifest["commands"] = [
        {"name": name, "source_module": source_module} for name, source_module in commands
    ]
    manifest["tools"] = [
        {"name": name, "source_module": source_module} for name, source_module in tools
    ]
    manifest["core_modules"] = core_modules

    manifest_path = output_root / "port_manifest.json"
    summary_path = output_root / "port_summary.md"
    command_registry_path = output_root / "command_registry.inc"
    tool_registry_path = output_root / "tool_registry.inc"
    core_module_registry_path = output_root / "core_module_registry.inc"
    manifest_header_path = header_root / "manifest_stats.h"

    manifest_path.write_text(
        json.dumps(manifest, indent=2, ensure_ascii=True) + "\n",
        encoding="utf-8",
    )
    write_summary(
        summary_path,
        source_root,
        files,
        extension_counter,
        top_level_counter,
        commands,
        tools,
        core_modules,
    )
    write_registry_include(command_registry_path, "CCODE_COMMAND_ENTRY", commands)
    write_registry_include(tool_registry_path, "CCODE_TOOL_ENTRY", tools)
    write_core_module_registry(core_module_registry_path, core_modules)
    write_manifest_stats(
        manifest_header_path,
        len(files),
        extension_counter,
        len(commands),
        len(tools),
        len(core_modules),
        "generated/port_manifest.json",
        "generated/port_summary.md",
    )
    write_core_stubs(project_root, core_modules)

    print(f"generated manifest: {manifest_path}")
    print(f"generated summary : {summary_path}")
    print(f"generated commands: {command_registry_path}")
    print(f"generated tools   : {tool_registry_path}")
    print(f"generated core    : {core_module_registry_path}")
    print(f"generated header  : {manifest_header_path}")
    print(f"generated mirror  : {project_root / 'mirror' / 'README.md'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
