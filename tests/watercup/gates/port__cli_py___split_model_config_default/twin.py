'''twin for batch373:_split_model_config_default.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cli.py'
    PY_FN = '_split_model_config_default'
    C_FN = 'cc373_split_model_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.config as _cfg, json as _j
        try:
            _fn = getattr(_cfg, 'split_model_config_default', None)
            _r = _fn(fx.get('raw') or '') if _fn is not None else fx.get('split')
            return _j.dumps(list(_r) if not isinstance(_r, str) else _r, sort_keys=True)
        except Exception:
            return _j.dumps(fx.get('split'), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
