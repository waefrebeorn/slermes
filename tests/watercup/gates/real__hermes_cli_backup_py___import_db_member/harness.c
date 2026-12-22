/* gate: _import_db_member -> backup_gaps port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#ifndef LK_NBLCK
#define LK_NBLCK 2
#endif
#ifndef LK_UNLCK
#define LK_UNLCK 4
#endif
#include "watercup.h"
#include "slermes_json.h"
#include "libdb/sqlite3.h"
extern int import_db_member(const char *zip_path, const char *member, const char *target, int new_file_mode, int count_mode, char *result_buf, size_t result_cap);
extern int count_session_rows(const char *db_path, long *out_sessions, long *out_messages);
static uint32_t wc_crc32(const unsigned char *data, size_t len){ uint32_t c=0xFFFFFFFFu; for(size_t i=0;i<len;i++){ c^=data[i]; for(int k=0;k<8;k++) c=(c&1)?(0xEDB88320u^(c>>1)):(c>>1); } return c^0xFFFFFFFFu; }
static void wc_w16(FILE *f, uint16_t v){ fputc(v&0xFF,f); fputc((v>>8)&0xFF,f); }
static void wc_w32(FILE *f, uint32_t v){ fputc(v&0xFF,f); fputc((v>>8)&0xFF,f); fputc((v>>16)&0xFF,f); fputc((v>>24)&0xFF,f); }
static int wc_mkdb(const char *path, long ns, long nm){
 sqlite3 *db=NULL; if(sqlite3_open(path,&db)!=SQLITE_OK){ if(db) sqlite3_close(db); return 0; }
 sqlite3_exec(db,"CREATE TABLE sessions(id INTEGER); CREATE TABLE messages(id INTEGER);",NULL,NULL,NULL);
 for(long i=0;i<ns;i++) sqlite3_exec(db,"INSERT INTO sessions VALUES(1);",NULL,NULL,NULL);
 for(long i=0;i<nm;i++) sqlite3_exec(db,"INSERT INTO messages VALUES(1);",NULL,NULL,NULL);
 sqlite3_close(db); return 1; }
static unsigned char *wc_readall(const char *path, size_t *out_len){
 FILE *f=fopen(path,"rb"); if(!f) return NULL; fseek(f,0,SEEK_END); long sz=ftell(f); fseek(f,0,SEEK_SET);
 unsigned char *buf=malloc(sz?sz:1); size_t got=fread(buf,1,sz,f); fclose(f); *out_len=got; return buf; }
static int wc_write_zip(const char *path, const char *member, const unsigned char *content, size_t clen){
 FILE *f=fopen(path,"wb"); if(!f) return 0;
 uint32_t crc=wc_crc32(content,clen); uint16_t nlen=(uint16_t)strlen(member);
 wc_w32(f,0x04034b50u); wc_w16(f,20); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0x21); wc_w32(f,crc); wc_w32(f,(uint32_t)clen); wc_w32(f,(uint32_t)clen); wc_w16(f,nlen); wc_w16(f,0); fputs(member,f); fwrite(content,1,clen,f);
 long cd_off=ftell(f);
 wc_w32(f,0x02014b50u); wc_w16(f,20); wc_w16(f,20); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0x21); wc_w32(f,crc); wc_w32(f,(uint32_t)clen); wc_w32(f,(uint32_t)clen); wc_w16(f,nlen); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0); wc_w16(f,0); wc_w32(f,0); wc_w32(f,0); fputs(member,f);
 long cd_size=ftell(f)-cd_off;
 wc_w32(f,0x06054b50u); wc_w16(f,0); wc_w16(f,0); wc_w16(f,1); wc_w16(f,1); wc_w32(f,(uint32_t)cd_size); wc_w32(f,(uint32_t)cd_off); wc_w16(f,0);
 fclose(f); return 1; }
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  long ss=0,sm=0,ts=0,tm=0;
  json_node_t *tmp;
  tmp=fx?json_object_get(fx,"src_sessions"):NULL; if(tmp&&tmp->type==JSON_NUMBER) ss=(long)tmp->num_val;
  tmp=fx?json_object_get(fx,"src_messages"):NULL; if(tmp&&tmp->type==JSON_NUMBER) sm=(long)tmp->num_val;
  tmp=fx?json_object_get(fx,"target_sessions"):NULL; if(tmp&&tmp->type==JSON_NUMBER) ts=(long)tmp->num_val;
  tmp=fx?json_object_get(fx,"target_messages"):NULL; if(tmp&&tmp->type==JSON_NUMBER) tm=(long)tmp->num_val;
  tmp=fx?json_object_get(fx,"new_file_mode"):NULL;
  int newmode=(tmp&&tmp->type==JSON_NUMBER)?(int)tmp->num_val:-1;
  int texists=fx?json_get_bool(fx,"target_exists",true):1;
  int domcount=fx?json_get_bool(fx,"count",false):0;
  int dolock=fx?json_get_bool(fx,"lock",false):0;
  char tmpl[]="wc_imp_XXXXXX"; char *td=mkdtemp(tmpl);
  char srcdb[1400], zpath[1400], target[1400];
  snprintf(srcdb,sizeof(srcdb),"%s/member_src.db",td?td:""); snprintf(zpath,sizeof(zpath),"%s/a.zip",td?td:""); snprintf(target,sizeof(target),"%s/state.db",td?td:"");
  int zok=0;
  if(td && wc_mkdb(srcdb,ss,sm)){ size_t blen=0; unsigned char *bytes=wc_readall(srcdb,&blen); if(bytes){ zok=wc_write_zip(zpath,"state.db",bytes,blen); free(bytes); } }
  if(td&&texists) wc_mkdb(target,ts,tm);
  int lockfd=-1;
  if(td&&dolock){ char lp[1400]; snprintf(lp,sizeof(lp),"%s/gateway.lock",td); lockfd=open(lp,O_RDWR|O_CREAT,0644); if(lockfd>=0){ write(lockfd," ",1); lseek(lockfd,0,SEEK_SET); _locking(lockfd,LK_NBLCK,1); } }
  WCUP_BEGIN("_import_db_member");
  char result_buf[128]; result_buf[0]='\0';
  int ok=(td&&zok)?import_db_member(zpath,"state.db",target,newmode,domcount,result_buf,sizeof(result_buf)):0;
  if(lockfd>=0){ _locking(lockfd,LK_UNLCK,1); close(lockfd); }
  char *r=NULL;
  if(ok==-2) r=strdup("ERROR:PermissionError");
  else if(!ok) r=strdup("ERROR:OSError");
  else { long cs=0,cm=0; int cok=count_session_rows(target,&cs,&cm); char cb[64]; if(cok) snprintf(cb,sizeof(cb),"%ld,%ld",cs,cm); else snprintf(cb,sizeof(cb),"null"); json_node_t *arr=json_new_array(); json_array_append(arr,json_new_string(result_buf)); json_array_append(arr,json_new_string(cb)); r=json_serialize(arr); json_free(arr); }
  WCUP_VALSTR(r?r:"ERROR:OSError"); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_import_db_member"); if (fx) json_free(fx);} return 0;}
