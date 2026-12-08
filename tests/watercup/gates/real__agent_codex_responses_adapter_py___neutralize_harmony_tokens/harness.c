/* gate: _neutralize_harmony_tokens -> real port crx_neutralize_harmony_tokens. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *crx_neutralize_harmony_tokens(const char *arg);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ WCUP_BEGIN("_neutralize_harmony_tokens");
  char *r=crx_neutralize_harmony_tokens(strcmp(argv[i],"NULL")==0?NULL:argv[i]); WCUP_VALSTR(r?r:"");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_neutralize_harmony_tokens"); if (r) free(r);} return 0;}
