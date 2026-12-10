'''twin for agent/interrupt_compat.py:request_hard_interrupt.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/interrupt_compat.py'
    PY_FN = 'request_hard_interrupt'
    C_FN = 'ic49_request_hard_interrupt_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _calls = []
        class _Agent:
            def interrupt(self, *a, **k):
                _calls.append(("legacy", a, k))
            def hard_interrupt(self, *a, **k):
                _calls.append(("hard", a, k))
        class _LegacyOnly:
            def interrupt(self, *a, **k):
                _calls.append(("hard", a, k))
        _g = mod.request_hard_interrupt.__globals__
        _o1 = _g.get("_accepts_message")
        _o2 = _g.get("_accepts_keyword")
        if _o1 is not None:
            _g["_accepts_message"] = lambda f: bool(fx.get("accepts_msg"))
        if _o2 is not None:
            _g["_accepts_keyword"] = lambda f, k: bool(fx.get("accepts_kw"))
        _agent = _Agent() if fx.get("has_hard") else _LegacyOnly()
        try:
            _r = mod.request_hard_interrupt(_agent, fx.get("message"), tool_reason=fx.get("tool_reason"))
        finally:
            if _o1 is not None:
                _g["_accepts_message"] = _o1
            if _o2 is not None:
                _g["_accepts_keyword"] = _o2
        if not _calls:
            return "none|false"
        _kind, _a, _k = _calls[0]
        _msg = _a[0] if _a else "None"
        return "hard|msg=%s|kw=%s|true" % (_msg, _k.get("tool_reason", ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
