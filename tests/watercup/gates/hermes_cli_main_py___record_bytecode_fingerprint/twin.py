'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main_web_build.py'
    PY_FN='_record_bytecode_fingerprint'
    C_FN='cc482_record_fp_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_read_git_revision_fingerprint',None)
        if _o1 is not None: mod._read_git_revision_fingerprint=lambda root: fx.get('fp')
        import pathlib as _pl
        _cap={'written':False}
        class _P(_pl.Path):
            def write_text(self,data,encoding=None):
                if fx.get('write_raises'): raise OSError('x')
                _cap['written']=True; return len(data)
            def replace(self,target): pass
        _root=_P('C:/proj')
        _o2=getattr(mod,'PROJECT_ROOT',None)
        if _o2 is not None: mod.PROJECT_ROOT=_root
        try:
            mod._record_bytecode_fingerprint()
            return f"{fx.get('fp') or ''}|{_cap['written']}"
        finally:
            if _o1 is not None: mod._read_git_revision_fingerprint=_o1
            if _o2 is not None: mod.PROJECT_ROOT=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
