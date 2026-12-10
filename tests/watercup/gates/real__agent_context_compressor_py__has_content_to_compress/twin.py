'''twin for batch109:has_content_to_compress.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'has_content_to_compress'
    C_FN = 'cc109_has_content_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _cls = vars(mod).get('ContextCompressor')
        if _cls is None:
            for _c in vars(mod).values():
                if isinstance(_c, type) and hasattr(_c, 'has_content_to_compress') and not getattr(_c, '__abstractmethods__', None):
                    _cls = _c
                    break
        obj = object.__new__(_cls)
        obj._protect_head_size = lambda msgs: fx.get('head_end')
        obj._find_tail_cut_by_tokens = lambda msgs, start: fx.get('cut')
        return str(obj.has_content_to_compress(_copy.deepcopy(fx.get('messages') or [])))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
