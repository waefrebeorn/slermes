'''twin for hermes_cli/providers.py:is_aggregator.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/providers.py"
    PY_FN = "is_aggregator"
    C_FN = "pv36_is_aggregator_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.providers")
        _o1 = getattr(mod, "normalize_provider", None)
        _o2 = getattr(mod, "get_provider", None)
        if _o1 is not None: mod.normalize_provider = lambda p = "": fx.get("norm") or ""
        if _o2 is not None: mod.get_provider = lambda n: (_types.SimpleNamespace(is_aggregator=bool(fx.get("agg"))) if fx.get("agg") is not None else None)
        try:
            return "true" if mod.is_aggregator(fx.get("provider") or "") else "false"
        finally:
            if _o1 is not None: mod.normalize_provider = _o1
            if _o2 is not None: mod.get_provider = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
