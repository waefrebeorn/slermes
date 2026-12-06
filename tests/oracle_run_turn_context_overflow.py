#!/usr/bin/env python3
"""Differential oracle for gateway/run_turn_context_overflow.py.

The module imports four detectors from agent.error_classifier / agent.model_metadata. Those modules are replaced in
sys.modules by stubs bound to the case's `io` script BEFORE the file is exec'd, so the reference binds the same
scripted detectors the C harness was given -- and classification can be made to RAISE (script "classify": null), which is
the reference's own except path.
"""
import importlib.util
import json
import sys
import types
import os

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

QUARRY = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
SRC = QUARRY + "/gateway/run_turn_context_overflow.py"

# FailoverReason stand-in: members carry .value, which is all the module reads.
class _Reason:
    def __init__(self, value):
        self.value = value


class FailoverReason:
    context_overflow = _Reason("context_overflow")
    payload_too_large = _Reason("payload_too_large")
    long_context_tier = _Reason("long_context_tier")
    format_error = _Reason("format_error")
    unknown = _Reason("unknown")


SCRIPT = {"io": {}}


def _classify(error, approx_tokens=0, num_messages=0, **_kw):
    reason = SCRIPT["io"].get("classify")
    if reason is None:
        raise RuntimeError("classification failed (scripted)")
    return types.SimpleNamespace(reason=_Reason(reason))


def _is_output_cap_error(text):
    return bool(SCRIPT["io"].get("is_output_cap"))


def _parse_tokens(text):
    v = SCRIPT["io"].get("parse_tokens")
    return None if v is None else float(v)


def _estimate(history):
    return float(SCRIPT["io"].get("estimate") or 0)


ec = types.ModuleType("agent.error_classifier")
ec.CONTEXT_PRESSURE_REASON_VALUES = frozenset({"context_overflow", "payload_too_large", "long_context_tier"})
ec.FailoverReason = FailoverReason
ec.classify_api_error = _classify
mm = types.ModuleType("agent.model_metadata")
mm.estimate_messages_tokens_rough = _estimate
mm.is_output_cap_error = _is_output_cap_error
mm.parse_available_output_tokens_from_error = _parse_tokens

agent_pkg = sys.modules.get("agent") or types.ModuleType("agent")
agent_pkg.__path__ = []
sys.modules["agent"] = agent_pkg
sys.modules["agent.error_classifier"] = ec
sys.modules["agent.model_metadata"] = mm

spec = importlib.util.spec_from_file_location("ctv_live", SRC)
live = importlib.util.module_from_spec(spec)
sys.modules["ctv_live"] = live
spec.loader.exec_module(live)


def compute(r):
    func = r.get("func")
    inp = r.get("in") or {}
    if func == "overflow_verdict":
        return live._overflow_verdict(inp.get("reason") or "", inp.get("err") or "", int(inp.get("history_len") or 0))
    if func == "failure_result":
        return live.is_context_overflow_failure_result(inp.get("result") or {}, int(inp.get("history_len") or 0))
    if func == "exception":
        SCRIPT["io"] = inp.get("io") or {}
        return live.is_context_overflow_exception(inp.get("error"), inp.get("history") or [],
                                                  inp.get("last_prompt_tokens", 0))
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
        print(f"MISMATCH run_turn_context_overflow {r.get('func')} case={r.get('case')} py={py!r} c={got!r}",
              file=sys.stderr)
print(f"ORACLE run_turn_context_overflow: {cases} cases, {mism} mismatches")
sys.exit(1 if mism else 0)
