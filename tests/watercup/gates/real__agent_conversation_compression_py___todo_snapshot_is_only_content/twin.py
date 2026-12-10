'''twin for batch105:_todo_snapshot_is_only_content.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression_scaffolding.py'
    PY_FN = '_todo_snapshot_is_only_content'
    C_FN = 'cc105_todo_only_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from agent.conversation_compression_scaffolding import _todo_snapshot_is_only_content as _f
        import copy as _copy
        return str(_f(_copy.deepcopy(fx.get('content')), _copy.deepcopy(fx.get('stripped'))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
