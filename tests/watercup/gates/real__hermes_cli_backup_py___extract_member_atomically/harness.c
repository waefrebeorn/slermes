/* gate: _extract_member_atomically -> backup_gaps port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>
#include "watercup.h"
#include "slermes_json.h"
extern int extract_member_atomically(const char *zip, const char *member, const char *dst, int new_file_mode);
static uint32_t wc_crc32(const unsigned char *data, size_t len){ uint32_t c=0xFFFFFFFFu; for(size_t i=0;i<len;i++){ c^=data[i]; for(int k=0;k<8;k++) c=(c&1)?(0xEDB88320u^(c>>1)):(c>>1); } return c^0xFFFFFFFFu; }
static void wc_w16(FILE *f, uint16_t v){ fputc(v&0xFF,f); fputc((v>>8)&0xFF,f); }
static void wc_w32(FILE *f, uint32_t v){ fputc(v&0xFF,f); fputc((v>>8)&0xFF,f); fputc((v>>16)&0xFF,f); fputc((v>>24)&0xFF,f); }
static int wc_write_zip(const char *path, const char *member, const char *content){
 FILE *f=fopen(path,"wb"); if(!f) return 0;
 size_t clen=strlen(content); uint32_t crc=wc_crc32((const unsigned char*)content,clen); uint16_t nlen=(uint16_t)strlen(member);
 wc_w32(f,0x04034b50u); wc_w16(f,20); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0x21); wc_w32(f,crc); wc_w32(f,(uint32_t)clen); wc_w32(f,(uint32_t)clen); wc_w16(f,nlen); wc_w16(f,0); fputs(member,f); fwrite(content,1,clen,f);
 long cd_off=ftell(f);
 wc_w32(f,0x02014b50u); wc_w16(f,20); wc_w16(f,20); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0x21); wc_w32(f,crc); wc_w32(f,(uint32_t)clen); wc_w32(f,(uint32_t)clen); wc_w16(f,nlen); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0); wc_w32(f,0); wc_w32(f,0); fputs(member,f);
 long cd_size=ftell(f)-cd_off;
 wc_w32(f,0x06054b50u); wc_w16(f,0); wc_w16(f,0); wc_w16(f,1); wc_w16(f,1); wc_w32(f,(uint32_t)cd_size); wc_w32(f,(uint32_t)cd_off); wc_w16(f,0);
 fclose(f); return 1; }
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *mn=fx?json_object_get(fx,"member"):NULL;
  json_node_t *cn=fx?json_object_get(fx,"content"):NULL;
  json_node_t *tn=fx?json_object_get(fx,"target_content"):NULL;
  json_node_t *tmn=fx?json_object_get(fx,"target_mode"):NULL;
  json_node_t *nfn=fx?json_object_get(fx,"new_file_mode"):NULL;
  const char *member=(mn&&mn->type==JSON_STRING)?json_string_value(mn):"";
  const char *content=(cn&&cn->type==JSON_STRING)?json_string_value(cn):"";
  int texists=fx?json_get_bool(fx,"target_exists",false):0;
  int newmode=(nfn&&nfn->type==JSON_NUMBER)?(int)nfn->num_val:-1;
  char tmpl[]="wc_ext_XXXXXX"; char *td=mkdtemp(tmpl);
  char zpath[1400], tpath[1400];
  snprintf(zpath,sizeof(zpath),"%s/a.zip",td?td:""); snprintf(tpath,sizeof(tpath),"%s/target.txt",td?td:"");
  int zok=td?wc_write_zip(zpath,member,content):0;
  if(td&&texists){ FILE *f=fopen(tpath,"wb"); if(f){ const char *tc=(tn&&tn->type==JSON_STRING)?json_string_value(tn):""; fwrite(tc,1,strlen(tc),f); fclose(f);} if(tmn&&tmn->type==JSON_NUMBER) chmod(tpath,(mode_t)(long)tmn->num_val); }
  WCUP_BEGIN("_extract_member_atomically");
  int ok=(td&&zok)?extract_member_atomically(zpath,member,tpath,newmode):0;
  char *r=NULL;
  if(!ok) r=strdup("ERROR:KeyError");
  else { FILE *f=fopen(tpath,"rb"); char buf[8192]; size_t got=f?fread(buf,1,sizeof(buf)-1,f):0; if(f) fclose(f); buf[got]='\0'; struct stat st; long md=(stat(tpath,&st)==0)?(long)(st.st_mode&07777):-1; json_node_t *arr=json_new_array(); json_array_append(arr,json_new_string(buf)); json_array_append(arr,json_number_int((double)md)); r=json_serialize(arr); json_free(arr); }
  WCUP_VALSTR(r?r:"ERROR:KeyError"); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_extract_member_atomically"); if (fx) json_free(fx);} return 0;}
