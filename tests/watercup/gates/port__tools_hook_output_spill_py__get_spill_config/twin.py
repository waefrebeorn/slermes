'''twin for tools/hook_output_spill.py:get_spill_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/hook_output_spill.py'
    PY_FN = 'get_spill_config'
    C_FN = 'hos44_get_spill_config_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.hook_output_spill')
        import hermes_cli.config as _cfg
        _o = _cfg.load_config
        def _lc():
            if fx.get("raises"):
                raise RuntimeError("boom")
            if not fx.get("has_section"):
                return {}
            return {"hooks": {"output_spill": {"enabled": fx.get("enabled"), "max_chars": fx.get("max_chars"), "preview_head": fx.get("preview_head"), "preview_tail": fx.get("preview_tail"), "directory": fx.get("directory") }}}
        _cfg.load_config = _lc
        try:
            r = mod.get_spill_config()
        finally:
            _cfg.load_config = _o
        return _json.dumps(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
