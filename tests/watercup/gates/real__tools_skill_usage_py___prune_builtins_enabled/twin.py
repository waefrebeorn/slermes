'''twin for batch383:_prune_builtins_enabled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_usage.py'
    PY_FN = '_prune_builtins_enabled'
    C_FN = 'cc383_prune_builtins_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.config as _cfg
        _o1 = getattr(_cfg, 'load_config', None)
        if _o1 is not None:
            def _load():
                if fx.get('raises'):
                    raise RuntimeError('x')
                return {'curator': fx.get('curator')}
            _cfg.load_config = _load
        try:
            return str(mod._prune_builtins_enabled())
        finally:
            if _o1 is not None:
                _cfg.load_config = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
