'''twin for batch393:_load_prefill_messages.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cli.py'
    PY_FN = '_load_prefill_messages'
    C_FN = 'cc393_load_prefill_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, io as _io
        from pathlib import Path as _RealPath
        class _FakePath:
            def __init__(self, p=''):
                self._p = str(p)
            def expanduser(self):
                return self
            def is_absolute(self):
                return bool(fx.get('is_absolute'))
            def exists(self):
                return bool(fx.get('exists'))
            def __truediv__(self, other):
                return _FakePath(self._p + '/' + str(other))
            def __str__(self):
                return self._p
            def __fspath__(self):
                return self._p
        _o1 = getattr(mod, 'Path', None)
        import types as _tj
        def _fake_load(f):
            if fx.get('raises'):
                raise ValueError('bad json')
            return _copy.deepcopy(fx.get('data'))
        _o2 = mod._load_prefill_messages.__globals__.get('json')
        mod._load_prefill_messages.__globals__['json'] = _tj.SimpleNamespace(load=_fake_load)
        _real_load = None
        if _o1 is not None:
            mod._load_prefill_messages.__globals__['Path'] = _FakePath
        _o3 = mod._load_prefill_messages.__globals__.get('open')
        mod._load_prefill_messages.__globals__['open'] = lambda path, *a, **kw: _io.StringIO('[]')
        _self = mod.HermesCLI.__new__(mod.HermesCLI)
        _self._hermes_home = _RealPath(fx.get('hermes_home') or '')
        _bd = fx.get('base_dir')
        try:
            _r = mod._load_prefill_messages(fx.get('file_path') or '', _FakePath(_bd or fx.get('hermes_home') or ''))
            return _j.dumps(_r, sort_keys=True)
        finally:
            if _o1 is not None:
                mod._load_prefill_messages.__globals__['Path'] = _o1
            if _o3 is not None:
                mod._load_prefill_messages.__globals__['open'] = _o3
            elif 'open' in mod.__dict__:
                mod._load_prefill_messages.__globals__.pop('open', None)
            if _o2 is not None:
                mod._load_prefill_messages.__globals__['json'] = _o2
            elif 'json' in mod.__dict__:
                mod._load_prefill_messages.__globals__.pop('json', None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
