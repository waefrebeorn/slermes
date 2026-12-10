'''twin for gateway/relay/ws_transport.py:_env_disconnect_budget_s.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/ws_transport.py'
    PY_FN = '_env_disconnect_budget_s'
    C_FN = 'wt80_env_budget_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import os as _os
        _k = 'HERMES_GATEWAY_ADAPTER_DISCONNECT_TIMEOUT'
        _had = _k in _os.environ
        _old = _os.environ.get(_k)
        try:
            if fx.get('raw') is None:
                _os.environ.pop(_k, None)
            else:
                _os.environ[_k] = fx.get('raw')
            return repr(self._mod._env_disconnect_budget_s())
        finally:
            if _had:
                _os.environ[_k] = _old
            else:
                _os.environ.pop(_k, None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
