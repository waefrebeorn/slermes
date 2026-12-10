'''twin for batch146:_billing_block_dict.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_billing_block_dict'
    C_FN = 'cc146_billing_block_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        import agent.billing_links as _bl
        _o1 = _bl.build_billing_block
        def _fake(provider=None, base_url='', model=None, message=''):
            if fx.get('raises'):
                raise RuntimeError('boom')
            _b = fx.get('block')
            return _types.SimpleNamespace(to_dict=lambda: _copy.deepcopy(_b))
        _bl.build_billing_block = _fake
        try:
            _r = mod._billing_block_dict('nous', 'https://x', 'm', fx.get('message') or '',
                                         unverified=bool(fx.get('unverified')))
            return 'None' if _r is None else _j.dumps(_r, sort_keys=True)
        finally:
            _bl.build_billing_block = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
