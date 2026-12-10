'''twin for batch93:_same_ollama_native_root.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models_local.py'
    PY_FN = '_same_ollama_native_root'
    C_FN = 'md93_same_ollama_root_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from hermes_cli.models_local import _same_ollama_native_root as _f
        return str(_f(fx.get('left') or '', fx.get('right') or ''))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
