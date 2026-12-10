'''twin for batch339:evict_stale_outbound_tool_images.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'evict_stale_outbound_tool_images'
    C_FN = 'cc339_evict_outbound_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        _idx_by_id = {id(m): i for i, m in enumerate(_msgs)}
        _o = {}
        for _n in ('_image_payload', 'outbound_image_retire_count', 'latched_retire_count', '_strip_images_from_tool_msg'):
            _o[_n] = getattr(mod, _n, None)
        if _o.get('_image_payload') is not None:
            def _payload(msg):
                _src = fx.get('sources') or []
                _i = _idx_by_id.get(id(msg), -1)
                return list(_src[_i]) if 0 <= _i < len(_src) else []
            mod._image_payload = _payload
        if _o.get('outbound_image_retire_count') is not None:
            mod.outbound_image_retire_count = lambda counts, reserved, carrier_bytes_newest_first=None, reserved_bytes=0, many_image_safe=False: int(fx.get('retire') or 0)
        if _o.get('latched_retire_count') is not None:
            mod.latched_retire_count = lambda retire, ids, retired_ids: int(fx.get('latched') or 0)
        if _o.get('_strip_images_from_tool_msg') is not None:
            def _strip2(msg):
                _src = fx.get('stripped') or []
                _i = _idx_by_id.get(id(msg), -1)
                return _copy.deepcopy(_src[_i]) if 0 <= _i < len(_src) else None
            mod._strip_images_from_tool_msg = _strip2
        try:
            _pruned = mod.evict_stale_outbound_tool_images(_msgs, set(fx.get('retired_ids') or []))
            return f"{_pruned}|{_j.dumps(_msgs, sort_keys=True)}"
        finally:
            for _n, _v in _o.items():
                if _v is not None:
                    setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
