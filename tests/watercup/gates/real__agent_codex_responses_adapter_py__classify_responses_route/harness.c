/* gate: classify_responses_route -> adapter json port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "codex_responses_adapter.h"
static const char *jstr(json_t *fx, const char *k){ json_node_t *n=fx?json_object_get(fx,k):NULL; return (n&&n->type==JSON_STRING)?json_string_value(n):NULL; }
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  WCUP_BEGIN("classify_responses_route");
  json_node_t *o=classify_responses_route(jstr(fx,"provider"),jstr(fx,"base_url"),jstr(fx,"hostname"),jstr(fx,"lower"));
  char *r=o?json_serialize(o):strdup(""); WCUP_VALSTR(r?r:"");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("classify_responses_route"); free(r); if(o) json_free(o); if (fx) json_free(fx);} return 0;}
