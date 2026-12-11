'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_re_register_config_hooks_after_force'
    C_FN='cc850_re_register_config_hooks_after_force_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _olds={}
        for _k in ['agent.shell_hooks','agent.outbound_webhooks']:
            _olds[_k]=_sys.modules.get(_k)
            _fake=_types.ModuleType(_k); _fake.re_register_config_hooks=lambda: None
            _sys.modules[_k]=_fake
            _parent=_sys.modules.get('agent')
            if _parent is not None:
                _olds[_k+'@attr']=getattr(_parent,_k.rsplit('.',1)[1],None); setattr(_parent,_k.rsplit('.',1)[1],_fake)
        try:
            mod.PluginManager._re_register_config_hooks_after_force(_types.SimpleNamespace())
            return 'done'
        finally:
            for _k in ['agent.shell_hooks','agent.outbound_webhooks']:
                if _olds[_k] is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_olds[_k]
                _parent=_sys.modules.get('agent')
                if _parent is not None: setattr(_parent,_k.rsplit('.',1)[1],_olds[_k+'@attr'])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
