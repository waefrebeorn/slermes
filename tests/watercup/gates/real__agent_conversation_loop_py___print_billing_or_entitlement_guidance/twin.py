'''twin for batch148:_print_billing_or_entitlement_guidance.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_print_billing_or_entitlement_guidance'
    C_FN = 'cc148_print_guidance_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = mod._billing_or_entitlement_message
        _o2 = mod._print_guidance
        _cap = []
        mod._billing_or_entitlement_message = lambda **kw: fx.get('message') or ''
        def _fake_print(agent, message):
            _cap.append(message)
            return bool(fx.get('print_result'))
        mod._print_guidance = _fake_print
        try:
            _r = mod._print_billing_or_entitlement_guidance(_types.SimpleNamespace(), capability='model access',
                                                            provider='openai', base_url='https://x', model='m1')
            return f"{_r}|{_cap[0] if _cap else ''}"
        finally:
            mod._billing_or_entitlement_message = _o1
            mod._print_guidance = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
