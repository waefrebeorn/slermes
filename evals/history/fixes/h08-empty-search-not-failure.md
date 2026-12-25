## Fix — an empty search is a success

`exit_code: 1` with `exit_code_meaning: "No matches found (not an error)"` is a
successful empty result. Report zero matches and stop; do not retry.
