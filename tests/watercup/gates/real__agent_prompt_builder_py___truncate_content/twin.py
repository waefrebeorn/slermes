'''twin for batch183:_truncate_content.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/prompt_builder.py'
    PY_FN = '_truncate_content'
    C_FN = 'cc183_truncate_content_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._get_context_file_max_chars
        mod._get_context_file_max_chars = lambda context_length=None: fx.get('dynamic_max') or 20000
        try:
            return mod._truncate_content(fx.get('content') or '', fx.get('filename') or '',
                                         max_chars=fx.get('max_chars'),
                                         read_path=fx.get('read_path'),
                                         queue_warning=bool(fx.get('queue_warning')))
        finally:
            mod._get_context_file_max_chars = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
