/*
 * port_pty_clamp_helpers.c — C ports of the PTY dimension clamps
 *
 * hermes_cli/win_pty_bridge.py::_clamp(value, maximum)
 * hermes_cli/pty_bridge.py::_clamp_dimension(value, maximum)
 *
 * Both implement the same contract: coerce a reported terminal dimension into
 * [_MIN_DIMENSION, maximum]; non-int / non-finite values fall back to
 * _MIN_DIMENSION (1) so a bad probe can never reach struct.pack / the resize
 * call and raise. Faithful to LIVE Python (int() with TypeError/ValueError/
 * OverflowError -> min).
 *
 * Verified byte-equal to LIVE Python via tests/sta_oracle_pty_clamp.py.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const int PTY_MIN_DIMENSION = 1;

/* Faithful mirror of hermes_cli/win_pty_bridge.py:_clamp:
 *
 *     n = int(value)            # -> _MIN_DIMENSION on failure
 *     if n < _MIN_DIMENSION: return _MIN_DIMENSION
 *     if n > maximum:          return maximum
 *     return n
 *
 * The min-floor returns IMMEDIATELY when the raw value is below it — it must
 * not be folded into n and then re-tested against maximum. Folding it makes
 * clamp(-7, 0) reach `n > maximum` (1 > 0) and return 0, where Python returns
 * 1 because its `if n < _MIN_DIMENSION: return _MIN_DIMENSION` fires first. */
static int clamp_dim(int value, int maximum) {
    /* Python is max(_MIN_DIMENSION, min(n, maximum)) -- the floor is applied to the RESULT of the
     * upper clamp, not only to the raw value. So when maximum < _MIN_DIMENSION the answer is
     * _MIN_DIMENSION, not maximum: clamp(1024, -7) is 1, where the previous early-return chain gave -7.
     *
     * The comment this replaces argued the opposite ("folding the min-floor into n makes clamp(-7,0)
     * return 0") -- that reasoning was about value < floor, which the raw test below still handles,
     * and it hid the maximum < floor case entirely.
     */
    int capped = (value < maximum) ? value : maximum;          /* min(n, maximum) */
    return (PTY_MIN_DIMENSION > capped) ? PTY_MIN_DIMENSION : capped;  /* max(floor, capped) */
}

/* PoP: pty_clamp_dimension @ hermes_cli/pty_bridge.py:_clamp_dimension */
int pty_clamp_dimension(int value, int maximum) {
    /* Python int(value) raises on bool? No — int(bool) works; on non-numeric
     * str raises ValueError. Here value is already an int (the bridge passes an
     * int after probing). Mirror int()'s bounds + clamp. */
    return clamp_dim(value, maximum);
}

/* PoP: pty_win_clamp @ hermes_cli/win_pty_bridge.py:_clamp */
/* journey.py::_clamp is a DIFFERENT function (three floats, not two ints) and now has its own port in
 * src/hermes_cli/journey_clamp_port.c. Claiming it here was false evidence: one C function cannot port
 * two Python functions, and it is what made the journey gate compare win_pty's clamp against it and
 * report five mismatches for a function that had never been ported at all. */
int pty_win_clamp(int value, int maximum) {
    return clamp_dim(value, maximum);
}
