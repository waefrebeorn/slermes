#!/usr/bin/env python3
"""Differential oracle for hermes_cli/model_retirement.py.

The alias catalog and the wire normalizer are stubbed to the case's `io` script BEFORE the module is exec'd, so the
retirement table, the config-key choice and the notice text are what is compared.
"""
import importlib.util
import json
import sys
import types
import os

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

QUARRY = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
SRC = QUARRY + "/hermes_cli/model_retirement.py"

SCRIPT = {"io": {}}

pkg = types.ModuleType("hermes_cli")
pkg.__path__ = [QUARRY + "/hermes_cli"]
sys.modules["hermes_cli"] = pkg

prov = types.ModuleType("hermes_cli.providers")
prov.normalize_provider = lambda name, overlay_profiles=None: SCRIPT["io"].get("provider", "")
sys.modules["hermes_cli.providers"] = prov
pkg.providers = prov

norm = types.ModuleType("hermes_cli.model_normalize")
norm.normalize_model_for_provider = lambda model, provider: SCRIPT["io"].get("wire", "")
sys.modules["hermes_cli.model_normalize"] = norm
pkg.model_normalize = norm

spec = importlib.util.spec_from_file_location("mret_live", SRC)
live = importlib.util.module_from_spec(spec)
sys.modules["mret_live"] = live
spec.loader.exec_module(live)


def r_json(r):
    if r is None:
        return None
    return {
        "provider": r.provider,
        "model": r.model,
        "retired_on": r.retired_on.isoformat(),
        "replacement": r.replacement,
        "scope": r.scope,
        "source_url": r.source_url,
    }


def compute(r):
    func = r.get("func")
    inp = r.get("in") or {}
    SCRIPT["io"] = inp.get("io") or {}
    if func == "model_retirement":
        return r_json(live.model_retirement(inp.get("provider"), inp.get("model")))
    if func == "find_retired_primary_model":
        issue = live.find_retired_primary_model(inp.get("config"))
        if issue is None:
            return None
        return {
            "config_path": issue.config_path,
            "configured_model": issue.configured_model,
            "retirement": r_json(issue.retirement),
        }
    if func == "format_retirement_notice":
        r_obj = live.model_retirement(inp.get("provider"), inp.get("model"))
        if r_obj is None:
            return None
        issue = live.RetiredModelIssue("model.default", inp.get("configured_model") or "", r_obj)
        return live.format_retirement_notice(issue)
    raise SystemExit("unknown func: %r" % (func,))


cases = mism = 0
for line in sys.stdin:
    line = line.strip()
    if not line:
        continue
    try:
        r = json.loads(line)
    except Exception:
        continue
    if r.get("func") is None:
        continue
    cases += 1
    try:
        py = compute(r)
    except Exception as exc:
        py = {"__raise__": type(exc).__name__, "message": str(exc)}
    got = r.get("out")
    if py != got:
        mism += 1
        print(f"MISMATCH model_retirement {r.get('func')} case={r.get('case')} py={py!r} c={got!r}", file=sys.stderr)
print(f"ORACLE model_retirement: {cases} cases, {mism} mismatches")
sys.exit(1 if mism else 0)
