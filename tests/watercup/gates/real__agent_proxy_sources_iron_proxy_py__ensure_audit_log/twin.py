'''twin for batch197:ensure_audit_log.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = 'ensure_audit_log'
    C_FN = 'cc197_ensure_audit_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        _o1 = mod._open_private_append
        import os as _os, tempfile as _tf
        def _open(path, strict_chmod=False):
            if fx.get('open_raises'):
                raise OSError('denied')
            _fd, _tmpname = _tf.mkstemp()
            return _fd
        mod._open_private_append = _open
        try:
            mod.ensure_audit_log(_pl.Path('audit.log'))
            return 'ok'
        except RuntimeError:
            return 'ERROR:RuntimeError'
        finally:
            mod._open_private_append = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
