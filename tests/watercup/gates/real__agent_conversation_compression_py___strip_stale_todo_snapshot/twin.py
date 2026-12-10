'''twin for batch105:_strip_stale_todo_snapshot.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression_scaffolding.py'
    PY_FN = '_strip_stale_todo_snapshot'
    C_FN = 'cc105_strip_stale_todo_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from agent.conversation_compression_scaffolding import _strip_stale_todo_snapshot as _f
        import copy as _copy
        import json as _j
        return _j.dumps(_f(_copy.deepcopy(fx.get('content'))), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
