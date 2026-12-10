'''twin for batch248:_get_restart_exit_wait_budget.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_get_restart_exit_wait_budget'
    C_FN = 'cc248_exit_budget_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, copy as _copy
        _KEYS = ('HERMES_CRON_DRAIN_TIMEOUT', 'HERMES_RESTART_DRAIN_TIMEOUT', 'HERMES_RESTART_AFTER_TURN_TIMEOUT')
        _saved = {k: _os.environ.get(k) for k in _KEYS}
        _env = fx.get('env') or {}
        for _k in _KEYS:
            _v = _env.get(_k)
            if _v is None:
                _os.environ.pop(_k, None)
            else:
                _os.environ[_k] = _v
        _o1 = getattr(mod, 'read_raw_config', None)
        if _o1 is not None:
            mod.read_raw_config = lambda: _copy.deepcopy(fx.get('config'))
        try:
            return str(mod._get_restart_exit_wait_budget())
        finally:
            for _k in _KEYS:
                if _saved[_k] is None:
                    _os.environ.pop(_k, None)
                else:
                    _os.environ[_k] = _saved[_k]
            if _o1 is not None:
                mod.read_raw_config = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
