'''twin for gateway/outbound/targets.py:_parse_target_ref.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/outbound/targets.py"
    PY_FN = "_parse_target_ref"
    C_FN = "gwt_parse_target_ref_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.outbound.targets")
        from gateway.platforms.send_targets import NOT_EXPLICIT as _NE
        _orig = getattr(mod, "_target_syntax_fn", None)
        _p = fx.get("parser")
        def _fake(_pn):
            if _p is None:
                return None
            if _p.get("kind") == "not_explicit":
                return lambda _ref: _NE
            if _p.get("kind") == "none":
                return lambda _ref: None
            return lambda _ref: (_p.get("chat_id"), _p.get("thread_id"))
        if _orig is not None:
            mod._target_syntax_fn = _fake
        try:
            cid, tid, expl = mod._parse_target_ref(fx.get("platform_name") or "", fx.get("target_ref") or "")
            return "%s|%s|%d" % ("null" if cid is None else cid, "null" if tid is None else tid, 1 if expl else 0)
        finally:
            if _orig is not None:
                mod._target_syntax_fn = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
