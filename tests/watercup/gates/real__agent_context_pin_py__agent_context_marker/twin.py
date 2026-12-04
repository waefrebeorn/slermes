"""twin for agent/context_pin.py:agent_context_marker.

Objects are SimpleNamespace, so a key the fixture omits is genuinely ABSENT (getattr's default
applies) and a key set to null is genuinely None -- the distinction the reference's getattr() chain
depends on.
"""
import json
import types

import agent.context_default_record as cdr
import agent.context_pin as cp

from watercup_twin_runtime import TwinBase


MISSING = object()


def _val(block, name, kindname):
    """Fixture metadata -> the ATTRIBUTE the reference reads, with the fixture's type.

    The block carries `window`/`window_kind`; the reference reads `.context_length`. A twin that
    copies the JSON keys verbatim gives the reference no attribute at all, and every fixture then
    answers the same empty string while the port looks wrong.
    """
    kind = block.get(kindname)
    if kind in (None, "missing"):
        return MISSING
    v = block.get(name)
    if kind == "bool":
        return bool(v)
    if kind == "float":
        return float(v)
    if kind == "str":
        return "" if v is None else str(v)
    if kind == "none":
        return None
    return 0 if v is None else int(v)


def _attrs(block):
    if block is None:
        return None
    ns = types.SimpleNamespace()
    for name, kindname in (("pin", "pin_kind"), ("window", "window_kind")):
        v = _val(block, name, kindname)
        if v is not MISSING:
            setattr(ns, {"pin": "_config_context_length", "window": "context_length"}[name], v)
    for name in ("model", "provider", "base_url"):
        if name in block and block[name] is not None:
            setattr(ns, name, block[name])
    return ns


class _Twin(TwinBase):
    PY_MODULE = "agent/context_pin.py"
    PY_FN = "agent_context_marker"
    C_FN = "w6_contextpin_633375_agent_context_marker"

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
        cblock = spec.get("compressor")
        comp = _attrs(cblock)
        if comp is not None and "own" in (cblock or {}):
            own = cblock["own"]
            # own=None means the attribute EXISTS and is None; it does not mean "no attribute".
            comp._context_default = None if own is None else tuple(own)
        agent = _attrs(spec.get("agent")) or types.SimpleNamespace()
        if comp is not None:
            agent.context_compressor = comp
        try:
            m = cp.agent_context_marker(agent)
            return f"m={m or '-'}"
        finally:
            cdr._RECORDS.clear()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
