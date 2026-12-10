'''twin for batch147:_content_policy_blocked_result.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_content_policy_blocked_result'
    C_FN = 'cc147_content_policy_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _r = mod._content_policy_blocked_result(
            _copy.deepcopy(fx.get('messages') or []), fx.get('api_call_count') or 0,
            final_response=fx.get('final_response') or '', error_detail=fx.get('error_detail') or '',
            boundary_row_id=fx.get('boundary'))
        return _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
