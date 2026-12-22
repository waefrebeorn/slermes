#ifndef NOC_W5_SLERMESYAML_F6B6A1_H
#define NOC_W5_SLERMESYAML_F6B6A1_H

#include "slermes_json.h"

/* C port of the policy scalars + scalar emitter of slermes_yaml.py.
 * All exported symbols are slermesyaml_-prefixed.
 * Returned char* values are malloc'd and caller-owned (free()). */

/* _Yaml11Resolver.processing_version -> [1, 1]. */
json_t *slermesyaml_processing_version(void);

/* ROUNDTRIP_YAML_WIDTH (2**31 - 1): the anti-fold emitter width. */
long long slermesyaml_roundtrip_width(void);

/* safe_dump of ONE JSON scalar (null / bool / number / string), using the
 * module's YAML 1.1 safe dumper (single-line, no line folding). */
char *slermesyaml_safe_dump_scalar(json_t *v);

#endif /* NOC_W5_SLERMESYAML_F6B6A1_H */
