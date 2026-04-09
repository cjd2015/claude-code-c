#!/usr/bin/env python3

from __future__ import annotations

import argparse
import json
import os
import sys
import urllib.request
from pathlib import Path


def emit(kind: str, text: str) -> None:
    encoded = text.encode("utf-8").hex()
    sys.stdout.write(f"{kind}\t{encoded}\n")
    sys.stdout.flush()


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--messages-file", required=True)
    parser.add_argument("--provider", default="default")
    parser.add_argument("--model", default="")
    parser.add_argument("--config", default="")
    return parser.parse_args()


def load_messages(path: str) -> list[dict[str, str]]:
    messages: list[dict[str, str]] = []
    for raw_line in Path(path).read_text(encoding="utf-8").splitlines():
        if not raw_line.strip():
            continue
        role, encoded = raw_line.split("\t", 1)
        messages.append(
            {"role": role, "content": bytes.fromhex(encoded).decode("utf-8")}
        )
    return messages


def load_provider_config(args: argparse.Namespace) -> dict:
    config: dict = {}

    if args.config:
      config = json.loads(Path(args.config).read_text(encoding="utf-8"))
    elif Path("providers.json").exists():
      config = json.loads(Path("providers.json").read_text(encoding="utf-8"))

    providers = config.get("providers", {})
    provider_name = args.provider or config.get("default_provider", "default")
    if provider_name == "default":
        provider_name = config.get("default_provider", provider_name)

    if provider_name in providers:
        provider = dict(providers[provider_name])
    else:
        provider = {
            "type": os.getenv("CCODE_PROVIDER_TYPE", ""),
            "base_url": os.getenv("CCODE_BASE_URL", ""),
            "api_key": os.getenv("CCODE_API_KEY", ""),
            "api_key_env": os.getenv("CCODE_API_KEY_ENV", ""),
            "model": os.getenv("CCODE_MODEL", ""),
        }

    provider.setdefault("name", provider_name)

    if not provider.get("type"):
        if os.getenv("ANTHROPIC_API_KEY"):
            provider["type"] = "anthropic"
            provider.setdefault("model", "claude-sonnet-4-20250514")
            provider.setdefault("api_key_env", "ANTHROPIC_API_KEY")
        else:
            provider["type"] = "openai_compatible"
            provider.setdefault("model", os.getenv("OPENAI_MODEL", "gpt-4o-mini"))
            provider.setdefault("base_url", os.getenv("OPENAI_BASE_URL", "https://api.openai.com/v1"))
            provider.setdefault("api_key_env", "OPENAI_API_KEY")

    if args.model:
        provider["model"] = args.model

    api_key = provider.get("api_key", "")
    if not api_key and provider.get("api_key_env"):
        api_key = os.getenv(provider["api_key_env"], "")
    provider["resolved_api_key"] = api_key
    return provider


def split_system_messages(messages: list[dict[str, str]]) -> tuple[str, list[dict[str, str]]]:
    system_parts = [m["content"] for m in messages if m["role"] == "system"]
    non_system = [m for m in messages if m["role"] != "system"]
    return "\n\n".join(system_parts), non_system


