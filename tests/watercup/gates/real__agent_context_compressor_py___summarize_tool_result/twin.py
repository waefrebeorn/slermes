'''twin for batch330:_summarize_tool_result.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_summarize_tool_result'
    C_FN = 'cc330_summarize_tool_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, '_summarize_tool_result_unguarded', None)
        def _unguarded(name, args, content):
            if fx.get('raises'):
                raise RuntimeError('boom')
            return fx.get('unguarded')
        if _o1 is not None:
            mod._summarize_tool_result_unguarded = _unguarded
        try:
            return mod._summarize_tool_result(fx.get('tool_name') or '', '', _copy.deepcopy(fx.get('tool_content')))
        finally:
            if _o1 is not None:
                mod._summarize_tool_result_unguarded = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
