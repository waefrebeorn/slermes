'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_print_version_info'
    C_FN='cc471_print_version_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _cap={}
        _sf=getattr(mod,'_startup_fast',None)
        _o1=getattr(_sf,'print_fast_version_info',None) if _sf is not None else None
        if _o1 is not None: _sf.print_fast_version_info=lambda check_updates=True: _cap.update(check=check_updates)
        try:
            mod._print_version_info(check_updates=bool(fx.get('check')))
            return str(bool(_cap.get('check')))
        finally:
            if _o1 is not None: _sf.print_fast_version_info=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
