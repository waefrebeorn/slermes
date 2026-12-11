'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='RelayAdapter._apply_slack_thread_anchor'
    C_FN='cc531_slack_anchor_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _j, copy as _copy
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        _obj._platform_by_chat={'chat1': fx.get('platform')}
        _o1=getattr(mod.RelayAdapter,'_resolve_reply_to_for_send',None)
        if _o1 is not None: mod.RelayAdapter._resolve_reply_to_for_send=lambda self,cid,rt,md: fx.get('effective')
        _o2=getattr(mod,'_SLACK',None)
        if _o2 is not None: mod._SLACK='slack'
        _md=_copy.deepcopy(fx.get('metadata') or {})
        try:
            _r=_obj._apply_slack_thread_anchor('chat1', fx.get('reply_to'), _md)
            return f"{_r}|{_j.dumps(_md,sort_keys=True)}"
        finally:
            if _o1 is not None: mod.RelayAdapter._resolve_reply_to_for_send=_o1
            if _o2 is not None: mod._SLACK=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
