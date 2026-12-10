'''twin for hermes_cli/nous_account.py:_no_paid_access_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/nous_account.py'
    PY_FN = '_no_paid_access_message'
    C_FN = 'nf67_no_paid_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        _a = fx.get('account') or {}
        _ai = _a.get('access_info')
        _acct = _NS(is_anonymous_tier=bool(_a.get('is_anonymous_tier')),
                    paid_service_access_info=_NS(**_ai) if isinstance(_ai, dict) else None)
        return mod._no_paid_access_message(_acct, fx.get('capability') or 'this feature',
                                           fx.get('billing_url') or 'https://portal.example.com/billing',
                                           in_chat=bool(fx.get('in_chat')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
