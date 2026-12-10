'''twin for batch146:_billing_failure_result.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_billing_failure_result'
    C_FN = 'cc146_billing_failure_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _o1 = mod._billing_or_entitlement_message
        _o2 = mod._billing_block_dict
        mod._billing_or_entitlement_message = lambda **kw: fx.get('guidance_auto') or ''
        mod._billing_block_dict = lambda *a, **k: _copy.deepcopy(fx.get('block'))
        try:
            _classified = _types.SimpleNamespace(
                billing_unverified=bool(fx.get('unverified')),
                reason=_types.SimpleNamespace(value=fx.get('reason_value') or ''),
                retryable=bool(fx.get('retryable')))
            _r = mod._billing_failure_result(
                classified=_classified, summary=fx.get('summary') or '',
                messages=_copy.deepcopy(fx.get('messages')),
                api_call_count=fx.get('api_call_count') or 0,
                provider='nous', base_url='https://x', model='m',
                guidance=fx.get('guidance'),
                usage_window=(fx.get('window_msg'), fx.get('window_resets'), _copy.deepcopy(fx.get('window_limit'))))
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod._billing_or_entitlement_message = _o1
            mod._billing_block_dict = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
