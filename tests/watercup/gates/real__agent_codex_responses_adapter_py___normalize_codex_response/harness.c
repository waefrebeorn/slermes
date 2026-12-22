/* gate: _normalize_codex_response -> adapter json port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "codex_responses_adapter.h"
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *resp=fx?json_object_get(fx,"response"):NULL;
  json_node_t *ikn=fx?json_object_get(fx,"issuer_kind"):NULL;
  json_node_t *imn=fx?json_object_get(fx,"issuer_model"):NULL;
  const char *ik=(ikn&&ikn->type==JSON_STRING)?json_string_value(ikn):NULL;
  const char *im=(imn&&imn->type==JSON_STRING)?json_string_value(imn):NULL;
  int rec=fx?json_get_bool(fx,"recover",true):1;
  WCUP_BEGIN("_normalize_codex_response");
  json_node_t *out=normalize_codex_response(resp,ik,im,rec);
  char *r=out?json_serialize(out):strdup("ERROR:RuntimeError"); WCUP_VALSTR(r?r:"ERROR:RuntimeError");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_normalize_codex_response"); free(r); if(out) json_free(out); if (fx) json_free(fx);} return 0;}
