'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='generate_systemd_unit'
    C_FN='cc630_generate_systemd_unit_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _launch=_types.ModuleType('hermes_cli._launchers')
        def _inst(root,*args,**kw):
            if kw.get('module')=='gateway.cgroup_cleanup': return str(fx.get('cleanup'))
            if kw.get('module')=='gateway.systemd_stop_mark': return str(fx.get('stop_mark'))
            return str(fx.get('start'))
        _launch.installation_command=_inst
        _savedL=_sys.modules.get('hermes_cli._launchers'); _sys.modules['hermes_cli._launchers']=_launch
        _bund=_types.ModuleType('hermes_cli.gateway_bundled_env')
        _bund.systemd_bundled_env_block=lambda path: ''
        _savedB=_sys.modules.get('hermes_cli.gateway_bundled_env'); _sys.modules['hermes_cli.gateway_bundled_env']=_bund
        class _HP:
            def resolve(self): return _pl.PurePosixPath(str(fx.get('home')))
        _realPath=_pl.Path
        class _FakePath(_realPath):
            @classmethod
            def home(cls): return _pl.PurePosixPath('/home/u')
        _g=mod.generate_systemd_unit.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('get_python_path',lambda: 'py')
        _patch('_stable_service_working_dir',lambda: str(fx.get('wd')))
        _patch('_build_service_path_dirs',lambda: [])
        _patch('_append_node_dir_for_service',lambda entries,*a,**k: None)
        _patch('resolve_systemd_timeout_stop_sec',lambda a,b: int(fx.get('timeout') or 0))
        _patch('_get_restart_drain_timeout',lambda: 1.0)
        _patch('_get_cron_drain_timeout',lambda: 1.0)
        _patch('get_hermes_home',lambda: _HP())
        _patch('_profile_arg',lambda home: '')
        _patch('Path',_FakePath)
        _patch('_ld_library_path_line',lambda system=False,**k: '')
        _patch('_systemd_watchdog_seconds',lambda home: 0)
        _patch('_build_user_local_paths',lambda user_home,entries: [])
        _patch('_build_wsl_interop_paths',lambda entries: [])
        _patch('_systemd_command',lambda cmd: cmd)
        _patch('get_systemd_unit_path',lambda system=False: _pl.PurePosixPath('/unit'))
        try: return mod.generate_systemd_unit(system=False)
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v
            if _savedL is None: _sys.modules.pop('hermes_cli._launchers',None)
            else: _sys.modules['hermes_cli._launchers']=_savedL
            if _savedB is None: _sys.modules.pop('hermes_cli.gateway_bundled_env',None)
            else: _sys.modules['hermes_cli.gateway_bundled_env']=_savedB

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
