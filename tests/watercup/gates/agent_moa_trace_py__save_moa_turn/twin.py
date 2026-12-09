"""twin for agent/moa_trace.py:save_moa_turn (temp traces dir, ts normalized)."""
import os as _os
import types as _types

from watercup_twin_runtime import TwinBase


def _acct(fx_acct):
    a = fx_acct or {}
    o = _types.SimpleNamespace()
    for f in ("model", "provider", "temperature", "messages", "output",
              "cost_usd", "cost_status", "cost_source"):
        setattr(o, f, a.get(f))
    u = a.get("usage")
    if u is not None:
        uu = _types.SimpleNamespace()
        for f in ("input_tokens", "output_tokens", "cache_read_tokens",
                  "cache_write_tokens", "reasoning_tokens"):
            setattr(uu, f, (u or {}).get(f, 0))
        o.usage = uu
    else:
        o.usage = None
    return o


class _Twin(TwinBase):
    PY_MODULE = "agent/moa_trace.py"
    PY_FN = "save_moa_turn"
    C_FN = "mt_save_moa_turn_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import tempfile as _tf
        from pathlib import Path as _P
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.moa_trace")
        root = _P(_tf.mkdtemp(prefix="wc_moasave_"))
        base = root / "traces"
        old = getattr(mod, "_traces_enabled_and_dir", None)
        if fx.get("enabled") is False:
            mod._traces_enabled_and_dir = lambda: None
        else:
            mod._traces_enabled_and_dir = lambda: base
        try:
            refs = [(t[0], t[1], _acct(t[2])) for t in (fx.get("references") or [])]
            mod.save_moa_turn(
                session_id=fx.get("session_id"),
                preset_name=fx.get("preset_name") or "",
                reference_outputs=refs,
                aggregator_label=fx.get("aggregator_label") or "",
                aggregator_model=fx.get("aggregator_model"),
                aggregator_provider=fx.get("aggregator_provider"),
                aggregator_temperature=fx.get("aggregator_temperature"),
                aggregator_input_messages=fx.get("aggregator_input_messages"),
                aggregator_output=fx.get("aggregator_output"),
                aggregator_streamed=bool(fx.get("aggregator_streamed")),
            )
        finally:
            if old is not None:
                mod._traces_enabled_and_dir = old
        san = mod._sanitize_session_id(fx.get("session_id"))
        p = base / ("%s.jsonl" % san)
        if not p.exists():
            return ""
        rec = _json.loads(p.read_text(encoding="utf-8").splitlines()[0])
        rec["ts"] = 0
        return _json.dumps(rec)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
