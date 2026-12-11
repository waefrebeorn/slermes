'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_login_nous'
    C_FN='cc769_login_nous_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, contextlib as _cl
        _olds={}; _old_sentinel=object()
        for _k,_v in [('_offer_shared_nous_import',lambda t: {'access_token':'t','portal_base_url':'https://p','inference_base_url':'https://i','client_id':'cid','scope':'s'}),('drain',lambda: []),('_pick_nous_model_after_login',lambda s,u: None),('_nous_device_code_login',lambda **k: {'access_token':'t'}),('_auth_store_lock',lambda *a,**k: _cl.nullcontext()),('_load_auth_store',lambda *a,**k: {}),('_save_active_provider_state',lambda *a,**k: None),('_save_model_choice',lambda *a,**k: None),('_sync_nous_pool_from_auth_store',lambda *a,**k: None),('_update_config_for_provider',lambda *a,**k: None),('_write_shared_nous_state',lambda *a,**k: None),('format_auth_error',lambda e: str(e))]:
            _g=mod._login_nous.__globals__; _olds[_k]=_g.get(_k,_old_sentinel); _g[_k]=_v; mod.__dict__[_k]=_v
        import sys as _sys2, types as _types2
        _realmod=__import__('importlib').import_module('hermes_cli.auth')
        _realolds={}
        if _realmod is not None and _realmod is not mod:
            for _k in list(_olds.keys()):
                _realolds[_k]=_realmod.__dict__.get(_k); _realmod.__dict__[_k]=mod.__dict__.get(_k)
        _k2='hermes_cli.anon_auth'; _oldm2=_sys2.modules.get(_k2)
        _fake2=_types2.ModuleType(_k2); _importlib2=__import__('importlib'); _real2=_importlib2.import_module(_k2); _fake2.__dict__.update(_real2.__dict__); _fake2.settle_after_upgrade=lambda s: None
        _sys2.modules[_k2]=_fake2
        try:
            mod._login_nous(_types.SimpleNamespace(),_types.SimpleNamespace(client_id='cid'))
            return 'done'
        finally:
            if _oldm2 is None: _sys2.modules.pop(_k2,None)
            else: _sys2.modules[_k2]=_oldm2
            if _realmod is not None and _realmod is not mod:
                for _k in _realolds: _realmod.__dict__[_k]=_realolds[_k]
            _g=mod._login_nous.__globals__
            for _k in _olds:
                if _olds[_k] is _old_sentinel: _g.pop(_k,None)
                else: _g[_k]=_olds[_k]
                mod.__dict__[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
