#!/usr/bin/env python3
"""Cross-platform binary-pipe LSP round-trip check for shorthand_lsp."""

import argparse
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path


def encode_message(payload: dict) -> bytes:
    body = json.dumps(payload, separators=(",", ":")).encode("utf-8")
    header = f"Content-Length: {len(body)}\r\n\r\n".encode("ascii")
    return header + body


def read_framed_message(stream) -> dict:
    headers = {}
    while True:
        raw_line = stream.readline()
        if not raw_line:
            raise RuntimeError("EOF while reading LSP header")
        if raw_line.endswith(b"\r\r\n"):
            raise RuntimeError(
                f"corrupted CRLF header framing (text-mode translation detected): {raw_line!r}"
            )
        if not raw_line.endswith(b"\r\n"):
            raise RuntimeError(f"invalid LSP header terminator: {raw_line!r}")
        line = raw_line[:-2].decode("ascii")
        if line == "":
            break
        if ":" not in line:
            raise RuntimeError(f"malformed LSP header line: {line!r}")
        key, value = line.split(":", 1)
        headers[key.strip().lower()] = value.strip()

    if "content-length" not in headers:
        raise RuntimeError(f"missing Content-Length header: {headers!r}")
    length = int(headers["content-length"])
    body = stream.read(length)
    if len(body) != length:
        raise RuntimeError(
            f"truncated LSP body: expected {length} bytes, received {len(body)}"
        )
    return json.loads(body.decode("utf-8"))


def run_roundtrip(lsp_path: Path, compiler_path: Path) -> None:
    env = os.environ.copy()
    env["SHORTHAND_COMPILER"] = str(compiler_path)

    with tempfile.TemporaryDirectory(prefix="shorthand-lsp-roundtrip-") as tmp_dir:
        doc_uri = (Path(tmp_dir) / "sample.short").as_uri()

        proc = subprocess.Popen(
            [str(lsp_path)],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            env=env,
        )
        assert proc.stdin is not None and proc.stdout is not None and proc.stderr is not None

        try:
            proc.stdin.write(
                encode_message(
                    {
                        "jsonrpc": "2.0",
                        "id": 1,
                        "method": "initialize",
                        "params": {
                            "capabilities": {
                                "general": {"positionEncodings": ["utf-16"]}
                            }
                        },
                    }
                )
            )
            proc.stdin.flush()
            init_resp = read_framed_message(proc.stdout)
            if init_resp.get("id") != 1:
                raise RuntimeError(f"unexpected initialize response id: {init_resp!r}")
            server_name = init_resp.get("result", {}).get("serverInfo", {}).get("name")
            if server_name != "shorthand-lsp":
                raise RuntimeError(f"unexpected serverInfo: {init_resp!r}")

            proc.stdin.write(
                encode_message(
                    {"jsonrpc": "2.0", "method": "initialized", "params": {}}
                )
            )
            # Include CRLF inside the JSON payload to exercise binary-mode stdin.
            proc.stdin.write(
                encode_message(
                    {
                        "jsonrpc": "2.0",
                        "method": "textDocument/didOpen",
                        "params": {
                            "textDocument": {
                                "uri": doc_uri,
                                "languageId": "shorthand",
                                "version": 1,
                                "text": "int x;\r\n@\r\n",
                            }
                        },
                    }
                )
            )
            proc.stdin.flush()
            diag_msg = read_framed_message(proc.stdout)
            if diag_msg.get("method") != "textDocument/publishDiagnostics":
                raise RuntimeError(f"expected publishDiagnostics, got: {diag_msg!r}")
            diags = diag_msg.get("params", {}).get("diagnostics", [])
            if not any(d.get("source") == "shorthand-compiler" for d in diags):
                raise RuntimeError(
                    f"expected structured shorthand-compiler diagnostic, got: {diags!r}"
                )

            proc.stdin.write(
                encode_message(
                    {
                        "jsonrpc": "2.0",
                        "method": "textDocument/didChange",
                        "params": {
                            "textDocument": {"uri": doc_uri, "version": 2},
                            "contentChanges": [{"text": "int value;\r\n"}],
                        },
                    }
                )
            )
            proc.stdin.flush()
            clean_msg = read_framed_message(proc.stdout)
            if clean_msg.get("method") != "textDocument/publishDiagnostics":
                raise RuntimeError(f"expected publishDiagnostics, got: {clean_msg!r}")
            if clean_msg.get("params", {}).get("diagnostics") != []:
                raise RuntimeError(
                    f"expected empty diagnostics for valid code, got: {clean_msg!r}"
                )

            proc.stdin.write(
                encode_message(
                    {"jsonrpc": "2.0", "id": 2, "method": "shutdown", "params": None}
                )
            )
            proc.stdin.flush()
            shutdown_resp = read_framed_message(proc.stdout)
            if shutdown_resp.get("id") != 2 or shutdown_resp.get("result") is not None:
                raise RuntimeError(f"unexpected shutdown response: {shutdown_resp!r}")

            proc.stdin.write(
                encode_message({"jsonrpc": "2.0", "method": "exit", "params": None})
            )
            proc.stdin.flush()
            proc.stdin.close()

            rc = proc.wait(timeout=15)
            stderr_text = proc.stderr.read().decode("utf-8", errors="replace")
            if rc != 0:
                raise RuntimeError(
                    f"shorthand_lsp exited with {rc}; stderr:\n{stderr_text}"
                )
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait(timeout=5)


