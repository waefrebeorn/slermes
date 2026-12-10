'''twin for batch274:_print_fts_optimize_available_notice.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_maint.py'
    PY_FN = '_print_fts_optimize_available_notice'
    C_FN = 'cc274_fts_notice_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, pathlib as _pl, shutil as _shutil, builtins as _bi, json as _j, copy as _copy
        _root = _pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/fts274')
        if _root.exists():
            _shutil.rmtree(_root)
        _root.mkdir(parents=True, exist_ok=True)
        _db = _root / 'state.db'
        if fx.get('db_present'):
            _db.write_bytes(b'x' * int(fx.get('db_size') or 0))
        _saved = {}
        def _install(name, **attrs):
            _saved[name] = _sys.modules.get(name)
            _m = _types.ModuleType(name)
            for _k, _v in attrs.items():
                setattr(_m, _k, _v)
            _sys.modules[name] = _m
            return _m
        def _load_config():
            if fx.get('config_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('config'))
        _install('hermes_cli.config', load_config=_load_config)
        _install('hermes_constants', get_hermes_home=lambda: _root)
        class _AdminUnsupported(Exception):
            pass
        _install('persistence.core.admin', AdminUnsupported=_AdminUnsupported)
        class _Admin:
            def fts_storage_notice(self):
                if fx.get('admin_raises'):
                    raise RuntimeError('boom')
                return _copy.deepcopy(fx.get('notice') or {})
        def _open_store_admin(scope):
            if fx.get('admin_unsupported'):
                return _AdminUnsupported()
            return _Admin()
        _install('persistence_assembly',
                 profile_scope=lambda home=None: 'SCOPE',
                 store_location=lambda scope: _db if fx.get('db_present') else None,
                 open_store_admin=_open_store_admin)
        _prints = []
        _op = _bi.print
        _bi.print = lambda *a, **k: _prints.append(' '.join(str(x) for x in a))
        try:
            mod._print_fts_optimize_available_notice()
            return _j.dumps(_prints, ensure_ascii=True)
        finally:
            _bi.print = _op
            for _n, _old in _saved.items():
                if _old is None:
                    _sys.modules.pop(_n, None)
                else:
                    _sys.modules[_n] = _old

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
