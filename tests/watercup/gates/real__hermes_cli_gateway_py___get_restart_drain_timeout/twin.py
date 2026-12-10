'''twin for batch364:_get_restart_drain_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_get_restart_drain_timeout'
    C_FN = 'cc364_drain_timeout_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        _saved = _os.environ.get('HERMES_RESTART_DRAIN_TIMEOUT')
        if fx.get('env') is None:
            _os.environ.pop('HERMES_RESTART_DRAIN_TIMEOUT', None)
        else:
            _os.environ['HERMES_RESTART_DRAIN_TIMEOUT'] = fx.get('env')
        _o1 = getattr(mod, 'read_raw_config', None)
        _o2 = getattr(mod, 'parse_restart_drain_timeout', None)
        _o3 = getattr(mod, 'DEFAULT_GATEWAY_RESTART_DRAIN_TIMEOUT', None)
        if _o1 is not None:
            _cfg = {'agent': {'restart_drain_timeout': fx.get('cfg_value')}} if fx.get('has_cfg_value') else {'agent': {}}
            mod.read_raw_config = lambda: _cfg
        if _o2 is not None:
            mod.parse_restart_drain_timeout = lambda raw: float(fx.get('parsed') or 0)
        if _o3 is not None:
            mod.DEFAULT_GATEWAY_RESTART_DRAIN_TIMEOUT = float(fx.get('cfg_default') or 0)
        try:
            return str(mod._get_restart_drain_timeout())
        finally:
            if _saved is None:
                _os.environ.pop('HERMES_RESTART_DRAIN_TIMEOUT', None)
            else:
                _os.environ['HERMES_RESTART_DRAIN_TIMEOUT'] = _saved
            if _o1 is not None:
                mod.read_raw_config = _o1
            if _o2 is not None:
                mod.parse_restart_drain_timeout = _o2
            if _o3 is not None:
                mod.DEFAULT_GATEWAY_RESTART_DRAIN_TIMEOUT = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
