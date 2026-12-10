'''twin for batch196:_verify_checksums_signature.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_verify_checksums_signature'
    C_FN = 'cc196_verify_sig_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, pathlib as _pl, tempfile, shutil as _sh
        _root = _pl.Path(tempfile.mkdtemp())
        if fx.get('sig_exists'):
            (_root / 'checksums.txt.asc').write_text('sig', encoding='utf-8')
        if fx.get('pubkey_exists'):
            (_root / 'public-key.asc').write_text('key', encoding='utf-8')
        (_root / 'checksums.txt').write_text('sum', encoding='utf-8')
        _o1 = _sh.which
        _o2 = mod._run
        _sh.which = lambda name: fx.get('gpg')
        _calls = [0]
        def _run(argv, timeout=None, **kw):
            _calls[0] += 1
            _rc = int(fx.get('import_rc') or 0) if _calls[0] == 1 else int(fx.get('verify_rc') or 0)
            return _types.SimpleNamespace(returncode=_rc, stdout=b'', stderr=b'err')
        mod._run = _run
        try:
            _r = mod._verify_checksums_signature(_root, _root / 'checksums.txt')
            return str(_r)
        except RuntimeError:
            return 'ERROR:RuntimeError'
        finally:
            _sh.which = _o1
            mod._run = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
