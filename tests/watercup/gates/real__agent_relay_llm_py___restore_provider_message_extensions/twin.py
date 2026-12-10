'''twin for batch178:_restore_provider_message_extensions.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_restore_provider_message_extensions'
    C_FN = 'cc178_restore_extensions_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _final = _copy.deepcopy(fx.get('final') or {})
        mod._restore_provider_message_extensions(
            _copy.deepcopy(fx.get('original') or {}), _final,
            baseline=_copy.deepcopy(fx.get('baseline') or {}), intercepted=_copy.deepcopy(fx.get('intercepted') or {}))
        return _j.dumps(_final, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
