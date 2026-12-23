// Student Attendance and Scheduling System - COMSATS University Islamabad
// C++17 | SQLite | built-in HTTP server | Role-based access (admin/teacher/student)
#include <bits/stdc++.h>
#ifdef _WIN32
#include <winsock2.h>
typedef SOCKET sock_t;
#define CLOSESOCK closesocket
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <signal.h>
typedef int sock_t;
#define CLOSESOCK close
#endif
#if __has_include(<sqlite3.h>)
#include <sqlite3.h>
#else  // fallback declarations (only when the dev header is missing)
extern "C" { typedef struct sqlite3 sqlite3; typedef struct sqlite3_stmt sqlite3_stmt;
int sqlite3_open(const char*, sqlite3**); int sqlite3_exec(sqlite3*, const char*, int(*)(void*,int,char**,char**), void*, char**);
int sqlite3_prepare_v2(sqlite3*, const char*, int, sqlite3_stmt**, const char**);
int sqlite3_bind_text(sqlite3_stmt*, int, const char*, int, void(*)(void*)); int sqlite3_bind_null(sqlite3_stmt*, int);
int sqlite3_step(sqlite3_stmt*); int sqlite3_finalize(sqlite3_stmt*); int sqlite3_column_count(sqlite3_stmt*);
const char* sqlite3_column_name(sqlite3_stmt*, int); int sqlite3_column_type(sqlite3_stmt*, int);
const unsigned char* sqlite3_column_text(sqlite3_stmt*, int); const char* sqlite3_errmsg(sqlite3*);
long long sqlite3_last_insert_rowid(sqlite3*); int sqlite3_changes(sqlite3*); }
#define SQLITE_ROW 100
#define SQLITE_DONE 101
#define SQLITE_TRANSIENT ((void(*)(void*))-1)
#endif
using namespace std;

// ---------- utilities ----------
string trim(string s){ size_t a=s.find_first_not_of(" \t\r\n"); if(a==string::npos) return ""; return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1); }
string lower(string s){ for(auto&c:s) c=tolower((unsigned char)c); return s; }
string jq(const string&s){ string o="\""; for(unsigned char c:s){ if(c=='"')o+="\\\""; else if(c=='\\')o+="\\\\"; else if(c=='\n')o+="\\n"; else if(c<32)o+=' '; else o+=c; } return o+"\""; }
string hexs(const string&s){ static const char*h="0123456789abcdef"; string o; for(unsigned char c:s){o+=h[c>>4];o+=h[c&15];} return o; }
string rnd(int n){ static random_device rd; string o; for(int i=0;i<n;i++) o+=(char)(rd()&255); return o; }
string urldec(const string&s){ string o; for(size_t i=0;i<s.size();i++){ if(s[i]=='%'&&i+2<s.size()){o+=(char)stoi(s.substr(i+1,2),nullptr,16);i+=2;} else if(s[i]=='+')o+=' '; else o+=s[i]; } return o; }
string todayStr(const char*f){ time_t t=time(0); char b[32]; strftime(b,32,f,localtime(&t)); return b; }

