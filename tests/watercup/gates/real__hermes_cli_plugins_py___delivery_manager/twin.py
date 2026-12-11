'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_delivery_manager'
    C_FN='cc462_delivery_manager_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _cap={'joined':0,'discover':0}
        _mgr=_types.SimpleNamespace(_discovered=bool(fx.get('discovered')),discover_and_load=lambda: _cap.update(discover=_cap['discover']+1))
        _o1=getattr(mod,'get_plugin_manager',None)
        if _o1 is not None: mod.get_plugin_manager=lambda: _mgr
        _o2=getattr(mod,'_join_background_discovery',None)
        def _join():
            _cap['joined']+=1; return bool(fx.get('joined'))
        if _o2 is not None: mod._join_background_discovery=_join
        _saved=getattr(mod,'_delivery_join_abandoned',False); mod._delivery_join_abandoned=False
        try:
            mod._delivery_manager()
            return f"{bool(_cap['joined'])}|{bool(_cap['discover'])}|{bool(mod._delivery_join_abandoned)}"
        finally:
            mod._delivery_join_abandoned=_saved
            if _o1 is not None: mod.get_plugin_manager=_o1
            if _o2 is not None: mod._join_background_discovery=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
