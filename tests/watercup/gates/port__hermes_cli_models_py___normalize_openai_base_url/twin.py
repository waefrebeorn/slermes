'''twin for batch93:_normalize_openai_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models_local.py'
    PY_FN = '_normalize_openai_base_url'
    C_FN = 'md93_normalize_openai_base_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from hermes_cli.models_local import _normalize_openai_base_url as _f
        return _f(fx.get('base_url'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
