'''twin for tools/write_approval.py:write_approval_enabled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'approval/write_approval.py'
    PY_FN = 'write_approval_enabled'
    C_FN = 'wa47_write_approval_enabled_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import hermes_cli.config as _cfg
        mod._SUBSYSTEMS = {"skills"} if fx.get("in_subsystems") else set()
        _o1 = _cfg.load_config
        _o2 = getattr(_cfg, "cfg_get", None)
        def _lc():
            if fx.get("raises"):
                raise RuntimeError("cfg boom")
            return {}
        _cfg.load_config = _lc
        if _o2 is not None:
            _cfg.cfg_get = lambda c, *a, **k: fx.get("cfg_value")
        try:
            r = mod.write_approval_enabled("skills")
        finally:
            _cfg.load_config = _o1
            if _o2 is not None:
                _cfg.cfg_get = _o2
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
