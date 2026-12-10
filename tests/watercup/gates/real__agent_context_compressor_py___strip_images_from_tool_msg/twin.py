'''twin for batch332:_strip_images_from_tool_msg.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_strip_images_from_tool_msg'
    C_FN = 'cc332_strip_images_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types
        _o = {}
        _o['replace'] = getattr(mod, '_replace_image_parts', None)
        if _o['replace'] is not None:
            mod._replace_image_parts = lambda content, repl: _copy.deepcopy(fx.get('replaced_content')) if fx.get('replaced') else None
        class _Sub(mod.ContextCompressor):
            pass
        _orig_rewritten = getattr(mod, '_rewritten', None)
        def _rewritten_fn(msg, content):
            _new = dict(msg)
            _new['content'] = content
            _new.pop('api_content', None)
            return _new
        if _orig_rewritten is not None:
            mod._rewritten = _rewritten_fn
        try:
            _r = mod._strip_images_from_tool_msg(_copy.deepcopy(fx.get('msg')))
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            if _o.get('replace') is not None:
                mod._replace_image_parts = _o['replace']
            if _orig_rewritten is not None:
                mod._rewritten = _orig_rewritten

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
