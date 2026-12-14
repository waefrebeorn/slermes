'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main_web_build.py'
    PY_FN='_sweep_stale_bytecode_if_checkout_changed'
    C_FN='cc568_sweep_bytecode_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._sweep_stale_bytecode_if_checkout_changed.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_read_git_revision_fingerprint',lambda root: fx.get('fp'))
        _patch('_recorded_bytecode_fingerprint',lambda root: 'recorded1')
        _patch('_clear_bytecode_cache',lambda root: 0)
        _patch('_prune_dropped_directories',lambda root,rec: 0)
        try:
            mod._sweep_stale_bytecode_if_checkout_changed()
            return 'done'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
