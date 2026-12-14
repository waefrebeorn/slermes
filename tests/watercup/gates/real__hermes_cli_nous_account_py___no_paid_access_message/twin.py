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
        # Build the REAL dataclasses: _is_anonymous_tier reads account_tier (a property),
        # so a stand-in namespace silently answers True and every fixture collapses to the
        # free-tier message (both fixtures cupped identically before this fix).
        _a = fx.get('account') or {}
        _ai = _a.get('access_info')
        _acct = mod.NousPortalAccountInfo(
            logged_in=bool(_a.get('logged_in')),
            source=_a.get('source') or 'error',
            fresh=bool(_a.get('fresh')),
            paid_service_access_info=(mod.NousPaidServiceAccessInfo(**_ai)
                                      if isinstance(_ai, dict) else None))
        return mod._no_paid_access_message(_acct, fx.get('capability') or 'this feature',
                                           fx.get('billing_url') or 'https://portal.example.com/billing',
                                           in_chat=bool(fx.get('in_chat')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
