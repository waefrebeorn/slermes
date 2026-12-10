'''twin for batch181:_transient_retry_count.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_transient_retry_count'
    C_FN = 'cc181_transient_retry_count_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.config as _cfg
        _o1 = _cfg.load_config
        _o2 = _cfg.cfg_get
        def _load():
            if fx.get('cfg_raises'):
                raise RuntimeError('boom')
            return {}
        _cfg.load_config = _load
        _cfg.cfg_get = lambda cfg, *keys: fx.get('val')
        try:
            return str(mod._transient_retry_count())
        finally:
            _cfg.load_config = _o1
            _cfg.cfg_get = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
