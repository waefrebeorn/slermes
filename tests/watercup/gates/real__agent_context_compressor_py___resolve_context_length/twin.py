'''twin for batch333:_resolve_context_length.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_resolve_context_length'
    C_FN = 'cc333_resolve_ctx_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        def _get_len(model, base_url=None, api_key=None, config_context_length=None, provider=None, custom_providers=None):
            _calls.append(['get_model_context_length', model, base_url or '', api_key or '', config_context_length, provider or ''])
            return int(fx.get('resolved') or 0)
        _o = {}
        _o['get'] = getattr(mod, 'get_model_context_length', None)
        _o['last'] = getattr(mod, 'last_defaulted_context_length', None)
        if _o['get'] is not None:
            mod.get_model_context_length = _get_len
        if _o['last'] is not None:
            mod.last_defaulted_context_length = lambda: int(fx.get('defaulted') or 0)
        class _Self(mod.ContextCompressor):
            def _effective_threshold_percent(self, ctx_len, base_percent):
                _calls.append(['effective_threshold', str(ctx_len), str(base_percent)])
                return fx.get('eff_percent')
            def _emit_init_summary_once(self):
                _calls.append(['emit_init_summary'])
        _self = _Self.__new__(_Self)
        _self._resolved_context_length = fx.get('cached')
        _self.model = fx.get('model') or ''
        _self.base_url = fx.get('base_url') or ''
        _self.api_key = fx.get('api_key') or ''
        _self._config_context_length = fx.get('cfg_len')
        _self.provider = fx.get('provider') or ''
        _self.custom_providers = None
        _self._base_threshold_percent = fx.get('base_percent')
        _self.threshold_percent = fx.get('prev_percent')
        try:
            _r = _self._resolve_context_length()
            return f"{_r}|{_j.dumps(_calls)}|{_self.threshold_percent}"
        finally:
            if _o.get('get') is not None:
                mod.get_model_context_length = _o['get']
            if _o.get('last') is not None:
                mod.last_defaulted_context_length = _o['last']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
