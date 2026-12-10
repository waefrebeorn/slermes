'''twin for hermes_cli/nous_account.py:NousPortalAccountInfo.tool_gateway_entitled_for.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/nous_account.py'
    PY_FN = 'NousPortalAccountInfo.tool_gateway_entitled_for'
    C_FN = 'nf67_entitled_for_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        _ta = fx.get('tool_access')
        _obj = mod.NousPortalAccountInfo(logged_in=True, source='error', fresh=True,
                                         paid_service_access=fx.get('paid_service_access'),
                                         tool_access=_NS(enabled=_ta.get('enabled'), coverage=_ta.get('coverage') or {}) if isinstance(_ta, dict) else None)
        return _obj.tool_gateway_entitled_for(fx.get('category') or '')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
