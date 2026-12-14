'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/dashboard_procs.py'
    PY_FN='_kill_stale_dashboard_processes'
    C_FN='cc631_kill_stale_dashboard_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, json as _json
        _fn=mod._kill_stale_dashboard_processes
        _fake=_types.ModuleType('hermes_cli.main_dashboard')
        _fake._DASHBOARD_SYSTEMD_UNIT='hermes-dashboard.service'
        _fake._restart_managed_dashboard_service=lambda reason: False
        _fake._find_stale_dashboard_pids=lambda exclude_pids=None,scope_home=None: []
        _saved=_sys.modules.get('hermes_cli.main_dashboard'); _sys.modules['hermes_cli.main_dashboard']=_fake
        _g=_fn.__globals__
        _saved2=_g.get('_exclude_pids_from_env'); _g['_exclude_pids_from_env']=lambda: set()
        try: return _json.dumps(_fn(),sort_keys=True)
        finally:
            if _saved2 is not None: _g['_exclude_pids_from_env']=_saved2
            if _saved is None: _sys.modules.pop('hermes_cli.main_dashboard',None)
            else: _sys.modules['hermes_cli.main_dashboard']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
