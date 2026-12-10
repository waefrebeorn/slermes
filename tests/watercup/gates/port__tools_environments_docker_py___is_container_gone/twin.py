'''twin for tools/environments/docker.py:_is_container_gone.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/environments/docker.py'
    PY_FN = '_is_container_gone'
    C_FN = 'dk48_is_container_gone_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and hasattr(_v, "_is_container_gone"):
                _cls = _v
                break
        obj = object.__new__(_cls)
        obj._NO_CONTAINER_PATTERNS = list(fx.get("patterns") or [])
        r = obj._is_container_gone(fx.get("output") or "")
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
