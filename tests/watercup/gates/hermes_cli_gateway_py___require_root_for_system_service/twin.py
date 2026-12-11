'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_require_root_for_system_service'
    C_FN='cc455_require_root_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os
        _had=hasattr(_os,'geteuid'); _saved=getattr(_os,'geteuid',None)
        _os.geteuid=lambda: int(fx.get('euid') or 0)
        try:
            mod._require_root_for_system_service(fx.get('action') or ''); return 'None'
        except Exception as _e: return f"RAISED:{_e}"
        finally:
            if _had: _os.geteuid=_saved
            else:
                try: del _os.geteuid
                except Exception: pass

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
