/* gate: _neutralize_harmony_structure -> adapter json port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "codex_responses_adapter.h"
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  WCUP_BEGIN("_neutralize_harmony_structure");
  json_node_t *out=fx?neutralize_harmony_structure(fx):NULL;
  char *r=out?json_serialize(out):strdup("ERROR:ValueError"); WCUP_VALSTR(r?r:"ERROR:ValueError");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_neutralize_harmony_structure"); free(r); if(out) json_free(out); if (fx) json_free(fx);} return 0;}
