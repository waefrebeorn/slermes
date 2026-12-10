'''twin for batch252:_gateway_is_draining.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_gateway_is_draining'
    C_FN = 'cc252_draining_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types
        _had_run = 'gateway.run' in _sys.modules
        _old_run = _sys.modules.get('gateway.run')
        _had_fire = 'gateway.platforms.api_server_fire_startup' in _sys.modules
        _old_fire = _sys.modules.get('gateway.platforms.api_server_fire_startup')
        _grun = _types.ModuleType('gateway.run')
        _fire = _types.ModuleType('gateway.platforms.api_server_fire_startup')
        def _ref():
            if fx.get('ref_raises'):
                raise RuntimeError('boom')
            return object() if fx.get('runner_present') else None
        _grun._gateway_runner_ref = _ref
        _fire.runner_is_draining = lambda runner: bool(fx.get('draining'))
        _sys.modules['gateway.run'] = _grun
        _sys.modules['gateway.platforms.api_server_fire_startup'] = _fire
        try:
            return str(mod.APIServerAdapter._gateway_is_draining())
        finally:
            if _had_run:
                _sys.modules['gateway.run'] = _old_run
            else:
                _sys.modules.pop('gateway.run', None)
            if _had_fire:
                _sys.modules['gateway.platforms.api_server_fire_startup'] = _old_fire
            else:
                _sys.modules.pop('gateway.platforms.api_server_fire_startup', None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
