'''twin for hermes_cli/auth.py:_resolve_verify.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_device_flow.py'
    PY_FN = '_resolve_verify'
    C_FN = 'auth53_resolve_verify_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import sys as _sys
        import os as _os
        from types import SimpleNamespace as _NS
        import importlib as _il
        _df = _il.import_module('hermes_cli.auth_device_flow')
        _auth = _il.import_module('hermes_cli.auth')  # was _sys.modules[...] -> KeyError (never imported)
        _oif = _os.path.isfile
        _odv = _auth._default_verify
        _ossl = _df.ssl.create_default_context
        _envkeys = ('HERMES_CA_BUNDLE', 'SSL_CERT_FILE', 'REQUESTS_CA_BUNDLE')
        _saved = {k: _os.environ.get(k) for k in _envkeys}
        for k in _envkeys:
            _os.environ.pop(k, None)
        for k, v in (fx.get('env') or {}).items():
            if v is not None:
                _os.environ[k] = v
        _os.path.isfile = lambda p: bool(fx.get('ca_exists'))
        def _dv():
            if fx.get('default_kind') == 'context':
                return _NS(cafile=fx.get('default_cafile') or '')
            return True
        _auth._default_verify = _dv
        _df.ssl.create_default_context = lambda cafile=None, **k: _NS(cafile=cafile or '')
        try:
            return _df._resolve_verify(insecure=fx.get('insecure'), ca_bundle=fx.get('ca_bundle'), auth_state={'tls': {'insecure': fx.get('tls_insecure'), 'ca_bundle': fx.get('tls_ca')}} if ('tls_insecure' in fx or 'tls_ca' in fx) else (fx.get('auth_state') if 'auth_state' in fx else None))
        finally:
            _os.path.isfile = _oif
            _auth._default_verify = _odv
            _df.ssl.create_default_context = _ossl
            for k in _envkeys:
                if _saved[k] is None:
                    _os.environ.pop(k, None)
                else:
                    _os.environ[k] = _saved[k]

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
