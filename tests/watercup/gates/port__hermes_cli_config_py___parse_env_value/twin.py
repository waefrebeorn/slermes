'''twin for batch385:_parse_env_value.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/config.py'
    PY_FN = '_parse_env_value'
    C_FN = 'cc385_parse_env_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import agent.secret_scope as _ss
        _o1 = getattr(_ss, '_parse_env_value', None)
        if _o1 is not None:
            _ss._parse_env_value = lambda raw: fx.get('parsed') or ''
        try:
            return mod._parse_env_value(fx.get('raw') or '')
        finally:
            if _o1 is not None:
                _ss._parse_env_value = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
