'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_has_any_provider_configured'
    C_FN='cc654_has_any_provider_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, os as _os, pathlib as _pl
        _cfg=_types.ModuleType('hermes_cli.config')
        _cfg.DEFAULT_CONFIG={'model': 'x'}
        _cfg.load_config=lambda: {'model': 'x'}
        _cfg.get_env_path=lambda: _pl.PurePosixPath('/x/.env')
        _cfg.get_hermes_home=lambda: _pl.PurePosixPath('/x')
        _auth=_types.ModuleType('hermes_cli.auth')
        _auth.PROVIDER_REGISTRY={}
        _auth.get_auth_status=lambda pid: {}
        _anon=_types.ModuleType('hermes_cli.anon_auth')
        _anon.own_trial_active=lambda strict=False: False
        _mods={}
        for _n,_m in (('hermes_cli.config',_cfg),('hermes_cli.auth',_auth),('hermes_cli.anon_auth',_anon)):
            _mods[_n]=_sys.modules.get(_n); _sys.modules[_n]=_m
        _fn=mod._has_any_provider_configured; _g=_fn.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        if _g.get('_dotenv_has_provider_key') is not None: _patch('_dotenv_has_provider_key',lambda path,vars: False)
        if _g.get('_auth_store_logged_in') is not None: _patch('_auth_store_logged_in',lambda *a,**k: False)
        _env_saved={}
        for _v in ('OPENROUTER_API_KEY','OPENAI_API_KEY','ANTHROPIC_API_KEY','ANTHROPIC_TOKEN','OPENAI_BASE_URL'):
            _env_saved[_v]=_os.environ.pop(_v,None)
        try: return str(_fn())
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v
            for _n,_v in _mods.items():
                if _v is None: _sys.modules.pop(_n,None)
                else: _sys.modules[_n]=_v
            for _k,_v in _env_saved.items():
                if _v is not None: _os.environ[_k]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
