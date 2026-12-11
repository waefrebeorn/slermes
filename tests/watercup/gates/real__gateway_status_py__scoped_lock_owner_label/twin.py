'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='scoped_lock_owner_label'
    C_FN='cc458_scoped_owner_label_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_profile_label_for_home',None)
        if _o1 is not None: mod._profile_label_for_home=lambda h: fx.get('label')
        _fields={}
        if fx.get('is_dict'):
            _fields={'profile': fx.get('profile'), 'hermes_home': fx.get('home')}
        _rec=_fields if fx.get('is_dict') else None
        try:
            _r=mod.scoped_lock_owner_label(_rec); return _r if _r is not None else 'None'
        finally:
            if _o1 is not None: mod._profile_label_for_home=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
