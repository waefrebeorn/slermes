#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "noc_w19_modelsetup_405db7.h"
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){
  WCUP_BEGIN("bedrock_region_geo_prefix");
  const char *r=w19_modelsetup_405db7_region_geo_prefix(argv[i]); WCUP_VALSTR(r?r:"");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s%c",cup,10);
  WCUP_END("bedrock_region_geo_prefix");} return 0;}
