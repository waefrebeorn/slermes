'''twin for batch269:_log_only_write.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd.py'
    PY_FN = '_log_only_write'
    C_FN = 'cc269_log_only_write_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, pathlib as _pl, shutil as _shutil, json as _j
        import hermes_constants as _hc
        _root = _pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/logwrite269')
        if _root.exists():
            _shutil.rmtree(_root)
        _root.mkdir(parents=True, exist_ok=True)
        _writes = []
        class _Log:
            def write(self, text):
                if fx.get('log_fails'):
                    raise RuntimeError('boom')
                _writes.append(text)
            def flush(self):
                pass
        _old_out = _sys.stdout
        _fake_mod = _types.SimpleNamespace(sys=_types.SimpleNamespace(stdout=_types.SimpleNamespace(_log=(_Log() if fx.get('has_log') else None))))
        _o_m = getattr(mod, '_m', None)
        if _o_m is not None:
            mod._m = lambda: _fake_mod
        _o1 = getattr(_hc, 'get_default_hermes_root', None)
        if _o1 is not None:
            _hc.get_default_hermes_root = lambda: _root
        try:
            mod._log_only_write(fx.get('text') or '')
            _fb = _root / 'logs' / 'update.log'
            _fb_text = _fb.read_text(encoding='utf-8') if _fb.exists() else '<missing>'
            return f"{_j.dumps(_writes)}|{_fb_text}"
        finally:
            if _o_m is not None:
                mod._m = _o_m
            if _o1 is not None:
                _hc.get_default_hermes_root = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