def run_missing_compiler_check(lsp_path: Path) -> None:
    with tempfile.TemporaryDirectory(prefix="shorthand-lsp-missing-") as tmp_dir:
        missing_compiler = Path(tmp_dir) / "definitely-missing-short-hand"
        doc_uri = (Path(tmp_dir) / "sample.short").as_uri()
        env = os.environ.copy()
        env["SHORTHAND_COMPILER"] = str(missing_compiler)

        proc = subprocess.Popen(
            [str(lsp_path)],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            env=env,
        )
        assert proc.stdin is not None and proc.stdout is not None and proc.stderr is not None

        try:
            proc.stdin.write(
                encode_message(
                    {"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}}
                )
            )
            proc.stdin.flush()
            read_framed_message(proc.stdout)

            proc.stdin.write(
                encode_message(
                    {
                        "jsonrpc": "2.0",
                        "method": "textDocument/didOpen",
                        "params": {
                            "textDocument": {
                                "uri": doc_uri,
                                "languageId": "shorthand",
                                "version": 1,
                                "text": "int value;\n",
                            }
                        },
                    }
                )
            )
            proc.stdin.flush()
            diag_msg = read_framed_message(proc.stdout)
            diags = diag_msg.get("params", {}).get("diagnostics", [])
            if not any(
                d.get("code") == "SHLSP900"
                and "compiler oracle unavailable" in d.get("message", "")
                for d in diags
            ):
                raise RuntimeError(
                    f"expected SHLSP900 compiler oracle unavailable diagnostic, got: {diags!r}"
                )

            proc.stdin.write(
                encode_message(
                    {"jsonrpc": "2.0", "id": 2, "method": "shutdown", "params": None}
                )
            )
            proc.stdin.flush()
            read_framed_message(proc.stdout)

            proc.stdin.write(
                encode_message({"jsonrpc": "2.0", "method": "exit", "params": None})
            )
            proc.stdin.flush()
            proc.stdin.close()

            rc = proc.wait(timeout=15)
            if rc != 0:
                raise RuntimeError(f"missing-compiler LSP session exited with {rc}")
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait(timeout=5)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lsp", required=True, help="Path to shorthand_lsp binary")
    parser.add_argument("--compiler", required=True, help="Path to short_hand binary")
    args = parser.parse_args()

    lsp_path = Path(args.lsp).resolve()
    compiler_path = Path(args.compiler).resolve()
    if not lsp_path.is_file():
        print(f"error: LSP binary not found: {lsp_path}", file=sys.stderr)
        return 1
    if not compiler_path.is_file():
        print(f"error: compiler binary not found: {compiler_path}", file=sys.stderr)
        return 1

    run_roundtrip(lsp_path, compiler_path)
    run_missing_compiler_check(lsp_path)
    print(f"PASS binary-safe LSP round-trip check lsp={lsp_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
