'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_is_pid_ancestor_of_current_process'
    C_FN='cc470_is_pid_ancestor_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os
        _chain=list(fx.get('chain') or [])
        _state={'i':0}
        _saved_getpid=_os.getpid
        def _fake_getpid(): return _chain[0] if _chain else 0
        def _fake_parent(pid):
            _state['i']+=1
            return _chain[_state['i']] if _state['i'] < len(_chain) else None
        _o1=getattr(mod,'_get_parent_pid',None)
        _os.getpid=_fake_getpid
        if _o1 is not None: mod._get_parent_pid=_fake_parent
        try: return str(mod._is_pid_ancestor_of_current_process(int(fx.get('target_pid') or 0)))
        finally:
            _os.getpid=_saved_getpid
            if _o1 is not None: mod._get_parent_pid=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
