'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_handle_health_detailed'
    C_FN='cc695_handle_health_detailed_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio, sys as _sys
        _fake_status=_types.ModuleType('gateway.status')
        _fake_status.read_runtime_status=lambda: {}
        _fake_status.parse_active_agents=lambda v: 0
        _fake_status.derive_gateway_busy=lambda **k: False
        _fake_status.derive_gateway_drainable=lambda **k: False
        _fake_status.normalize_updated_at=lambda v: None
        _fake_run=_types.ModuleType('gateway.run'); _fake_run._resolve_gateway_model=lambda: 'm1'
        _saved={}; 
        for _k,_v in [('gateway.status',_fake_status),('gateway.run',_fake_run)]:
            _saved[_k]=_sys.modules.get(_k); _sys.modules[_k]=_v
        _oldweb=getattr(mod,'web',None); _oldcrc=mod.__dict__.get('collect_runtime_readiness'); _oldver=mod.__dict__.get('_hermes_version')
        mod.web=_types.SimpleNamespace(json_response=lambda d: str(d.get('status'))+'|'+str(d.get('platform')))
        mod.__dict__['collect_runtime_readiness']=lambda **k: {'status':'ready'}
        mod.__dict__['_hermes_version']=lambda: '1.0'
        _self=_types.SimpleNamespace(_check_auth=lambda req: None,_api_server_status_payload=lambda heartbeat_at=None: {'metrics_today':{},'last_heartbeat':None},is_connected=True,_readiness_work_counts=lambda: (0,0,0))
        try: return str(_asyncio.run(mod.APIServerAdapter._handle_health_detailed(_self,_types.SimpleNamespace())))
        finally:
            mod.web=_oldweb; mod.__dict__['collect_runtime_readiness']=_oldcrc; mod.__dict__['_hermes_version']=_oldver
            for _k,_v in _saved.items():
                if _v is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
