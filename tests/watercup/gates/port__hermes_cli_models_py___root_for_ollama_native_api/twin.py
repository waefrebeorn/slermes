'''twin for batch404:_root_for_ollama_native_api.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models_local.py'
    PY_FN = '_root_for_ollama_native_api'
    C_FN = 'cc404_root_ollama_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        return mod._root_for_ollama_native_api(fx.get('base_url'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
