#!/usr/bin/env python3
"""Read-only verifier for Project Memory System 2.0 (stdlib only, zero external deps).

Usage:
    python .memory/tools/verify_memory.py [--fast] [--root <dir>] [--files <path> ...]
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

REQUIRED_FILES = [
    "AGENTS.md",
    ".agents/rules/memory-governance.md",
    ".memory/INDEX.md",
    ".memory/GOVERNANCE.md",
    ".memory/sources/source-register.md",
    ".memory/short/project-brief.md",
    ".memory/short/current-state.md",
    ".memory/short/active-work.md",
    ".memory/short/goals-roadmap.md",
    ".memory/short/decisions-active.md",
    ".memory/short/invariants.md",
    ".memory/short/constraints-risks.md",
    ".memory/short/open-questions.md",
    ".memory/short/validation-status.md",
    ".memory/long/INDEX.md",
    ".memory/templates/event.md",
    ".memory/templates/adr.md",
    ".memory/templates/task.md",
]

BUDGET_TARGETS = {
    ".memory/INDEX.md": (400, 800),
    ".memory/short/current-state.md": (500, 1000),
    ".memory/short/active-work.md": (300, 700),
}

LINK_RE = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")
SECRET_PATTERNS = [
    ("private_key_header", re.compile(r"-----BEGIN [A-Z0-9 ]*PRIVATE KEY-----")),
    ("github_token", re.compile(r"\b(?:ghp|gho|ghu|ghs|ghr)_[A-Za-z0-9]{20,}\b")),
    ("aws_access_key", re.compile(r"\bAKIA[0-9A-Z]{16}\b")),
    ("slack_token", re.compile(r"\bxox[baprs]-[A-Za-z0-9-]{10,}\b")),
    (
        "secret_assignment",
        re.compile(
            r"(?i)\b(?:api[_-]?key|secret[_-]?key|access[_-]?token|password|passwd|private[_-]?key)\s*[:=]\s*['\"]?[A-Za-z0-9/+=._-]{16,}['\"]?"
        ),
    ),
]


def est_tokens(text: str) -> int:
    return max(1, len(text.encode("utf-8")) // 4)


def strip_code_fences(text: str) -> list[tuple[int, str]]:
    """Return (line_no, line) excluding fenced code blocks."""
    out: list[tuple[int, str]] = []
    in_fence = False
    fence_char = ""
    for idx, line in enumerate(text.splitlines(), 1):
        stripped = line.lstrip()
        if stripped.startswith("```") or stripped.startswith("~~~"):
            ch = stripped[0]
            if not in_fence:
                in_fence = True
                fence_char = ch
            elif ch == fence_char:
                in_fence = False
            continue
        if not in_fence:
            out.append((idx, line))
    return out


def discover_changed_memory_files(root: Path) -> list[Path] | None:
    try:
        res = subprocess.run(
            ["git", "status", "--porcelain", "-uall"],
            cwd=str(root),
            capture_output=True,
            text=True,
            timeout=5,
        )
        if res.returncode != 0:
            return None
    except Exception:
        return None
    paths: list[Path] = []
    for line in res.stdout.splitlines():
        if len(line) < 4:
            continue
        rel = line[3:].strip().strip('"')
        if " -> " in rel:
            rel = rel.split(" -> ", 1)[1]
        p = root / rel
        if p.is_file() and (
            rel == "AGENTS.md"
            or rel.startswith(".agents/rules/")
            or rel.startswith(".memory/")
        ) and p.suffix.lower() == ".md":
            paths.append(p)
    return paths


def collect_md_files(root: Path) -> list[Path]:
    files: list[Path] = []
    for special in [root / "AGENTS.md", root / ".agents/rules/memory-governance.md"]:
        if special.is_file():
            files.append(special)
    mem_dir = root / ".memory"
    if mem_dir.is_dir():
        for p in sorted(mem_dir.rglob("*.md")):
            files.append(p)
    return files


def check_links(root: Path, md_files: list[Path], errors: list[str]) -> int:
    checked = 0
    for md in md_files:
        text = md.read_text(encoding="utf-8", errors="replace")
        for line_no, line in strip_code_fences(text):
            # Remove inline code spans so example links in backticks are ignored
            cleaned = re.sub(r"`[^`]*`", "", line)
            for match in LINK_RE.finditer(cleaned):
                raw_target = match.group(1).strip()
                if not raw_target or raw_target.startswith(("#", "http://", "https://", "mailto:", "file://")):
                    continue
                target_no_frag = raw_target.split("#", 1)[0].split("?", 1)[0].strip()
                if not target_no_frag:
                    continue
                checked += 1
                resolved = (md.parent / target_no_frag).resolve()
                if not resolved.exists():
                    rel_md = md.relative_to(root).as_posix()
                    errors.append(f"Broken link in {rel_md}:{line_no} -> {raw_target}")
    return checked


def check_duplicate_ids(root: Path, errors: list[str]) -> None:
    # Check table-defined canonical IDs in specific registries
    registries = [
        (".memory/sources/source-register.md", re.compile(r"^\|\s*(SRC-\d+)\s*\|")),
        (".memory/short/invariants.md", re.compile(r"^\|\s*(INV-\d+)\s*\|")),
        (".memory/short/open-questions.md", re.compile(r"^\|\s*(OQ-\d+)\s*\|")),
        (".memory/short/decisions-active.md", re.compile(r"^\|\s*(ADR-\d+)\s*\|")),
    ]
    for rel, pattern in registries:
        path = root / rel
        if not path.is_file():
            continue
        seen: set[str] = set()
        for line_no, line in strip_code_fences(path.read_text(encoding="utf-8", errors="replace")):
            m = pattern.match(line.strip())
            if m:
                cid = m.group(1)
                if cid in seen:
                    errors.append(f"Duplicate canonical ID {cid} in {rel}:{line_no}")
                seen.add(cid)

    # Check ADR and Event files for duplicate IDs
    for folder, prefix in [
        (".memory/long/decisions", re.compile(r"^(ADR-\d+)")),
        (".memory/long/events", re.compile(r"^(EVT-[A-Za-z0-9-]+)")),
    ]:
        base = root / folder
        if not base.is_dir():
            continue
        seen_ids: dict[str, str] = {}
        for p in sorted(base.rglob("*.md")):
            m = prefix.match(p.stem)
            if not m:
                continue
            fid = m.group(1)
            rel_p = p.relative_to(root).as_posix()
            if fid in seen_ids:
                errors.append(f"Duplicate ID {fid}: {seen_ids[fid]} and {rel_p}")
            else:
                seen_ids[fid] = rel_p


def check_pending_sync(root: Path, md_files: list[Path], warnings: list[str]) -> None:
    for md in md_files:
        rel = md.relative_to(root).as_posix()
        if rel.startswith(".memory/templates/") or rel == ".memory/GOVERNANCE.md":
            continue
        text = md.read_text(encoding="utf-8", errors="replace")
        for line_no, line in strip_code_fences(text):
            if re.search(r"\bpending-sync\b", line):
                warnings.append(f"Pending sync marker in {rel}:{line_no}")


def check_tasks_consistency(root: Path, errors: list[str], warnings: list[str]) -> None:
    tasks_dir = root / ".memory/tasks"
    active_work = root / ".memory/short/active-work.md"
    if not tasks_dir.is_dir():
        return
    active_text = active_work.read_text(encoding="utf-8", errors="replace") if active_work.is_file() else ""
    for tf in sorted(tasks_dir.glob("TASK-*.md")):
        text = tf.read_text(encoding="utf-8", errors="replace")
        m = re.search(r"(?i)\*\*Status\*\*\s*:\s*`?([a-z-]+)`?", text)
        status = m.group(1).lower() if m else "unknown"
        tid = tf.stem
        if status in {"planned", "in-progress", "blocked", "awaiting-merge"} and tid not in active_text:
            warnings.append(f"Active task {tid} (status={status}) is not referenced in .memory/short/active-work.md")
        if status == "done" and re.search(rf"^\|\s*{re.escape(tid)}\s*\|", active_text, re.MULTILINE):
            warnings.append(f"Completed task {tid} is still listed in active table of .memory/short/active-work.md")


def check_secrets(root: Path, md_files: list[Path], errors: list[str]) -> None:
    for md in md_files:
        rel = md.relative_to(root).as_posix()
        text = md.read_text(encoding="utf-8", errors="replace")
        for line_no, line in enumerate(text.splitlines(), 1):
            for name, pat in SECRET_PATTERNS:
                if pat.search(line):
                    errors.append(
                        f"Potential secret pattern ({name}) in {rel}:{line_no} (value omitted)"
                    )


def check_budgets(root: Path, warnings: list[str]) -> dict[str, int]:
    estimates: dict[str, int] = {}
    agents = root / "AGENTS.md"
    if agents.is_file():
        text = agents.read_text(encoding="utf-8", errors="replace")
        m = re.search(r"(?ms)^##\s+Project memory\b.*$", text)
        if m:
            tok = est_tokens(m.group(0))
            estimates["AGENTS.md (memory block)"] = tok
            if tok > 800:
                warnings.append(f"AGENTS.md memory block ~{tok} est. tokens exceeds 800 ceiling")
        estimates["AGENTS.md (full)"] = est_tokens(text)

    for rel, (_lo, hi) in BUDGET_TARGETS.items():
        p = root / rel
        if p.is_file():
            tok = est_tokens(p.read_text(encoding="utf-8", errors="replace"))
            estimates[rel] = tok
            if tok > hi:
                warnings.append(f"{rel} ~{tok} est. tokens exceeds indicative target ({hi})")

    domains_dir = root / ".memory/domains"
    if domains_dir.is_dir():
        for idx in sorted(domains_dir.glob("*/INDEX.md")):
            rel = idx.relative_to(root).as_posix()
            tok = est_tokens(idx.read_text(encoding="utf-8", errors="replace"))
            estimates[rel] = tok
            if tok > 1500:
                warnings.append(f"{rel} ~{tok} est. tokens exceeds indicative target (1500)")

    return estimates


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description="Verify Project Memory System 2.0 integrity.")
    ap.add_argument("--root", help="Repository root (default: inferred from script path)")
    ap.add_argument("--fast", action="store_true", help="Fast mode: check changed memory files only")
    ap.add_argument("--files", nargs="*", help="Explicit relative paths to check in fast mode")
    args = ap.parse_args(argv)

    root = Path(args.root).resolve() if args.root else Path(__file__).resolve().parents[2]
    errors: list[str] = []
    warnings: list[str] = []
    not_executed: list[str] = []

    # 1. Required files & schema check
    for rel in REQUIRED_FILES:
        if not (root / rel).is_file():
            errors.append(f"Missing required file: {rel}")

    index_path = root / ".memory/INDEX.md"
    if index_path.is_file():
        idx_text = index_path.read_text(encoding="utf-8", errors="replace")
        if not re.search(r"Schema version.*`?2\.0`?", idx_text):
            errors.append("Schema version 2.0 not declared in .memory/INDEX.md")

    # Ensure at least one monthly log exists
    log_dir = root / ".memory/long/project-log"
    if not log_dir.is_dir() or not list(log_dir.rglob("*.md")):
        errors.append("Missing monthly log under .memory/long/project-log/YYYY/YYYY-MM.md")

    # Select files to scan
    all_md = collect_md_files(root)
    if args.files:
        scan_md = [root / f for f in args.files if (root / f).is_file()]
        mode_label = f"fast (explicit: {len(scan_md)} files)"
    elif args.fast:
        changed = discover_changed_memory_files(root)
        if changed is None:
            scan_md = all_md
            mode_label = "fast fallback -> full (git unavailable)"
        elif not changed:
            scan_md = []
            mode_label = "fast (0 changed memory files)"
            not_executed.append("Full-tree link & secret scan skipped in --fast mode (no changed memory files)")
        else:
            scan_md = changed
            mode_label = f"fast ({len(scan_md)} changed memory files)"
    else:
        scan_md = all_md
        mode_label = f"full ({len(scan_md)} memory files)"

    # 2. Links, IDs, tasks, pending-sync, validation table, secrets, budgets
    links_checked = check_links(root, scan_md, errors)
    check_duplicate_ids(root, errors)
    check_tasks_consistency(root, errors, warnings)
    check_pending_sync(root, scan_md, warnings)
    check_secrets(root, scan_md, errors)

    val_path = root / ".memory/short/validation-status.md"
    if val_path.is_file():
        vtext = val_path.read_text(encoding="utf-8", errors="replace")
        if "| Scope |" not in vtext:
            warnings.append(".memory/short/validation-status.md missing validation summary table")

    estimates = check_budgets(root, warnings)
    not_executed.append("Secret regex check is heuristic only; it cannot guarantee absence of all sensitive data")
    not_executed.append("Project code tests (ctest, smoke_run.py, server npm test) are not run by verify_memory.py")

    print(f"Memory Verifier 2.0 — mode: {mode_label}")
    print(f"Root: {root}")
    print(f"Links checked: {links_checked}")
    print("\nEstimated token sizes (bytes/4 heuristic):")
    for k, v in estimates.items():
        print(f"  - {k}: ~{v} tokens")

    print(f"\nErrors ({len(errors)}):")
    for e in errors:
        print(f"  [ERROR] {e}")

    print(f"\nWarnings ({len(warnings)}):")
    for w in warnings:
        print(f"  [WARN] {w}")

    print(f"\nNot executed / limits ({len(not_executed)}):")
    for n in not_executed:
        print(f"  [LIMIT] {n}")

    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