// SHA-256 (used with a random salt and 5000 iterations for password storage)
string sha256(const string&m){
  static const uint32_t K[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
  uint32_t H[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
  string d=m; d+=(char)0x80; while(d.size()%64!=56) d+=(char)0; uint64_t bl=(uint64_t)m.size()*8; for(int i=7;i>=0;i--) d+=(char)(bl>>(i*8));
  auto R=[](uint32_t x,int n){return (x>>n)|(x<<(32-n));};
  for(size_t o=0;o<d.size();o+=64){ uint32_t w[64]; for(int i=0;i<16;i++) w[i]=((uint8_t)d[o+i*4]<<24)|((uint8_t)d[o+i*4+1]<<16)|((uint8_t)d[o+i*4+2]<<8)|(uint8_t)d[o+i*4+3];
    for(int i=16;i<64;i++){ uint32_t s0=R(w[i-15],7)^R(w[i-15],18)^(w[i-15]>>3), s1=R(w[i-2],17)^R(w[i-2],19)^(w[i-2]>>10); w[i]=w[i-16]+s0+w[i-7]+s1; }
    uint32_t a=H[0],b=H[1],c=H[2],dd=H[3],e=H[4],f=H[5],g=H[6],h=H[7];
    for(int i=0;i<64;i++){ uint32_t t1=h+(R(e,6)^R(e,11)^R(e,25))+((e&f)^(~e&g))+K[i]+w[i], t2=(R(a,2)^R(a,13)^R(a,22))+((a&b)^(a&c)^(b&c)); h=g;g=f;f=e;e=dd+t1;dd=c;c=b;b=a;a=t1+t2; }
    H[0]+=a;H[1]+=b;H[2]+=c;H[3]+=dd;H[4]+=e;H[5]+=f;H[6]+=g;H[7]+=h; }
  string o; for(int i=0;i<8;i++) for(int j=3;j>=0;j--) o+=(char)(H[i]>>(j*8)); return o; }
string hashpw(const string&salt,const string&pw){ string h=sha256(salt+pw); for(int i=0;i<5000;i++) h=sha256(h+pw); return hexs(h); }

// ---------- database layer ----------
sqlite3* DB;
struct R{ bool ok=true; string err,json="[]"; long long id=0; int ch=0; vector<vector<string>> rows; };
R run(const string&sql,const vector<string>&p={}){
  R r; sqlite3_stmt*st; if(sqlite3_prepare_v2(DB,sql.c_str(),-1,&st,nullptr)){ r.ok=false; r.err=sqlite3_errmsg(DB); return r; }
  for(size_t i=0;i<p.size();i++){ if(p[i]=="\x01") sqlite3_bind_null(st,i+1); else sqlite3_bind_text(st,i+1,p[i].c_str(),-1,SQLITE_TRANSIENT); }
  int n=sqlite3_column_count(st),rc; string js="[";
  while((rc=sqlite3_step(st))==SQLITE_ROW){ vector<string> row; if(js.size()>1) js+=","; js+="{";
    for(int i=0;i<n;i++){ int t=sqlite3_column_type(st,i); const char*tx=(const char*)sqlite3_column_text(st,i); string v=tx?tx:""; row.push_back(v);
      if(i) js+=","; js+=jq(sqlite3_column_name(st,i))+":"; if(t==5) js+="null"; else if(t==1||t==2) js+=v; else js+=jq(v); }
    js+="}"; r.rows.push_back(row); }
  if(rc!=SQLITE_DONE){ r.ok=false; r.err=sqlite3_errmsg(DB); }
  r.json=js+"]"; r.id=sqlite3_last_insert_rowid(DB); r.ch=sqlite3_changes(DB); sqlite3_finalize(st); return r; }
const string NUL="\x01";
void logA(const string&who,const string&msg){ run("INSERT INTO activity(msg,ts) VALUES(?,datetime('now','localtime'))",{who+": "+msg}); }
R mkuser(const string&un,const string&pw,const string&role){ string salt=hexs(rnd(8)); return run("INSERT INTO users(username,salt,hash,role) VALUES(?,?,?,?)",{un,salt,hashpw(salt,pw),role}); }

const char* SCHEMA=R"SQL(
PRAGMA foreign_keys=ON;
CREATE TABLE IF NOT EXISTS users(id INTEGER PRIMARY KEY,username TEXT UNIQUE NOT NULL,salt TEXT NOT NULL,hash TEXT NOT NULL,role TEXT NOT NULL CHECK(role IN('admin','teacher','student')));
CREATE TABLE IF NOT EXISTS students(id INTEGER PRIMARY KEY,student_no TEXT UNIQUE NOT NULL,name TEXT NOT NULL,email TEXT UNIQUE NOT NULL,dept TEXT NOT NULL,semester INTEGER NOT NULL CHECK(semester BETWEEN 1 AND 8),phone TEXT,user_id INTEGER UNIQUE NOT NULL REFERENCES users(id));
CREATE TABLE IF NOT EXISTS teachers(id INTEGER PRIMARY KEY,emp_no TEXT UNIQUE NOT NULL,name TEXT NOT NULL,email TEXT UNIQUE NOT NULL,dept TEXT NOT NULL,phone TEXT,user_id INTEGER UNIQUE NOT NULL REFERENCES users(id));
CREATE TABLE IF NOT EXISTS courses(id INTEGER PRIMARY KEY,code TEXT UNIQUE NOT NULL,name TEXT NOT NULL,credits INTEGER NOT NULL CHECK(credits BETWEEN 1 AND 6),teacher_id INTEGER REFERENCES teachers(id) ON DELETE SET NULL);
CREATE TABLE IF NOT EXISTS enrollments(student_id INTEGER NOT NULL REFERENCES students(id) ON DELETE CASCADE,course_id INTEGER NOT NULL REFERENCES courses(id) ON DELETE CASCADE,PRIMARY KEY(student_id,course_id));
CREATE TABLE IF NOT EXISTS schedules(id INTEGER PRIMARY KEY,course_id INTEGER NOT NULL REFERENCES courses(id) ON DELETE CASCADE,day TEXT NOT NULL,start_time TEXT NOT NULL,end_time TEXT NOT NULL,room TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS attendance(id INTEGER PRIMARY KEY,student_id INTEGER NOT NULL REFERENCES students(id) ON DELETE CASCADE,course_id INTEGER NOT NULL REFERENCES courses(id) ON DELETE CASCADE,date TEXT NOT NULL,status TEXT NOT NULL CHECK(status IN('P','A')),UNIQUE(student_id,course_id,date));
CREATE TABLE IF NOT EXISTS activity(id INTEGER PRIMARY KEY,msg TEXT NOT NULL,ts TEXT NOT NULL);
)SQL";

void seed(){
  if(run("SELECT 1 FROM users").rows.size()) return;
  run("BEGIN"); mkuser("admin","admin123","admin");
  const char* T[3][3]={{"EMP-001","Dr. Ayesha Khan","Computer Science"},{"EMP-002","Dr. Imran Malik","Mathematics"},{"EMP-003","Ms. Sana Riaz","Software Engineering"}};
  for(auto&t:T){ auto u=mkuser(lower(t[0]),"pass1234","teacher"); run("INSERT INTO teachers(emp_no,name,email,dept,phone,user_id) VALUES(?,?,?,?,?,?)",{t[0],t[1],lower(t[0])+"@comsats.edu.pk",t[2],"0300-1234567",to_string(u.id)}); }
  const char* S[8][2]={{"SP25-BED-064","Member 1"},{"SP25-BED-097","Member 2"},{"SP25-BED-012","Ali Raza"},{"SP25-BED-023","Hina Shah"},{"SP25-BED-031","Usman Tariq"},{"SP25-BED-045","Zainab Fatima"},{"SP25-BED-058","Bilal Ahmed"},{"SP25-BED-071","Maryam Noor"}};
  for(auto&s:S){ auto u=mkuser(lower(s[0]),"pass1234","student"); run("INSERT INTO students(student_no,name,email,dept,semester,phone,user_id) VALUES(?,?,?,?,3,?,?)",{s[0],s[1],lower(s[0])+"@students.comsats.edu.pk","Computer Science","0311-7654321",to_string(u.id)}); }
  const char* C[4][3]={{"CS101","Programming Fundamentals","1"},{"MT201","Discrete Mathematics","2"},{"SE301","Software Engineering","3"},{"CS210","Database Systems","1"}};
  const char* cr[4]={"3","3","3","4"}; for(int i=0;i<4;i++) run("INSERT INTO courses(code,name,credits,teacher_id) VALUES(?,?,?,?)",{C[i][0],C[i][1],cr[i],C[i][2]});
  for(int s=1;s<=8;s++) for(int c=1;c<=4;c++) if((s+c)%3!=0) run("INSERT INTO enrollments VALUES(?,?)",{to_string(s),to_string(c)});
  const char* SC[8][5]={{"1","Monday","09:00","10:30","A-101"},{"1","Wednesday","09:00","10:30","A-101"},{"2","Monday","11:00","12:30","B-204"},{"2","Thursday","11:00","12:30","B-204"},{"3","Tuesday","09:00","10:30","A-102"},{"3","Friday","09:00","10:30","A-102"},{"4","Tuesday","11:00","12:30","Lab-1"},{"4","Thursday","14:00","15:30","Lab-1"}};
  for(auto&s:SC) run("INSERT INTO schedules(course_id,day,start_time,end_time,room) VALUES(?,?,?,?,?)",{s[0],s[1],s[2],s[3],s[4]});
  int absentTenths[9]={0,1,1,1,4,1,3,0,1};  // student 5 and 7 end up with low attendance (demo)
  for(int c=1;c<=4;c++) for(int k=1;k<=10;k++) for(int s=1;s<=8;s++) if((s+c)%3!=0){ bool ab=((k*7+s*13+c*5)%10)<absentTenths[s];
    run("INSERT INTO attendance(student_id,course_id,date,status) VALUES(?,?,date('now',?),?)",{to_string(s),to_string(c),"-"+to_string(k*2)+" days",ab?"A":"P"}); }
  run("INSERT INTO activity(msg,ts) VALUES('System: demo data loaded',datetime('now','localtime'))"); run("COMMIT"); }

// ---------- HTTP plumbing ----------
struct Req{ string method,path,body; map<string,string> h,q; };
struct Res{ int code=200; string type="application/json",body,cookie,extra; };
struct Sess{ string role,ref,name; };
map<string,Sess> sess; mutex mu;
Res J(int c,const string&b){ Res r; r.code=c; r.body=b; return r; }
Res E(int c,const string&m){ return J(c,"{\"error\":"+jq(m)+"}"); }
Res dberr(const R&r){ string m=r.err; if(m.find("UNIQUE")!=string::npos) m="Duplicate record: that value already exists."; else if(m.find("FOREIGN KEY")!=string::npos) m="Related record not found."; else if(m.find("CHECK")!=string::npos) m="Invalid value supplied."; return E(409,m); }
map<string,string> pj(const string&s){ map<string,string> m; size_t i=0; auto ws=[&]{ while(i<s.size()&&isspace((unsigned char)s[i])) i++; };
  auto str=[&]{ string o; i++; while(i<s.size()&&s[i]!='"'){ if(s[i]=='\\'&&i+1<s.size()){ i++; o+= s[i]=='n'?'\n':s[i]; } else o+=s[i]; i++; } i++; return o; };
  ws(); if(i>=s.size()||s[i]!='{') return m; i++;
  while(true){ ws(); if(i>=s.size()||s[i]=='}') break; if(s[i]==','){ i++; continue; } if(s[i]!='"') break; string k=str(); ws(); if(i<s.size()&&s[i]==':') i++; ws(); string v;
    if(i<s.size()&&s[i]=='"') v=str(); else { while(i<s.size()&&s[i]!=','&&s[i]!='}') v+=s[i++]; v=trim(v); } m[k]=v; } return m; }

// validation helpers
bool vemail(const string&e){ size_t a=e.find('@'); return a!=string::npos&&a>0&&e.find('.',a)!=string::npos&&e.find(' ')==string::npos&&e.size()<=120; }
bool vdate(const string&d){ if(d.size()!=10||d[4]!='-'||d[7]!='-') return false; auto r=run("SELECT date(?1)=?1",{d}); return r.rows.size()&&r.rows[0][0]=="1"; }
bool vtime(const string&t){ if(t.size()!=5||t[2]!=':'||!isdigit((unsigned char)t[0])||!isdigit((unsigned char)t[1])||!isdigit((unsigned char)t[3])||!isdigit((unsigned char)t[4])) return false; return stoi(t.substr(0,2))<24&&stoi(t.substr(3,2))<60; }
string vperson(map<string,string>&b,bool student){ for(auto k:{"name","email","dept","phone"}) b[k]=trim(b[k]);
  if(b["name"].empty()||b["name"].size()>100) return "Name is required (max 100 characters).";
  if(!vemail(b["email"])) return "A valid email address is required.";
  if(b["dept"].empty()) return "Department is required.";
  if(student){ int s=atoi(b["semester"].c_str()); if(s<1||s>8) return "Semester must be between 1 and 8."; }
  for(char c:b["phone"]) if(!(isdigit((unsigned char)c)||c=='+'||c=='-'||c==' ')) return "Phone may contain digits, + , - and spaces only.";
  return ""; }

const double THRESH=75.0;
R summary(const Sess&S,map<string,string>&q){
  string sql="SELECT s.id sid,s.student_no,s.name,c.id cid,c.code,c.name course,COALESCE(SUM(a.status='P'),0) present,COUNT(a.id) total,ROUND(100.0*SUM(a.status='P')/COUNT(a.id),1) pct FROM enrollments e JOIN students s ON s.id=e.student_id JOIN courses c ON c.id=e.course_id LEFT JOIN attendance a ON a.student_id=e.student_id AND a.course_id=e.course_id WHERE 1=1";
  vector<string> p; if(S.role=="student"){ sql+=" AND s.id=?"; p.push_back(S.ref); } if(S.role=="teacher"){ sql+=" AND c.teacher_id=?"; p.push_back(S.ref); }
  if(q["course"].size()){ sql+=" AND c.id=?"; p.push_back(q["course"]); } if(q["student"].size()&&S.role!="student"){ sql+=" AND s.id=?"; p.push_back(q["student"]); }
  return run(sql+" GROUP BY e.student_id,e.course_id ORDER BY s.name,c.code",p); }

Res api(Req&r,vector<string>&P){
  string M=r.method,a=P.size()>1?P[1]:"",id=P.size()>2?P[2]:"",sub=P.size()>3?P[3]:"";
  if(a=="login"&&M=="POST"){ auto b=pj(r.body); auto u=run("SELECT id,salt,hash,role FROM users WHERE username=?",{lower(trim(b["username"]))});
    if(u.rows.empty()||hashpw(u.rows[0][1],b["password"])!=u.rows[0][2]) return E(401,"Invalid username or password.");
    string role=u.rows[0][3],ref="0",name="Administrator";
    if(role!="admin"){ auto x=run(string("SELECT id,name FROM ")+(role=="student"?"students":"teachers")+" WHERE user_id=?",{u.rows[0][0]}); if(x.rows.empty()) return E(401,"Account has no profile."); ref=x.rows[0][0]; name=x.rows[0][1]; }
    string tok=hexs(rnd(16)); sess[tok]={role,ref,name}; Res o=J(200,"{\"role\":"+jq(role)+",\"name\":"+jq(name)+",\"ref\":"+ref+"}"); o.cookie="sid="+tok+"; HttpOnly; Path=/; SameSite=Strict"; return o; }
  string ck=r.h["cookie"],tok; size_t p=ck.find("sid="); if(p!=string::npos) tok=ck.substr(p+4,32);
  auto it=sess.find(tok); if(it==sess.end()) return E(401,"Please log in.");
  Sess S=it->second; bool adm=S.role=="admin",tch=S.role=="teacher",stu=S.role=="student";
  if(a=="logout"){ sess.erase(it); Res o=J(200,"{}"); o.cookie="sid=; Path=/; Max-Age=0"; return o; }
  if(a=="me") return J(200,"{\"role\":"+jq(S.role)+",\"name\":"+jq(S.name)+",\"ref\":"+S.ref+"}");

  if(a=="dashboard"){ if(!adm) return E(403,"Admin only.");
    auto cnt=[&](const char*t){ return run(string("SELECT COUNT(*) FROM ")+t).rows[0][0]; }; auto ov=run("SELECT ROUND(100.0*SUM(status='P')/COUNT(*),1) FROM attendance").rows[0][0];
    auto sm=summary(S,r.q); int low=0; for(auto&row:sm.rows) if(row[7]!="0"&&atof(row[8].c_str())<THRESH) low++;
    auto td=run("SELECT c.code,c.name,s.start_time,s.end_time,s.room,t.name teacher FROM schedules s JOIN courses c ON c.id=s.course_id LEFT JOIN teachers t ON t.id=c.teacher_id WHERE s.day=? ORDER BY s.start_time",{todayStr("%A")});
    return J(200,"{\"students\":"+cnt("students")+",\"teachers\":"+cnt("teachers")+",\"courses\":"+cnt("courses")+",\"overall\":"+(ov.empty()?"0":ov)+",\"low\":"+to_string(low)+",\"today\":"+td.json+",\"activity\":"+run("SELECT msg,ts FROM activity ORDER BY id DESC LIMIT 8").json+",\"bycourse\":"+run("SELECT c.code,ROUND(100.0*SUM(a.status='P')/COUNT(a.id),1) pct FROM courses c LEFT JOIN attendance a ON a.course_id=c.id GROUP BY c.id ORDER BY c.code").json+"}"); }

  // ----- students & teachers -----
  if(a=="students"||a=="teachers"){ bool isS=a=="students"; string tb=a,no=isS?"student_no":"emp_no";
    if(M=="GET"&&id.empty()){ if(stu) return E(403,"Not allowed."); string sql="SELECT * FROM "+tb; vector<string> pr;
      if(tch&&isS){ sql+=" WHERE id IN(SELECT e.student_id FROM enrollments e JOIN courses c ON c.id=e.course_id WHERE c.teacher_id=?)"; pr.push_back(S.ref); } else if(!isS&&!adm) return E(403,"Admin only.");
      return J(200,run(sql+" ORDER BY name",pr).json); }
    if(M=="GET"){ if(stu&&(!isS||id!=S.ref)) return E(403,"Not allowed."); if(tch&&isS){ auto ok=run("SELECT 1 FROM enrollments e JOIN courses c ON c.id=e.course_id WHERE e.student_id=? AND c.teacher_id=?",{id,S.ref}); if(ok.rows.empty()) return E(403,"Not your student."); } if(tch&&!isS&&id!=S.ref) return E(403,"Not allowed.");
      auto x=run("SELECT * FROM "+tb+" WHERE id=?",{id}); if(x.rows.empty()) return E(404,"Not found."); return J(200,x.json.substr(1,x.json.size()-2)); }
    if(!adm) return E(403,"Admin only.");
    if(M=="POST"){ auto b=pj(r.body); string e=vperson(b,isS); if(e.size()) return E(400,e); string pw=b["password"].empty()?"pass1234":b["password"]; if(pw.size()<6) return E(400,"Password must be at least 6 characters.");
      string n=trim(b[no]); if(n.empty()){ char buf[32]; snprintf(buf,32,isS?"STU-%04d":"EMP-%03d",atoi(run("SELECT COALESCE(MAX(id),0)+1 FROM "+tb).rows[0][0].c_str())); n=buf; }
      run("BEGIN"); auto u=mkuser(lower(n),pw,isS?"student":"teacher"); if(!u.ok){ run("ROLLBACK"); return dberr(u); }
      R x=isS?run("INSERT INTO students(student_no,name,email,dept,semester,phone,user_id) VALUES(?,?,?,?,?,?,?)",{n,b["name"],b["email"],b["dept"],b["semester"],b["phone"],to_string(u.id)})
             :run("INSERT INTO teachers(emp_no,name,email,dept,phone,user_id) VALUES(?,?,?,?,?,?)",{n,b["name"],b["email"],b["dept"],b["phone"],to_string(u.id)});
      if(!x.ok){ run("ROLLBACK"); return dberr(x); } run("COMMIT"); logA(S.name,"registered "+string(isS?"student ":"teacher ")+b["name"]+" ("+n+")"); return J(201,"{\"id\":"+to_string(x.id)+",\"login\":"+jq(lower(n))+"}"); }
    if(M=="PUT"){ auto b=pj(r.body); string e=vperson(b,isS); if(e.size()) return E(400,e);
      R x=isS?run("UPDATE students SET name=?,email=?,dept=?,semester=?,phone=? WHERE id=?",{b["name"],b["email"],b["dept"],b["semester"],b["phone"],id}):run("UPDATE teachers SET name=?,email=?,dept=?,phone=? WHERE id=?",{b["name"],b["email"],b["dept"],b["phone"],id});
      if(!x.ok) return dberr(x); if(!x.ch) return E(404,"Not found."); logA(S.name,"updated "+b["name"]); return J(200,"{}"); }
    if(M=="DELETE"){ auto u=run("SELECT user_id,name FROM "+tb+" WHERE id=?",{id}); if(u.rows.empty()) return E(404,"Not found.");
      run("BEGIN"); run("DELETE FROM "+tb+" WHERE id=?",{id}); run("DELETE FROM users WHERE id=?",{u.rows[0][0]}); run("COMMIT"); logA(S.name,"deleted "+u.rows[0][1]); return J(200,"{}"); } }

  // ----- courses -----
  if(a=="courses"){
    if(M=="GET"&&id.empty()){ string sql="SELECT c.*,t.name teacher,(SELECT COUNT(*) FROM enrollments WHERE course_id=c.id) students FROM courses c LEFT JOIN teachers t ON t.id=c.teacher_id"; vector<string> pr;
      if(tch){ sql+=" WHERE c.teacher_id=?"; pr.push_back(S.ref); } if(stu){ sql+=" WHERE c.id IN(SELECT course_id FROM enrollments WHERE student_id=?)"; pr.push_back(S.ref); } return J(200,run(sql+" ORDER BY c.code",pr).json); }
    if(M=="GET"&&sub=="students"){ if(stu) return E(403,"Not allowed."); return J(200,run("SELECT student_id FROM enrollments WHERE course_id=?",{id}).json); }
    if(!adm) return E(403,"Admin only.");
    if(M=="PUT"&&sub=="students"){ auto b=pj(r.body); if(run("SELECT 1 FROM courses WHERE id=?",{id}).rows.empty()) return E(404,"Course not found.");
      run("BEGIN"); run("DELETE FROM enrollments WHERE course_id=?",{id}); stringstream ss(b["ids"]); string t; set<string> seen;
      while(getline(ss,t,',')){ t=trim(t); if(t.empty()||!seen.insert(t).second) continue; auto x=run("INSERT INTO enrollments VALUES(?,?)",{t,id}); if(!x.ok){ run("ROLLBACK"); return dberr(x); } }
      run("COMMIT"); logA(S.name,"updated enrollment of course #"+id); return J(200,"{}"); }
    if(M=="POST"||M=="PUT"){ auto b=pj(r.body); string code=trim(b["code"]),name=trim(b["name"]); int cr=atoi(b["credits"].c_str());
      if(code.empty()||code.size()>12) return E(400,"Course code is required (max 12 characters)."); if(name.empty()) return E(400,"Course name is required."); if(cr<1||cr>6) return E(400,"Credits must be between 1 and 6.");
      string tid=b["teacher_id"].empty()?NUL:b["teacher_id"];
      R x=M=="POST"?run("INSERT INTO courses(code,name,credits,teacher_id) VALUES(?,?,?,?)",{code,name,to_string(cr),tid}):run("UPDATE courses SET code=?,name=?,credits=?,teacher_id=? WHERE id=?",{code,name,to_string(cr),tid,id});
      if(!x.ok) return dberr(x); logA(S.name,(M=="POST"?"added course ":"updated course ")+code); return J(M=="POST"?201:200,"{\"id\":"+to_string(M=="POST"?x.id:atoll(id.c_str()))+"}"); }
    if(M=="DELETE"){ auto x=run("DELETE FROM courses WHERE id=?",{id}); if(!x.ok) return dberr(x); if(!x.ch) return E(404,"Not found."); logA(S.name,"deleted course #"+id); return J(200,"{}"); } }

  // ----- schedules -----
  if(a=="schedules"){
    if(M=="GET"){ string sql="SELECT s.id,s.course_id,c.code,c.name course,t.name teacher,s.day,s.start_time,s.end_time,s.room FROM schedules s JOIN courses c ON c.id=s.course_id LEFT JOIN teachers t ON t.id=c.teacher_id"; vector<string> pr;
      if(tch){ sql+=" WHERE c.teacher_id=?"; pr.push_back(S.ref); } if(stu){ sql+=" WHERE c.id IN(SELECT course_id FROM enrollments WHERE student_id=?)"; pr.push_back(S.ref); }
      return J(200,run(sql+" ORDER BY s.start_time",pr).json); }
    if(!adm) return E(403,"Admin only.");
    if(M=="POST"){ auto b=pj(r.body); string d=b["day"],st=b["start_time"],en=b["end_time"],rm=trim(b["room"]); const char*days[]={"Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"}; bool okd=false; for(auto x:days) if(d==x) okd=true;
      if(!okd) return E(400,"Choose a valid day."); if(!vtime(st)||!vtime(en)) return E(400,"Times must be in HH:MM format."); if(st>=en) return E(400,"End time must be after start time."); if(rm.empty()) return E(400,"Classroom is required.");
      if(run("SELECT 1 FROM courses WHERE id=?",{b["course_id"]}).rows.empty()) return E(400,"Select a valid course.");
      auto cf=run("SELECT c.code,s.start_time,s.end_time,s.room,(s.room=?) sameroom FROM schedules s JOIN courses c ON c.id=s.course_id WHERE s.day=? AND s.start_time<? AND ?<s.end_time AND (s.room=? OR (c.teacher_id IS NOT NULL AND c.teacher_id=(SELECT teacher_id FROM courses WHERE id=?)) OR s.course_id=?) LIMIT 1",{rm,d,en,st,rm,b["course_id"],b["course_id"]});
      if(cf.rows.size()){ auto&w=cf.rows[0]; return E(409,"Scheduling conflict with "+w[0]+" ("+d+" "+w[1]+"-"+w[2]+", "+w[3]+"): "+(w[4]=="1"?"the classroom is already booked.":"the teacher or course is already scheduled then.")); }
      auto x=run("INSERT INTO schedules(course_id,day,start_time,end_time,room) VALUES(?,?,?,?,?)",{b["course_id"],d,st,en,rm}); if(!x.ok) return dberr(x); logA(S.name,"scheduled class on "+d+" "+st+"-"+en+" in "+rm); return J(201,"{\"id\":"+to_string(x.id)+"}"); }
    if(M=="DELETE"){ auto x=run("DELETE FROM schedules WHERE id=?",{id}); if(!x.ch) return E(404,"Not found."); logA(S.name,"removed schedule #"+id); return J(200,"{}"); } }

  // ----- attendance -----
  if(a=="attendance"){
    if(id=="history"){ string sid=stu?S.ref:r.q["student"]; string sql="SELECT a.date,c.code,c.name course,a.status FROM attendance a JOIN courses c ON c.id=a.course_id WHERE a.student_id=?"; vector<string> pr={sid}; if(tch){ sql+=" AND c.teacher_id=?"; pr.push_back(S.ref); }
      return J(200,run(sql+" ORDER BY a.date DESC,c.code",pr).json); }
    if(stu) return E(403,"Not allowed.");
    string course=M=="GET"?r.q["course"]:"",date=r.q["date"]; auto b=M=="POST"?pj(r.body):map<string,string>(); if(M=="POST"){ course=b["course"]; date=b["date"]; }
    auto c=run("SELECT teacher_id FROM courses WHERE id=?",{course}); if(c.rows.empty()) return E(400,"Select a valid course."); if(tch&&c.rows[0][0]!=S.ref) return E(403,"You can only manage attendance for your own courses.");
    if(!vdate(date)) return E(400,"Enter a valid date (YYYY-MM-DD)."); if(date>todayStr("%Y-%m-%d")) return E(400,"Attendance cannot be marked for a future date.");
    if(M=="GET") return J(200,run("SELECT s.id,s.student_no,s.name,a.status FROM enrollments e JOIN students s ON s.id=e.student_id LEFT JOIN attendance a ON a.student_id=s.id AND a.course_id=e.course_id AND a.date=? WHERE e.course_id=? ORDER BY s.name",{date,course}).json);
    if(M=="POST"){ stringstream ss(b["records"]); string t; int n=0; run("BEGIN");
      while(getline(ss,t,',')){ size_t k=t.find(':'); if(k==string::npos){ run("ROLLBACK"); return E(400,"Malformed records."); } string sid=trim(t.substr(0,k)),stt=trim(t.substr(k+1));
        if(stt!="P"&&stt!="A"){ run("ROLLBACK"); return E(400,"Status must be P or A."); } if(run("SELECT 1 FROM enrollments WHERE student_id=? AND course_id=?",{sid,course}).rows.empty()){ run("ROLLBACK"); return E(400,"Student "+sid+" is not enrolled in this course."); }
        auto x=run("INSERT INTO attendance(student_id,course_id,date,status) VALUES(?,?,?,?) ON CONFLICT(student_id,course_id,date) DO UPDATE SET status=excluded.status",{sid,course,date,stt}); if(!x.ok){ run("ROLLBACK"); return dberr(x); } n++; }
      if(!n){ run("ROLLBACK"); return E(400,"No attendance records supplied."); } run("COMMIT"); logA(S.name,"saved attendance for course #"+course+" on "+date); return J(200,"{\"saved\":"+to_string(n)+"}"); } }

  // ----- reports -----
  if(a=="reports"){ auto x=summary(S,r.q);
    if(id=="export.csv"){ string o="Student ID,Name,Course Code,Course,Present,Total,Percentage,Status\r\n"; auto q=[](string s){ string t="\""; for(char c:s) t+= c=='"'?"\"\"":string(1,c); return t+"\""; };
      for(auto&w:x.rows){ string stt=w[7]=="0"?"NO DATA":(atof(w[8].c_str())<THRESH?"LOW":"OK"); o+=q(w[1])+","+q(w[2])+","+q(w[4])+","+q(w[5])+","+w[6]+","+w[7]+","+w[8]+","+stt+"\r\n"; }
      Res o2; o2.type="text/csv"; o2.body=o; o2.extra="Content-Disposition: attachment; filename=attendance_report.csv\r\n"; return o2; }
    return J(200,"{\"threshold\":75,\"rows\":"+x.json+"}"); }
  return E(404,"Unknown endpoint."); }

Res handle(Req&r){
  if(r.method=="GET"&&(r.path=="/"||r.path=="/index.html")){ ifstream f("web/index.html",ios::binary); if(!f) return E(500,"web/index.html not found (run from the project folder)."); stringstream b; b<<f.rdbuf(); Res o; o.type="text/html; charset=utf-8"; o.body=b.str(); return o; }
  vector<string> P; stringstream ss(r.path); string t; while(getline(ss,t,'/')) if(t.size()) P.push_back(t);
  if(P.empty()||P[0]!="api") return E(404,"Not found.");
  lock_guard<mutex> g(mu); try{ return api(r,P); }catch(exception&e){ run("ROLLBACK"); return E(500,string("Server error: ")+e.what()); } }

void serve(sock_t fd){
#ifdef _WIN32
  DWORD to=5000; setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,(const char*)&to,sizeof to);
#else
  timeval to{5,0}; setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&to,sizeof to);
#endif
  string buf; char tmp[4096]; size_t he;
  while((he=buf.find("\r\n\r\n"))==string::npos){ int n=recv(fd,tmp,sizeof tmp,0); if(n<=0||buf.size()>100000){ CLOSESOCK(fd); return; } buf.append(tmp,n); }
  Req r; stringstream hs(buf.substr(0,he)); string line; getline(hs,line); stringstream rl(line); string target,ver; rl>>r.method>>target>>ver;
  while(getline(hs,line)){ size_t c=line.find(':'); if(c!=string::npos) r.h[lower(line.substr(0,c))]=trim(line.substr(c+1)); }
  size_t qm=target.find('?'); r.path=urldec(target.substr(0,qm)); if(qm!=string::npos){ stringstream qs(target.substr(qm+1)); string kv; while(getline(qs,kv,'&')){ size_t e=kv.find('='); if(e!=string::npos) r.q[urldec(kv.substr(0,e))]=urldec(kv.substr(e+1)); } }
  size_t cl=r.h.count("content-length")?strtoul(r.h["content-length"].c_str(),0,10):0; if(cl>1000000){ CLOSESOCK(fd); return; }
  r.body=buf.substr(he+4); while(r.body.size()<cl){ int n=recv(fd,tmp,sizeof tmp,0); if(n<=0) break; r.body.append(tmp,n); }
  Res o=handle(r); const char*txt=o.code==200?"OK":o.code==201?"Created":o.code==400?"Bad Request":o.code==401?"Unauthorized":o.code==403?"Forbidden":o.code==404?"Not Found":o.code==409?"Conflict":"Error";
  string out="HTTP/1.1 "+to_string(o.code)+" "+txt+"\r\nContent-Type: "+o.type+"\r\nContent-Length: "+to_string(o.body.size())+"\r\n"+o.extra+(o.cookie.size()?"Set-Cookie: "+o.cookie+"\r\n":"")+"Cache-Control: no-store\r\nConnection: close\r\n\r\n"+o.body;
  size_t sent=0; while(sent<out.size()){ int n=send(fd,out.data()+sent,out.size()-sent,0); if(n<=0) break; sent+=n; } CLOSESOCK(fd); }

