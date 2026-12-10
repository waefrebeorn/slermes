'''twin for hermes_cli/nous_account.py:_error_info.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/nous_account.py'
    PY_FN = '_error_info'
    C_FN = 'nf67_error_info_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from hermes_cli.nous_billing import BillingLookupFailure as _BLF
        _r = mod._error_info(error=fx.get('error'), logged_in=bool(fx.get('logged_in')),
                             failure=getattr(_BLF, fx.get('failure') or 'AUTH_REJECTED'),
                             portal_base_url=fx.get('portal_base_url'),
                             raw_account=fx.get('raw_account'), account_tier=fx.get('account_tier'))
        return {"logged_in": _r.logged_in, "source": _r.source.value if hasattr(_r.source, 'value') else str(_r.source),
                "fresh": _r.fresh, "portal_base_url": _r.portal_base_url, "error": _r.error,
                "account_tier": _r.account_tier, "failure": _r.failure.value}

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
