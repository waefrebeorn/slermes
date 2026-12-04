"""twin for agent/context_pin.py:context_window_marker / context_window_suffix.

The record is written by the REAL records_context_defaults decorator around a resolver that marks
itself as defaulting, so the label is asked of the store the resolver actually fills.
"""
import json

import agent.context_default_record as cdr
import agent.context_pin as cp

from watercup_twin_runtime import TwinBase


def _typed(spec, name):
    """Apply the fixture's *_kind, so both sides are asked about the same PYTHON TYPE.

    ctx_kind="bool" with ctx=128000 means the reference is asked about TRUE, not about 128000;
    a twin that ignores the kind compares an int against a bool fixture and disagrees with a
    correct port.
    """
    kind = spec.get(name + "_kind", "int")
    value = spec.get(name.rstrip("_kind"))
    if value is None:
        return None
    if kind == "bool":
        return bool(value) if isinstance(value, bool) else str(value).lower() == "true"
    if kind == "float":
        return float(value)
    if kind == "str":
        return str(value)
    if kind == "none":
        return None
    return int(value)


def _mark(text):
    return text if text else "-"


class _Twin(TwinBase):
    PY_MODULE = "agent/context_pin.py"
    PY_FN = "context_window_marker"
    C_FN = "w6_contextpin_633375_context_window_marker"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        cdr._RECORDS.clear()
        rec = spec.get("record")
        if rec:
            window = int(rec.get("window", 0))

            @cdr.records_context_defaults
            def resolver(model="", base_url=""):
                cdr.mark_context_defaulted()
                return window

            resolver(rec.get("model", ""), rec.get("base_url", ""))
        ctx = _typed(spec, "ctx")
        cfg = _typed(spec, "cfg")
        route = {"model": spec.get("model", ""), "provider": "", "base_url": spec.get("base_url", "")}
        try:
            m = cp.context_window_marker(ctx, cfg, **route)
            s = cp.context_window_suffix(ctx, cfg, **route)
            return f"m={_mark(m)};s={_mark(s)}"
        finally:
            cdr._RECORDS.clear()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