int main(int argc,char**argv){
  int port=argc>1?atoi(argv[1]):8080; const char*dbp=getenv("DB_PATH")?getenv("DB_PATH"):"attendance.db";
  if(sqlite3_open(dbp,&DB)){ cerr<<"Cannot open database\n"; return 1; }
  char*em=nullptr; if(sqlite3_exec(DB,SCHEMA,0,0,&em)){ cerr<<"Schema error: "<<(em?em:"")<<"\n"; return 1; } seed();
#ifdef _WIN32
  WSADATA w; WSAStartup(MAKEWORD(2,2),&w);
#else
  signal(SIGPIPE,SIG_IGN);
#endif
  sock_t s=socket(AF_INET,SOCK_STREAM,0); int one=1; setsockopt(s,SOL_SOCKET,SO_REUSEADDR,(const char*)&one,sizeof one);
  sockaddr_in ad{}; ad.sin_family=AF_INET; ad.sin_addr.s_addr=htonl(INADDR_LOOPBACK); ad.sin_port=htons(port);
  if(bind(s,(sockaddr*)&ad,sizeof ad)||listen(s,64)){ cerr<<"Cannot listen on port "<<port<<"\n"; return 1; }
  cout<<"Student Attendance & Scheduling System running at http://localhost:"<<port<<"\n"<<flush;
  while(true){ sock_t c=accept(s,0,0); if(c<0) continue; thread(serve,c).detach(); } }
