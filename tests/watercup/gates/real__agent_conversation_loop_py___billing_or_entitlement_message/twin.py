'''twin for batch147:_billing_or_entitlement_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_billing_or_entitlement_message'
    C_FN = 'cc147_billing_or_entitlement_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import agent.billing_links as _bl
        _o1 = mod._is_nous_inference_route
        _o2 = mod._nous_entitlement_message
        _o3 = _bl.build_billing_block
        mod._is_nous_inference_route = lambda provider, base_url: bool(fx.get('nous_route'))
        mod._nous_entitlement_message = lambda capability, billing=False: fx.get('nous_msg') or ''
        def _fake(provider=None, base_url=None, model=None, message=''):
            if fx.get('link_raises'):
                raise RuntimeError('boom')
            return _types.SimpleNamespace(provider_label=fx.get('link_label'), billing_url=fx.get('link_url'))
        _bl.build_billing_block = _fake
        try:
            return mod._billing_or_entitlement_message(
                capability='model access', provider=fx.get('provider'), base_url='https://x',
                model=fx.get('model'), unverified=bool(fx.get('unverified')))
        finally:
            mod._is_nous_inference_route = _o1
            mod._nous_entitlement_message = _o2
            _bl.build_billing_block = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
