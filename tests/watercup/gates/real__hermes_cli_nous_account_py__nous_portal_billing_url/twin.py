'''twin for hermes_cli/nous_account.py:nous_portal_billing_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/nous_account.py'
    PY_FN = 'nous_portal_billing_url'
    C_FN = 'nf65_billing_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        _acct = None if fx.get('account_null') else _NS(portal_base_url=fx.get('portal_base_url'), org_slug=fx.get('org_slug'))
        return mod.nous_portal_billing_url(_acct)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
