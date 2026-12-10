'''twin for hermes_cli/auth.py:format_auth_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = 'format_auth_error'
    C_FN = 'auth52_format_auth_error_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys
        from hermes_cli.auth_constants import AuthError as _AE
        if fx.get('is_auth_error'):
            err = _AE(fx.get('message') or '', provider=fx.get('provider') or '', code=fx.get('code'), relogin_required=bool(fx.get('relogin_required')))
        else:
            err = RuntimeError(fx.get('message') or '')
        _orig_rl = mod.is_rate_limited_auth_error
        _orig_fmt = getattr(mod, '_format_nous_entitlement_auth_error', None)
        _hc = _sys.modules.get('hermes_constants')
        _orig_sel = getattr(_hc, 'profile_cli_selector', None) if _hc else None
        mod.is_rate_limited_auth_error = lambda e: bool(fx.get('rate_limited'))
        def _fmt(e, _fx=fx):
            v = _fx.get('nous_entitlement')
            return v if v is not None else f"{e} Check credits or billing in Nous Portal, then retry."
        mod._format_nous_entitlement_auth_error = _fmt
        if _hc is not None:
            _hc.profile_cli_selector = lambda: fx.get('selector') or ''
        try:
            return mod.format_auth_error(err)
        finally:
            mod.is_rate_limited_auth_error = _orig_rl
            if _orig_fmt is not None:
                mod._format_nous_entitlement_auth_error = _orig_fmt
            if _hc is not None and _orig_sel is not None:
                _hc.profile_cli_selector = _orig_sel

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
