'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_install_tool_callbacks'
    C_FN='cc466_install_callbacks_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _self=mod.HermesCLI.__new__(mod.HermesCLI)
        _self._tool_callbacks_installed=bool(fx.get('already'))
        _saved={}
        for _n in ('set_sudo_password_callback','set_approval_callback','set_secret_capture_callback'):
            _saved[_n]=getattr(mod,_n,None)
            if _saved[_n] is not None: setattr(mod,_n,lambda cb: None)
        _vb=__import__('agent.vault_backends.unlock',fromlist=['set_unlock_prompt_callback'])
        _vs={}
        for _n in ('set_unlock_prompt_callback','set_save_login_prompt_callback','set_code_prompt_callback'):
            _vs[_n]=getattr(_vb,_n,None)
            if _vs[_n] is not None: setattr(_vb,_n,lambda cb: None)
        try:
            _self._install_tool_callbacks()
            return str(bool(getattr(_self,'_tool_callbacks_installed',False)))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)
            for _n,_v in _vs.items():
                if _v is not None: setattr(_vb,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
