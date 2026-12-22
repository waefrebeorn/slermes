#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
char *msf_model_flow_azure_foundry(const struct json_t *fx);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  WCUP_BEGIN("_model_flow_azure_foundry");
  char *r=fx?msf_model_flow_azure_foundry(fx):NULL; WCUP_VALSTR(r?r:"ERROR:IndexError"); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_model_flow_azure_foundry"); if (fx) json_free(fx);} return 0;}
