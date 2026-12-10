'''twin for batch268:_mark_skip_upstream_prompt.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_git.py'
    PY_FN = '_mark_skip_upstream_prompt'
    C_FN = 'cc268_mark_skip_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, shutil as _shutil
        import hermes_constants as _hc
        _root = _pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/skipup268')
        if _root.exists():
            _shutil.rmtree(_root)
        _root.mkdir(parents=True, exist_ok=True)
        _marker = _root / '.skip_upstream_prompt'
        if fx.get('exists'):
            _marker.touch()
        _o1 = getattr(_hc, 'get_hermes_home', None)
        if _o1 is not None:
            _hc.get_hermes_home = lambda: _root
        try:
            if not fx.get('home_ok'):
                _hc.get_hermes_home = lambda: (_ for _ in ()).throw(RuntimeError('boom'))
            mod._mark_skip_upstream_prompt()
            return str(_marker.exists())
        finally:
            if _o1 is not None:
                _hc.get_hermes_home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
