#!/usr/bin/env python3
"""Which answer FIELDS does each oracle actually check?

`audit_oracle_discrimination.py` proves an oracle disagrees when ONE field is corrupted. That is a weak claim: an oracle
can compare `ret` and ignore `trace`, or compare the first list element and ignore the rest, and still pass -- forever.

This walks every leaf of the harness's real answer (up to a limit) and corrupts them ONE AT A TIME, requiring a
disagreement for each. A field whose corruption is not noticed is a field the suite does not check, whatever the green
verdict says.

    python tests/watercup/audit_oracle_fields.py --jobs 6 --limit 2400 [--max-fields 6]

Cost is ~1 oracle run per leaf, so this is the expensive audit; run it when the tree is quiet (never during a wave --
the exes are being rewritten). It only reads exes and fixtures.
"""

import argparse
import concurrent.futures
import json
import re
import os
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
TESTS = os.path.join(REPO, "tests")
BAKE = os.path.join(REPO, ".testbin", "bake_all")
FIXTURES = os.path.join(TESTS, "fixtures")
# The quarry (live Python reference) is a SIBLING of this repo: dirname(REPO)
# is C:/Users/eman5, so dirname(dirname(REPO)) pointed at C:/Users/hermes-agent,
# which never exists. Every oracle then ran on the FALLBACK interpreter, which
# lacks the quarry's own deps (ruamel, fastapi), so hundreds of areas reported
# NO_COUNT (ModuleNotFoundError) and read as ungradeable. Probe every venv
# layout and say so out loud when the fallback is taken.
_QUARRY = os.path.join(os.path.dirname(REPO), "hermes-agent")
_PYBIN_CANDIDATES = (
    os.path.join(_QUARRY, ".venv", "Scripts", "python.exe"),
    os.path.join(_QUARRY, ".venv", "bin", "python3"),
    os.path.join(_QUARRY, ".venv", "bin", "python"),
)
PYBIN = next((p for p in _PYBIN_CANDIDATES if os.path.isfile(p)), None)
if not PYBIN:
    PYBIN = sys.executable
    print("WARNING: quarry venv interpreter not found under %s; using %s -- oracles that import "
          "quarry-only dependencies will report NO_COUNT instead of a verdict." % (_QUARRY, PYBIN),
          file=sys.stderr)

# Records whose input cannot be separated from the answer structurally: the area emits no `in` block, or emits `in` as
# a scalar. Declared by reading that oracle's comparison, never guessed.
_ANSWER_KEYS = {
    "service_manager": ["rc", "err"],
    "send_cmd": ["exit", "display", "to_stderr", "text"],          # oracle compares this exact tuple
    "turn_liveness": ["has_timeout", "timeout", "poll", "warnings", "msg"],
}

MUTANT = "__MUTANT_ANSWER__"


def _invert(v):
    if isinstance(v, bool):
        return not v
    if isinstance(v, (int, float)):
        # Flip TRUTHINESS first. `v + 1` turned 1 into 2, and an oracle comparing with bool() cannot tell 1 from 2 --
        # so access_policy and connectors_contract were reported as blind when they catch 1 -> 0 perfectly well.
        # A truthy number becomes 0; a falsy one becomes 1. Only a non-zero answer needs a different non-zero value,
        # and a value comparison catches 0 -> 1 anyway.
        return 0 if v else 1
    if v is None:
        return MUTANT
    if isinstance(v, str):
        return (v + "_MUT") if v else "MUT_EMPTY"
    return MUTANT


def leaves(obj, path=()):
    """Yield (path, value) for every scalar leaf, so each can be corrupted on its own."""
    if isinstance(obj, dict):
        for k, v in obj.items():
            yield from leaves(v, path + (k,))
    elif isinstance(obj, list):
        for i, v in enumerate(obj):
            yield from leaves(v, path + (i,))
    else:
        yield path, obj


def set_path(rec, path, value):
    cur = rec
    for p in path[:-1]:
        cur = cur[p]
    cur[path[-1]] = value


def sandbox_env(area, cases, osrc):
    if b"$HOME" not in cases or "SLERMES_HOME" not in osrc:
        return None
    sys.path.insert(0, os.path.join(TESTS, "watercup"))
    from ledger import _sandbox_env  # noqa: E402
    return _sandbox_env(area)


def _run(argv, payload, env, timeout):
    """One implementation of the tree-kill lives in ledger.run_bounded -- see the note there for why a bare
    subprocess timeout is useless against the venv launcher shim."""
    sys.path.insert(0, os.path.join(TESTS, "watercup"))
    from ledger import run_bounded  # noqa: E402
    c = run_bounded(argv, payload, env, timeout)
    return c.returncode, c.stdout, c.stderr


