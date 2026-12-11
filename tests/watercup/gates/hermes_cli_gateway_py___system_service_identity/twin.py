'''twin for batch421:_system_service_identity.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_system_service_identity'
    C_FN = 'cc421_system_identity_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, sys as _sys, types as _types
        _o_environ = dict(_os.environ)
        for _k, _v in [('SUDO_USER', fx.get('sudo_user')), ('USER', fx.get('user')), ('LOGNAME', fx.get('logname'))]:
            if _v is not None:
                _os.environ[_k] = _v
            else:
                _os.environ.pop(_k, None)
        _fake_pwd = _types.ModuleType('pwd')
        _fake_pwd.getpwnam = lambda name: (_ for _ in ()).throw(KeyError(name)) if fx.get('unknown') else _types.SimpleNamespace(pw_gid=int(fx.get('pw_gid') or 0), pw_dir=fx.get('pw_dir') or '', pw_uid=int(fx.get('pw_uid') or 0))
        _fake_grp = _types.ModuleType('grp')
        _fake_grp.getgrgid = lambda gid: _types.SimpleNamespace(gr_name=fx.get('gr_name') or '')
        _fake_gp = _types.ModuleType('getpass')
        _fake_gp.getuser = lambda: fx.get('getuser') or ''
        _saved = {}
        for _nm, _fake in [('pwd', _fake_pwd), ('grp', _fake_grp), ('getpass', _fake_gp)]:
            _saved[_nm] = _sys.modules.get(_nm)
            _sys.modules[_nm] = _fake
        _o_pw = getattr(mod, 'print_warning', None)
        _o_pi = getattr(mod, 'print_info', None)
        if _o_pw is not None:
            mod.print_warning = lambda *a, **kw: None
        if _o_pi is not None:
            mod.print_info = lambda *a, **kw: None
        try:
            _r = mod._system_service_identity(fx.get('run_as_user'))
            return str(_r)
        except ValueError as _e:
            return f"RAISED:{_e}"
        finally:
            _os.environ.clear(); _os.environ.update(_o_environ)
            for _nm, _v in _saved.items():
                if _v is None:
                    _sys.modules.pop(_nm, None)
                else:
                    _sys.modules[_nm] = _v
            if _o_pw is not None:
                mod.print_warning = _o_pw
            if _o_pi is not None:
                mod.print_info = _o_pi

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
