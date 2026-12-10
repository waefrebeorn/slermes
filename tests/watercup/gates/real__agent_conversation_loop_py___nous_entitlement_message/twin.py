'''twin for batch147:_nous_entitlement_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_nous_entitlement_message'
    C_FN = 'cc147_nous_entitlement_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.nous_account as _na
        _o1 = _na.get_nous_portal_account_info
        _o2 = _na.format_usage_window_block_guidance
        _o3 = _na.format_nous_portal_entitlement_message
        def _info(force_fresh=False):
            if fx.get('account_raises'):
                raise RuntimeError('boom')
            return {'plan': 'paid'}
        _na.get_nous_portal_account_info = _info
        _na.format_usage_window_block_guidance = lambda info: fx.get('window')
        _na.format_nous_portal_entitlement_message = lambda info, capability=None, in_chat=False: fx.get('entitlement')
        try:
            return mod._nous_entitlement_message('model access', billing=bool(fx.get('billing')))
        finally:
            _na.get_nous_portal_account_info = _o1
            _na.format_usage_window_block_guidance = _o2
            _na.format_nous_portal_entitlement_message = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
