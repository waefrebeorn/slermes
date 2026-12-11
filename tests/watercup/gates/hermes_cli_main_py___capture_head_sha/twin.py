'''twin for batch425:_capture_head_sha.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd.py'
    PY_FN = '_capture_head_sha'
    C_FN = 'cc425_capture_head_sha_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = getattr(mod, 'run_git', None)
        def _fake(git_cmd, args, **kw):
            if fx.get('raises'):
                raise OSError('x')
            return _types.SimpleNamespace(stdout=fx.get('stdout') or '')
        try:
            _uc = __import__('hermes_cli.update_custody', fromlist=['run_git'])
            _o1 = getattr(_uc, 'run_git', None)
            _uc.run_git = _fake
        except Exception:
            _uc = None
        try:
            _r = mod._capture_head_sha('git', '.')
            return _r if _r is not None else 'None'
        finally:
            if _uc is not None and _o1 is not None:
                _uc.run_git = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
