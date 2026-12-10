'''twin for batch216:re_register_config_hooks.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = 're_register_config_hooks'
    C_FN = 'cc216_re_register_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        import hermes_cli.config as _cfg
        _o1 = mod._forget_home_registrations
        _o2 = mod.register_from_config
        _o3 = _cfg.load_config
        _cap = {}
        mod._forget_home_registrations = lambda reg, lock: _cap.update(forgot=True)
        _cfg.load_config = lambda: _copy.deepcopy(fx.get('config'))
        mod.register_from_config = lambda cfg=None, **kw: _cap.update(cfg=_copy.deepcopy(cfg))
        try:
            mod.re_register_config_hooks()
            return f"{bool(_cap.get('forgot'))}|{_j.dumps(_cap.get('cfg'), sort_keys=True)}"
        finally:
            mod._forget_home_registrations = _o1
            mod.register_from_config = _o2
            _cfg.load_config = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
