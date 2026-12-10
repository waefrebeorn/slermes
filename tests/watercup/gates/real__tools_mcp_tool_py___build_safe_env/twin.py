'''twin for batch91:_build_safe_env.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/mcp/transport.py'
    PY_FN = '_build_safe_env'
    C_FN = 'mc91_build_safe_env_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        import json as _j
        from types import SimpleNamespace as _NS
        import hermes_cli.env_loader as _el
        import terminal_backends.local_env_policy as _lep
        import agent.secret_scope as _ss
        import hermes_constants as _hc
        import agent.delegation_context as _dc
        _oe = dict(_os.environ)
        _saves = []
        def _patch(obj, name, val):
            _saves.append((obj, name, getattr(obj, name)))
            setattr(obj, name, val)
        _patch(_el, 'secret_source_names', lambda: list(fx.get('source_names') or []))
        _patch(_lep, 'hermes_consumed_credentials', lambda names: set(fx.get('withheld') or []))
        _patch(_ss, 'get_secret', lambda k: (fx.get('secrets') or {}).get(k))
        _patch(_hc, 'get_hermes_home', lambda: fx.get('hermes_home') or '')
        _patch(_dc, 'delegated_child_subprocess_env', lambda e: e)
        _os.environ.clear()
        _os.environ.update(fx.get('environ') or {})
        _uen = None
        if fx.get('user_env') is not None:
            _uen = {}
            for _k, _v in fx['user_env'].items():
                _uen[_k] = _NS(unset_ref=True) if _v.get('unset') else _v.get('value')
        try:
            _r = mod._build_safe_env(_uen)
            return _j.dumps(_r, sort_keys=True)
        finally:
            _os.environ.clear()
            _os.environ.update(_oe)
            for _o, _n, _v in reversed(_saves):
                setattr(_o, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
