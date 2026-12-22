/* gate: _safe_restore_db -> backup_gaps port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <io.h>
#ifndef LK_NBLCK
#define LK_NBLCK 2
#endif
#ifndef LK_UNLCK
#define LK_UNLCK 4
#endif
#include "watercup.h"
#include "slermes_json.h"
#include "libdb/sqlite3.h"
extern int safe_restore_db(const char *src, const char *dst);
extern int count_session_rows(const char *db_path, long *out_sessions, long *out_messages);
static void mkdb(const char *path, long ns, long nm, long epoch){
 sqlite3 *db=NULL; if(sqlite3_open(path,&db)!=SQLITE_OK){ if(db) sqlite3_close(db); return; }
 char *em=NULL;
 sqlite3_exec(db,"CREATE TABLE sessions(id INTEGER); CREATE TABLE messages(id INTEGER);",NULL,NULL,&em); sqlite3_free(em);
 for(long i=0;i<ns;i++) sqlite3_exec(db,"INSERT INTO sessions VALUES(1);",NULL,NULL,NULL);
 for(long i=0;i<nm;i++) sqlite3_exec(db,"INSERT INTO messages VALUES(1);",NULL,NULL,NULL);
 if(epoch>0){ em=NULL; sqlite3_exec(db,"CREATE TABLE runtime_epoch(singleton INTEGER PRIMARY KEY CHECK(singleton=1), epoch INTEGER NOT NULL CHECK(epoch>0), instance_id TEXT NOT NULL); INSERT INTO runtime_epoch VALUES(1,'test-instance') ON CONFLICT(singleton) DO UPDATE SET epoch=excluded.epoch;",NULL,NULL,&em); sqlite3_stmt *st=NULL; int prc=sqlite3_prepare_v2(db,"INSERT INTO runtime_epoch VALUES(1,?, 'test') ON CONFLICT(singleton) DO UPDATE SET epoch=excluded.epoch",-1,&st,NULL); if(prc==SQLITE_OK){ sqlite3_bind_int64(st,1,epoch); int src_=sqlite3_step(st); sqlite3_finalize(st);} sqlite3_free(em); }
 sqlite3_close(db); }
static long read_epoch(const char *path, int *has){
 *has=0; sqlite3 *db=NULL; if(sqlite3_open_v2(path,&db,SQLITE_OPEN_READONLY,NULL)!=SQLITE_OK){ if(db) sqlite3_close(db); return 0; }
 sqlite3_stmt *st=NULL; long v=0;
 if(sqlite3_prepare_v2(db,"SELECT epoch FROM runtime_epoch WHERE singleton=1",-1,&st,NULL)==SQLITE_OK){ if(sqlite3_step(st)==SQLITE_ROW){ v=(long)sqlite3_column_int64(st,0); *has=1; } sqlite3_finalize(st); }
 sqlite3_close(db); return v; }
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *sk=fx?json_object_get(fx,"src_kind"):NULL;
  json_node_t *dn=fx?json_object_get(fx,"dst_name"):NULL;
  const char *skind=(sk&&sk->type==JSON_STRING)?json_string_value(sk):"valid";
  const char *dname=(dn&&dn->type==JSON_STRING)?json_string_value(dn):"copy.db";
  long ss=0,sm=0,se=0,ds=0,dm=0,de=0;
  json_node_t *tmp;
  tmp=fx?json_object_get(fx,"src_sessions"):NULL; if(tmp&&tmp->type==JSON_NUMBER) ss=(long)tmp->num_val;
  tmp=fx?json_object_get(fx,"src_messages"):NULL; if(tmp&&tmp->type==JSON_NUMBER) sm=(long)tmp->num_val;
  tmp=fx?json_object_get(fx,"src_epoch"):NULL; if(tmp&&tmp->type==JSON_NUMBER) se=(long)tmp->num_val;
  tmp=fx?json_object_get(fx,"dst_sessions"):NULL; if(tmp&&tmp->type==JSON_NUMBER) ds=(long)tmp->num_val;
  tmp=fx?json_object_get(fx,"dst_messages"):NULL; if(tmp&&tmp->type==JSON_NUMBER) dm=(long)tmp->num_val;
  tmp=fx?json_object_get(fx,"dst_epoch"):NULL; if(tmp&&tmp->type==JSON_NUMBER) de=(long)tmp->num_val;
  int dolock=fx?json_get_bool(fx,"lock",false):0;
  char tmpl[]="wc_sr_XXXXXX"; char *td=mkdtemp(tmpl);
  char srcp[1400], dstp[1400];
  snprintf(srcp,sizeof(srcp),"%s/src.db",td?td:""); snprintf(dstp,sizeof(dstp),"%s/%s",td?td:"",dname);
  if(td && strcmp(skind,"valid")==0) mkdb(srcp,ss,sm,se);
  else if(td && strcmp(skind,"garbage")==0){ FILE *f=fopen(srcp,"wb"); if(f){ fputs("not a sqlite database file at all, definitely garbage bytes........",f); fclose(f);} }
  if(td) mkdb(dstp,ds,dm,de);
  int lockfd=-1;
  if(td&&dolock){ char lp[1400]; snprintf(lp,sizeof(lp),"%s/gateway.lock",td); lockfd=open(lp,O_RDWR|O_CREAT,0644); if(lockfd>=0){ write(lockfd," ",1); lseek(lockfd,0,SEEK_SET); _locking(lockfd,LK_NBLCK,1); } }
  WCUP_BEGIN("_safe_restore_db");
  int ok=(td)?safe_restore_db(srcp,dstp):0;
  if(lockfd>=0){ _locking(lockfd,LK_UNLCK,1); close(lockfd); }
  long cs=0,cm=0; int cok=td?count_session_rows(dstp,&cs,&cm):0;
  int has_ep=0; long ep=td?read_epoch(dstp,&has_ep):0;
  json_node_t *arr=json_new_array();
  json_array_append(arr,json_new_bool(ok?1:0));
  { char cb[64]; if(cok) snprintf(cb,sizeof(cb),"%ld,%ld",cs,cm); else snprintf(cb,sizeof(cb),"null"); json_array_append(arr,json_new_string(cb)); }
  { char eb[32]; if(has_ep) snprintf(eb,sizeof(eb),"%ld",ep); else snprintf(eb,sizeof(eb),"null"); json_array_append(arr,json_new_string(eb)); }
  char *r=json_serialize(arr); json_free(arr);
  WCUP_VALSTR(r?r:"[]"); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_safe_restore_db"); if (fx) json_free(fx);} return 0;}
