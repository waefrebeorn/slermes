'''twin for hermes_cli/kanban_decompose.py:_build_roster.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_decompose.py"
    PY_FN = "_build_roster"
    C_FN = "kd31_build_roster_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.kanban_decompose")
        _pm = mod.__dict__.get("profiles_mod") or mod.__dict__.get("profiles")
        _orig_lp = getattr(_pm, "list_profiles", None) if _pm is not None else None
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("list boom")
            _pm.list_profiles = _boom
        elif _pm is not None:
            _pm.list_profiles = lambda: [_types.SimpleNamespace(name=p.get("name"), description=p.get("description")) for p in (fx.get("profiles") or [])]
        try:
            _roster, _names = mod._build_roster()
            _rows = ";".join("%s|%s|%s" % (e["name"], e["description"], "true" if e["has_description"] else "false") for e in _roster)
            return ",".join(sorted(_names)) + "|" + _rows
        finally:
            if _orig_lp is not None:
                _pm.list_profiles = _orig_lp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
