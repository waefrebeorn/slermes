'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth_model_picker.py'
    PY_FN='_save_model_choice'
    C_FN='cc755_save_model_choice_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _olds={}
        for _key,_attrs in [('hermes_cli.config',{'load_config':lambda: {},'save_config':lambda c: None}),('hermes_cli.observability.shared_metrics_setup',{'note_provider_setup_saved':lambda: None})]:
            _olds[_key]=_sys.modules.get(_key)
            _fake=_types.ModuleType(_key)
            for _an,_av in _attrs.items(): setattr(_fake,_an,_av)
            _sys.modules[_key]=_fake
        try:
            mod._save_model_choice('m1')
            return 'done'
        finally:
            for _key in _olds:
                if _olds[_key] is None: _sys.modules.pop(_key,None)
                else: _sys.modules[_key]=_olds[_key]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