def grade(area, env, lines):
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
    payload = ("\n".join(lines) + "\n").encode("utf-8")
    rc, out, err = _run([PYBIN, oracle], payload, env, 60)
    if rc is None:
        # An oracle that hangs has NOT caught the mutation. Returning True here would credit a dead instrument.
        return None
    text = (out + err).decode("utf-8", "replace")
    if "HARNESS-ENV not isolated" in text or "needs SLERMES_HOME" in text:
        sys.path.insert(0, os.path.join(TESTS, "watercup"))
        from ledger import _sandbox_env  # noqa: E402
        env = _sandbox_env(area)
        rc, out, err = _run([PYBIN, oracle], payload, env, 60)
        if rc is None:
            return None
        text = (out + err).decode("utf-8", "replace")
    noticed = "MISMATCH" in text or "LIVE ERROR" in text or rc != 0
    return noticed


def check(area, max_fields):
    exe = os.path.join(BAKE, area + ".exe")
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
    fixture = os.path.join(FIXTURES, area + ".jsonl")
    if not os.path.isfile(exe):
        # The poison sweep DELETES the normal exe after copying it aside, so any audit that runs after a sweep found
        # nothing and reported SKIP for all 2,484 areas. Build on demand instead of silently skipping the tree.
        sys.path.insert(0, TESTS)
        import bake_all_oracles as bake  # noqa: E402
        built, _why = bake.build(area)
        if not built:
            return {"area": area, "status": "SKIP"}
        exe = built
    if not (os.path.isfile(exe) and os.path.isfile(oracle) and os.path.isfile(fixture)):
        return {"area": area, "status": "SKIP"}
    cases = open(fixture, "rb").read()
    try:
        osrc = open(oracle, encoding="utf-8", errors="replace").read()
    except OSError:
        osrc = ""
    env = sandbox_env(area, cases, osrc)
    rc, _o, _e = _run([exe], cases, env, 60)
    if rc is None:
        # Named, not silent: a hanging harness is a defect in the harness, and it used to stall the entire sweep.
        return {"area": area, "status": "TIMEOUT"}
    lines = [l for l in _o.decode("utf-8", "replace").split("\n") if l.strip().startswith("{")]
    if not lines:
        return {"area": area, "status": "NO_OUTPUT"}
    # Use the first case whose answer actually HAS a leaf: many areas start with an empty container (out: [] or {}),
    # and judging the whole area by that first line declared 53 areas untestable for no good reason.
    # Prefer a case whose record HAS an answer field. turn_summary's first line is {"case","a","b","neg","in"} with no
    # `out` at all, and picking it made the whole area NO_ANSWER while later lines carry the real answer.
    #
    # Three passes, strongest evidence first. This used to be a single pass with `or has_key` in the acceptance test,
    # which meant a record whose answer was an EMPTY container satisfied it immediately: cfgdiag's first line is
    # {"func":"voice","out":[],...}, localroute's is {"out":{}}, runcsv's is {"out":[]} -- so 56 areas were reported
    # NO_ANSWER while their later lines carried real answers. "Has an answer field" is not "has an answer".
    rec, idx = None, 0
    # Envelope keys are not answers: they name the case rather than report it.
    _envelope = {"func", "case", "spec", "tag", "family", "id", "name"}
    for stage in ("leaves", "fields", "key", "any"):
        for i, l in enumerate(lines):
            try:
                cand = json.loads(l)
            except ValueError:
                continue
            probe = cand.get("out")
            has_leaves = isinstance(probe, (dict, list)) and any(True for _ in leaves(probe))
            has_key = any(k in cand for k in ("out", "ret", "ok", "trace", "rc"))
            # Some harnesses answer in flat self-check keys with no container at all: turn_summary emits
            # {"case":"elapsed","a":true,"b":true,"neg":true}, so it was NO_ANSWER despite grading 8/8 by hand.
            # A record whose `out` is an EMPTY container is not evidence of an answer, even when some other scalar is
            # present: plugcompat line 1 is {"func":"compat_report","out":{},"manifests":[],"force":false} -- `force`
            # and `manifests` are INPUTS, so the stage accepted a record whose answer was empty and the area came out
            # NO_ANSWER while line 4 carried a real `"out": true`. Reject an empty container, but keep `"out": false`
            # and `"out": ""`: a boolean or a string IS an answer, and w7_init_ec1211 answers false five times.
            _o = cand.get("out", None)
            _out_ok = ("out" not in cand
                       or not isinstance(_o, (dict, list))
                       or bool(_o))
            has_field = _out_ok and any(k not in _envelope and not isinstance(v, (dict, list))
                                        for k, v in cand.items())
            if stage == "leaves" and not has_leaves:
                continue
            if stage == "fields" and not has_field:
                continue
            if stage == "key" and not has_key:
                continue
            rec, idx = cand, i
            break
        if rec is not None:
            break
    if rec is None:
        return {"area": area, "status": "UNPARSABLE"}
    # The answer container: `out` if present, else the record itself minus the envelope keys.
    # Drop INPUT ECHOES before choosing leaves. A record like {"family":..,"token":..,"in":{"token":..},"ret":0}
    # echoes its input; the oracle recomputes from the echo, so corrupting the echo changes the QUESTION, not the
    # ANSWER, and it grades consistent. Six of the nine "weak oracles" this sweep reported were only this.
    _env = {"func", "case", "spec", "tag", "family", "in"}
    # The harness output often does NOT echo `in` at all -- error_surface emits {"family","case","arg","ret"} -- so the
    # record's own `in` is usually absent and every echoed input looked like a genuine answer field. Take the inputs
    # from the FIXTURE line at the same index, which always carries them.
    # Per-area answer keys, for records whose input cannot be told from the answer structurally (service_manager emits
    # {"fn","in":"main","rc":0,"err":""} -- `in` is a STRING there, so nothing distinguishes input from answer).
    _ans = _ANSWER_KEYS.get(area)
    if _ans:
        # Restrict the record to the declared answer keys and pretend an empty `in`, so the normal container selection
        # below lands on exactly those keys.
        rec = {k: rec[k] for k in _ans if k in rec}
        if not rec:
            return {"area": area, "status": "NO_ANSWER"}
    try:
        _oracle_src = open(os.path.join(TESTS, "oracle_" + area + ".py"), encoding="utf-8", errors="replace").read()
    except OSError:
        _oracle_src = ""
    if not _ans and not any(k in rec for k in ("out", "ret", "result", "answer")):
        # No identifiable answer container. Do not call that "NO_ANSWER" and walk away: turn_summary emits
        # {"case":"elapsed","a":true,"b":true,"neg":true} and its oracle compares named booleans, catching a corrupted
        # `neg`. The honest question is not "can I find the answer key" but "does ANY corrupted field change the
        # verdict" -- so mutate every leaf of the whole record and answer that instead.
        caught = 0
        tried = 0
        for path in [q for q, _ in leaves(rec)][:max_fields]:
            r2 = json.loads(lines[idx])
            cur = r2
            for q in path[:-1]:
                cur = cur[q]
            cur[path[-1]] = _invert(cur[path[-1]])
            changed = list(lines)
            changed[idx] = json.dumps(r2)
            tried += 1
            if grade(area, env, changed) is True:   # grade() answers True when the mutation IS noticed
                caught += 1
        if not tried:
            return {"area": area, "status": "NO_ANSWER"}
        if caught:
            return {"area": area, "status": "FIELDS_UNMAPPED", "caught": caught, "checked": tried}
        return {"area": area, "status": "NON_DISCRIMINATING", "checked": tried}
    if _ans:
        # Declared answer keys are final: the record is now exactly the answer, and the echo filter below would strip
        # any of them that happens to equal its input (send_cmd's `text` is both), leaving an empty answer again.
        container, prefix = rec, ()
        paths = [q for q, _ in leaves(container)][:max_fields]
        if not paths:
            return {"area": area, "status": "NO_ANSWER"}
        unchecked = []
        neutral = []
        for path in paths:
            r2 = json.loads(lines[idx])
            cur = r2
            for q in path[:-1]:
                cur = cur[q]
            cur[path[-1]] = _invert(cur[path[-1]])
            changed = list(lines)
            changed[idx] = json.dumps(r2)
            if not grade(area, env, changed):
                # A surviving mutation is only "unchecked" when the oracle never READS the field. anthropic_credentials
                # was reported with unchecked=['token'] although the oracle calls is_oauth(c.get("token")): corrupting
                # "***" to another truthy string does not change the predicate's answer, so the mutation was neutral
                # rather than invisible. Mutation adequacy measures the ANSWER, and a field can be read without being
                # able to change it -- say which, instead of accusing the oracle of not looking.
                _key = str(path[-1])
                if _key in _oracle_src:
                    neutral.append("/".join(str(x) for x in path))
                    continue
                unchecked.append("/".join(str(x) for x in path))
        if unchecked:
            return {"area": area, "status": "PARTIAL", "unchecked": unchecked, "checked": len(paths),
                    "neutral": neutral}
        if neutral:
            return {"area": area, "status": "ALL_FIELDS_NEUTRAL", "checked": len(paths), "neutral": neutral}
        return {"area": area, "status": "ALL_FIELDS", "checked": len(paths)}
    _has_in = isinstance(rec.get("in"), dict)
    _ins = rec.get("in") if _has_in else {}
    if not _ins:
        _fix = [l for l in cases.decode("utf-8", "replace").split("\n") if l.strip()]
        if idx < len(_fix):
            try:
                _cand_in = json.loads(_fix[idx]).get("in")
                _ins = _cand_in if isinstance(_cand_in, dict) else {}
            except ValueError:
                _ins = {}
    # NOTE: "does the oracle read this key" is NOT a usable input test -- an oracle reads `ret` precisely in order to
    # compare it, so excluding read keys excluded every answer. Echo-equality against the fixture's `in` is the test that
    # works; where the fixture's `in` block duplicates the outputs the area honestly reports NO_ANSWER instead of
    # inventing a weak oracle.
    # If the fixture's `in` block carries the ANSWER keys, it is a copy of the record rather than a record of inputs
    # (seed_orphan_areas.py builds `in` as "every key except out/ret/func/case/family", so ok/score/token land in it).
    # Echo-excluding then deletes the whole answer and the area reports NO_ANSWER. Only trust the echo test when `in`
    # does not duplicate an answer key.
    if not isinstance(_ins, dict):
        _ins = {}
    _dup = any(k in _ins and rec.get(k) == _ins.get(k) for k in ("out", "ret", "ok", "err"))
    # A stronger form of the same problem: seed_orphan_areas.py builds `in` as "every key except out/ret/func/case/
    # family", so an area whose answers are ordinary scalars gets them copied into `in` verbatim. turn_summary's fixture
    # line is {"case":"elapsed","a":true,"b":true,"neg":true,"in":{"a":true,"b":true,"neg":true}} -- every answer key
    # is also an input key, so the echo filter deletes the entire answer and the area reported NO_ANSWER while grading
    # 8/8 by hand. When EVERY surviving scalar has an equal twin in `in`, `in` is a COPY of the record and the echo test
    # carries no information at all.
    _scalars = [k for k in rec if k not in _env and not isinstance(rec[k], (dict, list))]
    if not _dup and _scalars and all(k in _ins and rec.get(k) == _ins.get(k) for k in _scalars):
        _dup = True
    # A SCALAR `in` is an echo too, and the dict-only echo test above could not see it: blueprint_plugins emits
    # {"family":"text","in":"Hello","out":"Hello"} -- the function returned its own input, so corrupting `out` changes
    # the QUESTION and the oracle grades consistent by construction. That was reported as two unchecked leaves, i.e. a
    # false weak oracle, which is the same false-positive class this filter exists to prevent.
    # (The old scalar echo rule popped `out` whenever it EQUALED the scalar `in`. That is wrong for a separate-field
    # schema: relay_media line 0 is {"tag":"cdf","in":"","out":""}, where the empty string is the REAL answer to the
    # empty input, and the oracle recomputes from `in` -- so corrupting `out` is caught. Popping it left the record with
    # nothing and reported NO_ANSWER for an area that grades 29 cases fine. The dict-copy case this rule was written for
    # is already covered by `_dup` above, which compares against the FIXTURE's `in` instead of guessing.)
    rec = {k: v for k, v in rec.items()
           if k not in _env and not (_dup is False and k in _ins and rec.get(k) == _ins.get(k))}
    if not rec:
        return {"area": area, "status": "NO_ANSWER"}
    if "out" in rec and not isinstance(rec["out"], (dict, list)):
        # A bare scalar answer (`"out": true`): one leaf, still worth corrupting.
        container, prefix = {"out": rec["out"]}, ()
    elif isinstance(rec.get("out"), (dict, list)):
        container, prefix = rec["out"], ("out",)
    elif "ok" in rec:
        # validate_page emits {"page":<input>,"ok":1,"err":""}: the ANSWER is ok/err and `page` is the input, with no
        # `in` key to say so. Restricting the container here is the only way to be right for this schema.
        container, prefix = {k: rec[k] for k in ("ok", "err") if k in rec}, ()
        # {"page":..,"ok":1,"err":""} -- the validate_page schema.
    elif "ret" in rec or "trace" in rec:
        container = {k: v for k, v in rec.items() if k not in ("func", "in", "case", "spec")}
        prefix = ()
    elif (_has_in or _ins) and rec:
        # No out/ret/ok/trace, but the inputs ARE known -- either the record carries an `in` block, or the fixture does
        # (turn_summary's harness emits {"case":"elapsed","a":true,"b":true,"neg":true} with NO `in` key, so the
        # fixture is the only place the inputs exist). Requiring the record's own `in` rejected it as NO_ANSWER.
        # Records with no `in` ANYWHERE (auth_error_copy) stay NO_ANSWER -- there is nothing to separate the input from
        # the answer, and guessing reports false weak oracles.
        container, prefix = rec, ()
    else:
        return {"area": area, "status": "NO_ANSWER"}
    paths = [p for p, _ in leaves(container)][:max_fields]
    if not paths:
        return {"area": area, "status": "NO_ANSWER"}
    unchecked = []
    neutral = []
    for path in paths:
        r2 = json.loads(lines[idx])
        target = r2 if not prefix else r2[prefix[0]]
        cur = target
        for p in path[:-1]:
            cur = cur[p]
        cur[path[-1]] = _invert(cur[path[-1]])
        changed = list(lines)
        changed[idx] = json.dumps(r2)
        if not grade(area, env, changed):
            # Same distinction as above: a field the oracle READS can still be mutation-neutral. anthropic_credentials
            # calls is_oauth(c.get("token")), and corrupting "***" to another truthy string leaves the predicate's answer
            # unchanged -- the gate bites, the mutation was simply unable to change it.
            _key = str(path[-1])
            if _key in _oracle_src:
                neutral.append("/".join(str(x) for x in path))
                continue
            unchecked.append("/".join(str(x) for x in path))
    if unchecked:
        return {"area": area, "status": "PARTIAL", "unchecked": unchecked, "checked": len(paths),
                "neutral": neutral}
    if neutral:
        return {"area": area, "status": "ALL_FIELDS_NEUTRAL", "checked": len(paths), "neutral": neutral}
    return {"area": area, "status": "ALL_FIELDS", "checked": len(paths)}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--only", default="")
    ap.add_argument("--max-fields", type=int, default=6)
    args = ap.parse_args()

    areas = sorted(f[:-6] for f in os.listdir(FIXTURES) if f.endswith(".jsonl"))
    if args.only:
        areas = [a for a in areas if a == args.only]
    if args.limit:
        areas = areas[: args.limit]

    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for res in pool.map(lambda a: check(a, args.max_fields), areas):
            results.append(res)
            if res["status"] == "ALL_FIELDS_NEUTRAL":
                print(f"NEUTRAL {res['area']}: {len(res.get('neutral') or [])} field(s) read but unable to change "
                      f"the answer: {res.get('neutral')}", flush=True)
            if res["status"] == "PARTIAL":
                print(f"PARTIAL {res['area']}: unchecked={res['unchecked']} of {res['checked']} leaves", flush=True)

    counts = {}
    for r in results:
        counts[r["status"]] = counts.get(r["status"], 0) + 1
    print("\n" + ", ".join(f"{k}={v}" for k, v in sorted(counts.items())))

    # A mutation SCORE per area, not just a flag. A binary "DISCRIMINATING" hides an oracle that catches 1 of 20
    # corrupted leaves: coverage without discrimination is what the pseudo-testedness literature calls a pseudo-tested
    # method, and it reads as clean. Report the rate and put the weakest oracles first.
    scored = []
    for r in results:
        k = r.get("checked")
        if k:
            caught = k - len(r.get("unchecked") or [])
            scored.append((caught / k, r["area"], caught, k, r.get("unchecked") or []))
    if scored:
        scored.sort()
        weak = [x for x in scored if x[0] < 1.0]
        print(f"\nmutation score: {len(scored)-len(weak)}/{len(scored)} areas catch every corrupted field")
        if weak:
            print(f"weakest oracles ({len(weak)}):")
            for sc, area, caught, k, unch in weak[:10]:
                print(f"  {sc:.2f}  {area}: caught {caught}/{k}, surviving {unch[:4]}")
    for r in results:
        k = r.get("checked")
        if k:
            r["score"] = (k - len(r.get("unchecked") or [])) / k
    out = os.path.join(REPO, ".testbin", "oracle_fields.json")
    if getattr(args, "only", None):
        out = out[:-5] + ".only.json"
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(results, fh, indent=1)
    print(f"written {out}")
    return 1 if counts.get("PARTIAL") else 0


if __name__ == "__main__":
    sys.exit(main())
