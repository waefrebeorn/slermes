/* gate: _classify_responses_issuer -> adapter port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "codex_responses_adapter.h"
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *ekn=fx?json_object_get(fx,"endpoint_kind"):NULL;
  json_node_t *bun=fx?json_object_get(fx,"base_url"):NULL;
  const char *ek=(ekn&&ekn->type==JSON_STRING)?json_string_value(ekn):NULL;
  const char *bu=(bun&&bun->type==JSON_STRING)?json_string_value(bun):NULL;
  int xai=fx?json_get_bool(fx,"is_xai",false):0;
  int codex=fx?json_get_bool(fx,"is_codex",false):0;
  WCUP_BEGIN("_classify_responses_issuer");
  const char *r=classify_responses_issuer(xai,ek,codex,bu); WCUP_VALSTR(r?r:"");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_classify_responses_issuer"); if (fx) json_free(fx);} return 0;}
