'''twin for batch434:_cron_cleanup_timeout_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_cron_cleanup_timeout_seconds'
    C_FN = 'cc434_cleanup_timeout_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cfg = __import__('hermes_cli.config', fromlist=['load_config'])
        _o1 = getattr(_cfg, 'load_config', None)
        def _lc():
            if fx.get('raises'):
                raise RuntimeError('x')
            return {'cron': {'cleanup_timeout_seconds': fx.get('cfg_timeout')}}
        _cfg.load_config = _lc
        try:
            return str(mod._cron_cleanup_timeout_seconds())
        finally:
            if _o1 is not None:
                _cfg.load_config = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
