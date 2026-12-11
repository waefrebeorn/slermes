'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._release_platform_lock'
    C_FN='cc538_release_platform_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _Sub=type('_Sub',(mod.BasePlatformAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _obj=_Sub.__new__(_Sub)
        _obj._platform_lock_identity=fx.get('identity') if fx.get('has_identity') else None
        _obj._platform_lock_scope=fx.get('scope') or ''
        _cap={}
        _fake=_types.ModuleType('gateway.status_scoped_locks')
        def _rel(scope,identity): _cap['scope']=scope; _cap['identity']=identity
        _fake.release_scoped_lock=_rel
        _saved=_sys.modules.get('gateway.status_scoped_locks'); _sys.modules['gateway.status_scoped_locks']=_fake
        try:
            _obj._release_platform_lock()
            if not fx.get('has_identity'): return 'False'
            return f"{_cap.get('scope')}|{_cap.get('identity')}|{_obj._platform_lock_identity is None}"
        finally:
            if _saved is None: _sys.modules.pop('gateway.status_scoped_locks',None)
            else: _sys.modules['gateway.status_scoped_locks']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
