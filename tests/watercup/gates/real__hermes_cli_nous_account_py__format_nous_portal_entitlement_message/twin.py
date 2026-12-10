"""twin for hermes_cli/nous_account.py:format_nous_portal_entitlement_message."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/nous_account.py'
    PY_FN = 'format_nous_portal_entitlement_message'
    C_FN = 'nf64_format_entitlement_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        _a = fx.get('account')
        if _a is None:
            acct = None
        else:
            _ai = _a.get('access_info')
            acct = _NS(
                is_anonymous_tier=bool(_a.get('is_anonymous_tier')),
                tool_gateway_entitled=bool(_a.get('tool_gateway_entitled')),
                tool_gateway_entitled_for=lambda cat: bool(_a.get('entitled_for')),
                logged_in=bool(_a.get('logged_in')),
                inference_credential_present=bool(_a.get('inference_credential_present')),
                paid_service_access=_a.get('paid_service_access'),
                error=_a.get('error'), fresh=bool(_a.get('fresh')),
                portal_base_url=_a.get('portal_base_url'),
                paid_service_access_info=_NS(**_ai) if isinstance(_ai, dict) else None)
        return mod.format_nous_portal_entitlement_message(
            acct, capability=fx.get('capability') or 'this feature',
            include_refresh_hint=fx.get('include_refresh_hint', True),
            coverage_category=fx.get('coverage_category'), in_chat=bool(fx.get('in_chat')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
