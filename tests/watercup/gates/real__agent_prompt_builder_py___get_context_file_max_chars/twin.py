'''twin for batch183:_get_context_file_max_chars.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/prompt_builder.py'
    PY_FN = '_get_context_file_max_chars'
    C_FN = 'cc183_get_max_chars_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._config_readonly
        _o2 = mod._dynamic_context_file_max_chars
        mod._config_readonly = lambda key: {'context_file_max_chars': fx.get('cfg_val')}
        mod._dynamic_context_file_max_chars = lambda context_length=None: fx.get('dynamic_max') or 20000
        try:
            return str(mod._get_context_file_max_chars())
        finally:
            mod._config_readonly = _o1
            mod._dynamic_context_file_max_chars = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
