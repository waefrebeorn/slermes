'''twin for hermes_cli/auth.py:_default_verify.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_device_flow.py'
    PY_FN = '_default_verify'
    C_FN = 'auth53_default_verify_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import sys as _sys
        from types import SimpleNamespace as _NS
        _df = _sys.modules['hermes_cli.auth_device_flow']
        import agent.ssl_verify as _sv
        _ob, _op = _sv.certifi_bundle_path, _sv.platform_ssl_context
        _opl = _sys.platform
        _ossl = _df.ssl.create_default_context
        _sv.certifi_bundle_path = lambda: fx.get('bundle')
        _sv.platform_ssl_context = lambda: _NS(cafile=fx.get('platform_cafile') or '')
        _sys.platform = 'darwin' if fx.get('platform_darwin') else 'linux'
        _df.ssl.create_default_context = lambda cafile=None, **k: _NS(cafile=cafile or '')
        try:
            return _df._default_verify()
        finally:
            _sv.certifi_bundle_path, _sv.platform_ssl_context = _ob, _op
            _sys.platform = _opl
            _df.ssl.create_default_context = _ossl

    def norm(self, c, result):
        if result is True:
            c.valstr('True')
        elif result is False:
            c.valstr('False')
        else:
            c.valstr('context:' + str(getattr(result, 'cafile', '') or ''))


_t = _Twin()
trace = _t.trace
run = _t.run
