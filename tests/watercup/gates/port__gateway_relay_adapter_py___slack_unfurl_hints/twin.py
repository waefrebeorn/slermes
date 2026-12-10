'''twin for batch266:RelayAdapter._slack_unfurl_hints.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._slack_unfurl_hints'
    C_FN = 'cc266_unfurl_hints_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _obj._platform_by_chat = dict(fx.get('platform_by_chat') or {})
        _obj.descriptor = _types.SimpleNamespace(platform=fx.get('descriptor_platform'))
        _obj.config = _types.SimpleNamespace(extra=_copy.deepcopy(fx.get('extra')))
        import json as _j
        _r = _obj._slack_unfurl_hints(fx.get('platform'))
        return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
