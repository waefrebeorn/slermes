'''twin for hermes_cli/security_advisories.py:startup_banner.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/security_advisories.py"
    PY_FN = "startup_banner"
    C_FN = "sa36_startup_banner_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.security_advisories")
        def _hit(h):
            _adv = _types.SimpleNamespace(id=h["advisory"]["id"], title=h["advisory"]["title"])
            return _types.SimpleNamespace(advisory=_adv, package=h.get("package"), installed_version=h.get("installed_version"))
        _o1 = getattr(mod, "hits_due_for_banner", None)
        _o2 = getattr(mod, "_term_supports_color", None)
        if _o1 is not None: mod.hits_due_for_banner = lambda hits: [_hit(h) for h in (fx.get("due") or [])]
        if _o2 is not None: mod._term_supports_color = lambda: bool(fx.get("color"))
        try:
            r = mod.startup_banner([])
            return "null" if r is None else r
        finally:
            if _o1 is not None: mod.hits_due_for_banner = _o1
            if _o2 is not None: mod._term_supports_color = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
