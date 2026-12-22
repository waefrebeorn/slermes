/* gate: _preflight_codex_api_kwargs -> adapter json port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "codex_responses_adapter.h"
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *req=fx?json_object_get(fx,"req"):NULL;
  int allow=fx?json_get_bool(fx,"allow_stream",false):0;
  int drop=fx?json_get_bool(fx,"drop",false):0;
  int san=fx?json_get_bool(fx,"sanitize",false):0;
  char ebuf[512]; ebuf[0]='\0';
  WCUP_BEGIN("_preflight_codex_api_kwargs");
  json_node_t *out=preflight_codex_api_kwargs(req,allow,drop,san,ebuf,sizeof(ebuf));
  char *r=out?json_serialize(out):strdup("ERROR:ValueError"); WCUP_VALSTR(r?r:"ERROR:ValueError");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_preflight_codex_api_kwargs"); free(r); if(out) json_free(out); if (fx) json_free(fx);} return 0;}
