'''twin for batch227:_load_config_safe.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_load_config_safe'
    C_FN = 'cc227_load_config_safe_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types
        import hermes_cli.runtime_provider as _rp
        import hermes_cli.config as _cfg
        _o1 = getattr(_rp, '_FROZEN_RUNTIME_CONFIG', None)
        _o2 = getattr(_cfg, 'load_config_readonly', None)
        class _Frozen:
            def get(self):
                if fx.get('raises'):
                    raise RuntimeError('boom')
                return _copy.deepcopy(fx.get('frozen'))
        _rp._FROZEN_RUNTIME_CONFIG = _Frozen()
        if _o2 is not None:
            _cfg.load_config_readonly = lambda: _copy.deepcopy(fx.get('config'))
        _r = mod._load_config_safe()
        if _o1 is not None:
            _rp._FROZEN_RUNTIME_CONFIG = _o1
        if _o2 is not None:
            _cfg.load_config_readonly = _o2
        return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
