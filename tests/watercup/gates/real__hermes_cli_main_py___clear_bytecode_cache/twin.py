'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_clear_bytecode_cache'
    C_FN='cc643_clear_bytecode_cache_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, pathlib as _pl
        _g=mod._clear_bytecode_cache.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        def _walk(root):
            yield ('/r', ['__pycache__'], [])
            yield ('/r/__pycache__', [], [])
        _fakeos=_types.SimpleNamespace(walk=_walk,path=_types.SimpleNamespace(basename=lambda p: str(p).replace(chr(92),'/').split('/')[-1]))
        _patch('os',_fakeos)
        _patch('shutil',_types.SimpleNamespace(rmtree=lambda p: None))
        try: return str(mod._clear_bytecode_cache(_pl.PurePosixPath('/r')))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