def mock_stream(provider: dict, messages: list[dict[str, str]]) -> int:
    latest_user = next((m["content"] for m in reversed(messages) if m["role"] == "user"), "")
    latest_tool = next(
        (
            m["content"]
            for m in reversed(messages)
            if m["role"] == "system" and m["content"].startswith("[tool-result] ")
        ),
        "",
    )

    lowered = latest_user.lower()

    def extract_result_line(tool_text: str, index: int) -> str:
        prefix = f"[{index}] "
        for line in tool_text.splitlines():
            if line.startswith(prefix):
                return line[len(prefix) :].strip()
        return ""

    def extract_glob_reference(tool_text: str, index: int) -> str:
        return extract_result_line(tool_text, index)

    def extract_grep_reference(tool_text: str, index: int) -> str:
        line = extract_result_line(tool_text, index)
        if not line:
            return ""
        parts = line.split(":", 2)
        if len(parts) >= 3 and parts[1].isdigit():
            return parts[0]
        return line

    def extract_tool_name(tool_text: str) -> str:
        first_line = tool_text.splitlines()[0] if tool_text else ""
        marker = "name="
        if marker in first_line:
            value = first_line.split(marker, 1)[1]
            return value.split(" ", 1)[0]
        return ""

    if latest_tool:
        latest_tool_name = extract_tool_name(latest_tool)

        if (
            latest_tool_name == "glob"
            and "read the first" in lowered
        ):
            first_file = extract_glob_reference(latest_tool, 1)
            if first_file:
                text = f"[[TOOL:file-read|{first_file}]]"
            else:
                text = "Mock provider could not locate the first glob result."
        elif (
            latest_tool_name == "grep"
            and ("read the first" in lowered or "open the first" in lowered)
        ):
            first_file = extract_grep_reference(latest_tool, 1)
            if first_file:
                text = f"[[TOOL:file-read|{first_file}]]"
            else:
                text = "Mock provider could not resolve the first grep result."
        else:
            lines = latest_tool.splitlines()
            heading = lines[0] if lines else latest_tool
            preview = lines[1] if len(lines) > 1 else ""
            text = (
                "Mock provider final answer.\n"
                "I used the latest tool result as context.\n"
                f"{heading}\n"
                f"{preview[:220]}"
            )
    elif "use a tool" in lowered and "readme" in lowered:
        text = "[[TOOL:file-read|README.md]]"
    elif "use tools" in lowered and ".c" in lowered and "read the first" in lowered:
        text = "[[TOOL:glob|*.c]]"
    elif "use a tool" in lowered and ".c" in lowered and "find" in lowered:
        text = "[[TOOL:glob|*.c]]"
    elif "use a tool" in lowered and "search code" in lowered:
        query = latest_user.split("search code", 1)[-1].strip() or "TODO"
        text = f"[[TOOL:grep|{query}]]"
    else:
        text = (
            "Mock provider answer.\n"
            f"You asked: {latest_user}\n"
            "This confirms the external provider streaming path is working."
        )

    midpoint = max(1, len(text) // 2)
    for chunk in (text[:midpoint], text[midpoint:]):
        if chunk:
            emit("TEXT", chunk)
    emit("DONE", text)
    return 0


def anthropic_stream(provider: dict, messages: list[dict[str, str]]) -> int:
    system_prompt, non_system = split_system_messages(messages)
    body = {
        "model": provider["model"],
        "max_tokens": 1024,
        "stream": True,
        "messages": [
            {"role": m["role"], "content": m["content"]}
            for m in non_system
            if m["role"] in {"user", "assistant"}
        ],
    }
    if system_prompt:
        body["system"] = system_prompt

    request = urllib.request.Request(
        url="https://api.anthropic.com/v1/messages",
        data=json.dumps(body).encode("utf-8"),
        headers={
            "content-type": "application/json",
            "anthropic-version": "2023-06-01",
            "x-api-key": provider["resolved_api_key"],
        },
        method="POST",
    )

    final_text: list[str] = []
    try:
        with urllib.request.urlopen(request, timeout=120) as response:
            for raw_line in response:
                line = raw_line.decode("utf-8", errors="ignore").strip()
                if not line.startswith("data: "):
                    continue
                payload = line[6:]
                if payload == "[DONE]":
                    continue
                event = json.loads(payload)
                if event.get("type") == "content_block_delta":
                    delta = event.get("delta", {})
                    if delta.get("type") == "text_delta":
                        text = delta.get("text", "")
                        if text:
                            final_text.append(text)
                            emit("TEXT", text)
        emit("DONE", "".join(final_text))
        return 0
    except Exception as exc:  # noqa: BLE001
        emit("ERROR", str(exc))
        return 1


def openai_stream(provider: dict, messages: list[dict[str, str]]) -> int:
    base_url = provider.get("base_url", "").rstrip("/")
    if not base_url:
        base_url = "https://api.openai.com/v1"

    body = {
        "model": provider["model"],
        "stream": True,
        "messages": [
            {"role": m["role"], "content": m["content"]}
            for m in messages
            if m["role"] in {"system", "user", "assistant"}
        ],
    }

    request = urllib.request.Request(
        url=f"{base_url}/chat/completions",
        data=json.dumps(body).encode("utf-8"),
        headers={
            "content-type": "application/json",
            "authorization": f"Bearer {provider['resolved_api_key']}",
        },
        method="POST",
    )

    final_text: list[str] = []
    try:
        with urllib.request.urlopen(request, timeout=120) as response:
            for raw_line in response:
                line = raw_line.decode("utf-8", errors="ignore").strip()
                if not line.startswith("data: "):
                    continue
                payload = line[6:]
                if payload == "[DONE]":
                    continue
                event = json.loads(payload)
                choices = event.get("choices", [])
                if not choices:
                    continue
                delta = choices[0].get("delta", {})
                text = delta.get("content", "")
                if text:
                    final_text.append(text)
                    emit("TEXT", text)
        emit("DONE", "".join(final_text))
        return 0
    except Exception as exc:  # noqa: BLE001
        emit("ERROR", str(exc))
        return 1


def main() -> int:
    args = parse_args()
    provider = load_provider_config(args)
    messages = load_messages(args.messages_file)
    provider_type = provider.get("type", "")

    if provider_type == "mock":
        return mock_stream(provider, messages)

    if not provider.get("resolved_api_key"):
        emit("ERROR", f"provider '{provider.get('name', 'default')}' has no API key configured")
        return 1

    if not provider.get("model"):
        emit("ERROR", f"provider '{provider.get('name', 'default')}' has no model configured")
        return 1

    if provider_type == "anthropic":
        return anthropic_stream(provider, messages)
    if provider_type == "openai_compatible":
        return openai_stream(provider, messages)

    emit("ERROR", f"unsupported provider type: {provider_type}")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
