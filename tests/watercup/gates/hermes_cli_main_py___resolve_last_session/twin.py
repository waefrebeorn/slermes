'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_resolve_last_session'
    C_FN='cc474_resolve_last_session_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import contextlib as _cl
        class _DB:
            def search_sessions(self,source=None,limit=1,workspace_key=None,skip_launch_stubs=False):
                _src=fx.get('ws_sessions') if workspace_key else fx.get('global_sessions')
                return [{'id': _x} for _x in (_src or [])]
        _o1=getattr(mod,'_session_db',None)
        if _o1 is not None: mod._session_db=lambda: _cl.contextmanager(lambda: (yield _DB()))()
        _o2=getattr(mod,'_resolve_workspace_key',None)
        if _o2 is not None: mod._resolve_workspace_key=lambda: fx.get('ws_key')
        try:
            _r=mod._resolve_last_session('tui'); return _r if _r is not None else 'None'
        finally:
            if _o1 is not None: mod._session_db=_o1
            if _o2 is not None: mod._resolve_workspace_key=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
