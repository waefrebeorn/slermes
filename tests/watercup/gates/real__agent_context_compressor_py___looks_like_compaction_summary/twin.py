'''twin for batch101:_looks_like_compaction_summary.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_looks_like_compaction_summary'
    C_FN = 'cc101_looks_like_summary_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        return str(self._mod._looks_like_compaction_summary(_copy.deepcopy(fx.get('msg') or {}), fx.get('content')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
