#include <algorithm>
#include <array>
#include <vector>
#include <map>
#include <unordered_map>
#include <set>
#include <queue>
#include <tuple>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <stdexcept>
#include <functional>
#include <numeric>
#include "dictionary.hpp"
using namespace std;
struct N {int op,a,b,c;};
struct Key {int op,a,b,c;bool operator==(const Key&x)const{return op==x.op&&a==x.a&&b==x.b&&c==x.c;}};
struct Hash {size_t operator()(Key const& k)const {size_t h=k.op+1;for(int x:{k.a,k.b,k.c})h=h*1000003u+(unsigned)(x+2);return h;}};
struct Arena {
 vector<N> ns;vector<int> dep;unordered_map<Key,int,Hash> ids;
 vector<vector<int>> sc;vector<char> cached;
 int raw(int op,int a=-1,int b=-1,int c=-1){
   if(op>=3&&op<=5&&a>b)swap(a,b);
   Key k{op,a,b,c};auto it=ids.find(k);if(it!=ids.end())return it->second;
   int i=ns.size(),d=0;if(op==2)d=1+dep[a];if(op>=3&&op<=5)d=1+max(dep[a],dep[b]);if(op==6)d=2+max({dep[a],dep[b],dep[c]});
   ids[k]=i;ns.push_back({op,a,b,c});dep.push_back(d);sc.emplace_back();cached.push_back(0);return i;
 }
 vector<int> ch(int i)const {auto x=ns[i];if(x.op<2)return {};if(x.op==2)return{x.a};if(x.op==6)return{x.a,x.b,x.c};return{x.a,x.b};}
 bool cn(int i,int v)const{return ns[i].op==1&&ns[i].a==v;}
 bool neg(int a,int b)const{return(ns[a].op==2&&ns[a].a==b)||(ns[b].op==2&&ns[b].a==a);}
 int other(int i,int x)const{return ns[i].a==x?ns[i].b:ns[i].a;}
 int make(int op,int a=-1,int b=-1,int c=-1){
   if(op<2)return raw(op,a);
   if(op==2){if(ns[a].op==1)return raw(1,!ns[a].a);if(ns[a].op==2)return ns[a].a;return raw(op,a);}
   if(op==6){if(b==c)return b;if(cn(a,0))return c;if(cn(a,1))return b;if(cn(b,1)&&cn(c,0))return a;if(cn(b,0)&&cn(c,1))return make(2,a);return raw(op,a,b,c);}
   if(a==b)return op==5?raw(1,0):a;
   if(neg(a,b))return raw(1,op!=3);
   if(ns[a].op==1||ns[b].op==1){int k=ns[a].op==1?a:b,z=k==a?b:a,v=ns[k].a;
      if(op==3)return v?z:k;if(op==4)return v?k:z;if(op==5)return v?make(2,z):z;}
   if(op==5){if(ns[a].op==5&&(ns[a].a==b||ns[a].b==b))return other(a,b);if(ns[b].op==5&&(ns[b].a==a||ns[b].b==a))return other(b,a);}
   int inner=(op==3?4:3);
   if(op==3||op==4){if(ns[a].op==inner&&(ns[a].a==b||ns[a].b==b))return b;if(ns[b].op==inner&&(ns[b].a==a||ns[b].b==a))return a;}
   if(((op==4||op==5)&&ns[a].op==3&&ns[b].op==3)||(op==3&&ns[a].op==4&&ns[b].op==4)){
     int p=ns[a].a,q=ns[a].b;
     for(int x:{p,q})if(ns[b].a==x||ns[b].b==x){int u=other(a,x),v=other(b,x),in=ns[a].op;return make(in,x,make(op,u,v));}
   }
   return raw(op,a,b);
 }
 vector<int> reach(vector<int> const&o)const{
   vector<int> r;vector<char> vis(ns.size());function<void(int)> f=[&](int i){if(vis[i])return;vis[i]=1;for(int j:ch(i))f(j);r.push_back(i);};for(int i:o)f(i);sort(r.begin(),r.end());return r;
 }
 int area(vector<int>const&r)const{int a=0;for(int i:r)if(ns[i].op>=2)a+=ns[i].op==6?3:1;return a;}
 pair<int,int> metric(vector<int>const&o)const{int d=0;for(int i:o)d=max(d,dep[i]);return {area(reach(o)),d};}
 vector<int> sub(int i){if(!cached[i]){auto r=reach({i});sc[i]=r;cached[i]=1;}return sc[i];}
 vector<int> normalize(vector<int>const&o){unordered_map<int,int> m;function<int(int)> f=[&](int i){if(m.count(i))return m[i];N x=ns[i];int a=x.a,b=x.b,c=x.c;
    if(x.op>=2)a=f(a);if(x.op>=3)b=f(b);if(x.op==6)c=f(c);return m[i]=make(x.op,a,b,c);};vector<int>r;for(int i:o)r.push_back(f(i));return r;}
 vector<int> replace(vector<int>const&o,int old,int y){unordered_map<int,int> m;function<int(int)> f=[&](int i){if(i==old)return y;if(m.count(i))return m[i];N x=ns[i];int a=x.a,b=x.b,c=x.c;
    if(x.op>=2)a=f(a);if(x.op>=3)b=f(b);if(x.op==6)c=f(c);return m[i]=make(x.op,a,b,c);};vector<int>r;for(int i:o)r.push_back(f(i));return r;}
 vector<int> local(int i){
   N x=ns[i];int op=x.op,p=x.a,q=x.b;vector<int> out;auto add=[&](int y){if(y!=i)out.push_back(y);};
   if(op<2)return out;add(make(op,p,q,x.c));
   if(op==2){N z=ns[p];if(z.op==3||z.op==4)add(make(z.op==3?4:3,make(2,z.a),make(2,z.b)));}
   if(op>=3&&op<=5){
     N a=ns[p],b=ns[q];if(a.op==2&&b.op==2&&op!=5)add(make(2,make(op==3?4:3,a.a,b.a)));
     for(auto uv:{pair<int,int>{p,q},{q,p}}){N u=ns[uv.first];int v=uv.second;if(u.op==op){add(make(op,u.a,make(op,u.b,v)));add(make(op,u.b,make(op,u.a,v)));}
       if((op==3&&(u.op==4||u.op==5))||(op==4&&u.op==3))add(make(u.op,make(op,u.a,v),make(op,u.b,v)));}
     if(op==4&&a.op==3&&b.op==3){for(int e:{a.a,a.b})for(int f:{b.a,b.b})if(neg(e,f)){int pn=other(p,e),qn=other(q,f);add(ns[e].op==2?make(6,f,qn,pn):make(6,e,pn,qn));if(neg(pn,qn)){int e0=ns[e].op==2?ns[e].a:e,z=ns[e].op==2?pn:qn;add(make(5,e0,z));}}}
     if(op==5)add(make(4,make(3,p,make(2,q)),make(3,make(2,p),q)));
   }
   if(op==6){int s=p,t=q,f=x.c;add(make(4,make(3,s,t),make(3,make(2,s),f)));add(make(5,f,make(3,s,make(5,t,f))));}
   sort(out.begin(),out.end());out.erase(unique(out.begin(),out.end()),out.end());return out;
 }
 static map<int,vector<const DictRec*>>& dict(){static map<int,vector<const DictRec*>> d=[](){map<int,vector<const DictRec*>> x;for(auto &r:dict_records)x[r.key].push_back(&r);return x;}();return d;}
 vector<int> cut(int i){
   set<int> front;for(int c:ch(i))front.insert(c);vector<int> out;if(front.size()<2)return out;
   for(int rounds=0;rounds<8&&front.size()<=4;rounds++){
     vector<int> leaves(front.begin(),front.end());int k=leaves.size(),full=(1<<(1<<k))-1;unordered_map<int,int> m;for(int j=0;j<k;j++){int t=0;for(int z=0;z<(1<<k);z++)if(z>>j&1)t|=1<<z;m[leaves[j]]=t;}
     bool valid=true;function<int(int)> f=[&](int x){if(m.count(x))return m[x];N n=ns[x];int a=0,b=0,c=0,v=0;if(n.op<2){valid=false;return 0;}a=f(n.a);if(n.op>=3)b=f(n.b);if(n.op==6)c=f(n.c);if(n.op==2)v=full^a;if(n.op==3)v=a&b;if(n.op==4)v=a|b;if(n.op==5)v=a^b;if(n.op==6)v=(a&b)|((full^a)&c);return m[x]=v;};
     int tt=f(i);
     if(valid){auto it=dict().find((k<<16)|tt);if(it!=dict().end())for(auto r:it->second){
       vector<int> stack;for(int j=0;j<r->len;j++){int op=r->code[j];if(op>=110){stack.push_back(raw(1,op-110));continue;}if(op>=100){stack.push_back(leaves[op-100]);continue;}int c=-1,b=-1,a=-1;if(op==6){c=stack.back();stack.pop_back();}if(op>=3){b=stack.back();stack.pop_back();}a=stack.back();stack.pop_back();stack.push_back(make(op,a,b,c));}if(stack.size()==1&&stack[0]!=i)out.push_back(stack[0]);
     }}
     int pick=-1;set<int> next;for(int x:front)if(ns[x].op>=2){auto z=front;z.erase(x);for(int a:ch(x))z.insert(a);if(z.size()<=4&&(pick<0||dep[x]>dep[pick])){pick=x;next=z;}}
     if(pick<0||next==front)break;front=next;
   }
   sort(out.begin(),out.end());out.erase(unique(out.begin(),out.end()),out.end());return out;
 }
};
static vector<int> import_nodes(Arena&a,const int*in,int count,const int*out,int no){
 vector<int>m(count);for(int i=0;i<count;i++){int op=in[4*i],x=in[4*i+1],y=in[4*i+2],z=in[4*i+3];
 if(op>=2)x=m.at(x);if(op>=3)y=m.at(y);if(op==6)z=m.at(z);m[i]=a.raw(op,x,y,z);}
 vector<int>o;for(int i=0;i<no;i++)o.push_back(m.at(out[i]));return o;
}
static vector<uint64_t> truth(Arena&a,vector<int>const&o,int n){
 int bits=1<<n,words=(bits+63)/64;vector<vector<uint64_t>>v(a.ns.size(),vector<uint64_t>(words));uint64_t last=bits%64?((1ULL<<(bits%64))-1):~0ULL;
 auto reachable=a.reach(o);for(int j:reachable){N x=a.ns[j];for(int w=0;w<words;w++){uint64_t p=0;if(x.op==0){for(int z=0;z<64&&64*w+z<bits;z++)if((64*w+z)>>x.a&1)p|=1ULL<<z;}
 else if(x.op==1)p=x.a?~0ULL:0;else if(x.op==2)p=~v[x.a][w];else if(x.op==3)p=v[x.a][w]&v[x.b][w];else if(x.op==4)p=v[x.a][w]|v[x.b][w];else if(x.op==5)p=v[x.a][w]^v[x.b][w];else if(x.op==6)p=(v[x.a][w]&v[x.b][w])|(~v[x.a][w]&v[x.c][w]);v[j][w]=(w+1==words)?p&last:p;}}
 vector<uint64_t>r;for(int x:o)r.insert(r.end(),v[x].begin(),v[x].end());return r;
}
static int objective(pair<int,int>m,int limit){return m.first+6*max(0,m.second-limit);}
extern "C" {
void rank_scores(const double*x,const double*w,int rows,double*out){for(int i=0;i<rows;i++){double a=0;for(int j=0;j<8;j++)a+=x[8*i+j]*w[j];out[i]=a;}}
int native_metrics(const int*in,int count,const int*out,int no,int*result){try{Arena a;auto o=import_nodes(a,in,count,out,no);auto m=a.metric(o);result[0]=m.first;result[1]=m.second;return 0;}catch(...){return -1;}}
int native_truth(const int*in,int count,const int*out,int no,int n,uint64_t*result){if(n<1||n>16)return -2;try{Arena a;auto o=import_nodes(a,in,count,out,no);auto v=truth(a,o,n);copy(v.begin(),v.end(),result);return 0;}catch(...){return -1;}}
int native_opt(const int*in,int count,const int*out,int no,int n,int budget,int mode,const double*weights,double seconds,int*onodes,int capacity,int*oout,int*evals,double*elapsed){
 try{
 clock_t start=clock();Arena a;auto original=import_nodes(a,in,count,out,no);auto best=a.normalize(original);auto bm=a.metric(best);int limit=n+1,bk=objective(bm,limit),ev=0,serial=0;
 using Item=tuple<int,int,vector<int>>;priority_queue<Item,vector<Item>,greater<Item>>q;q.push({bk,serial++,best});set<vector<int>>seen{best};int cap=2*a.metric(original).first+10;
 auto timeout=[&](){return seconds>0&&double(clock()-start)/CLOCKS_PER_SEC>=seconds;};
 while(!q.empty()&&ev<budget&&!timeout()){
   auto u=get<2>(q.top());q.pop();auto ns=a.reach(u);set<int> whole(ns.begin(),ns.end());map<int,int>fan;for(int z:u)fan[z]++;for(int z:ns)for(int c:a.ch(z))fan[c]++;
   vector<tuple<double,int,int>> acts;
   sort(ns.begin(),ns.end(),[&](int x,int y){return a.dep[x]!=a.dep[y]?a.dep[x]>a.dep[y]:x<y;});
   for(int x:ns){if(timeout())break;if(a.ns[x].op<2)continue;
     vector<int>ys=mode==3?a.cut(x):a.local(x);if(mode==2||mode==4){auto v=a.cut(x);ys.insert(ys.end(),v.begin(),v.end());sort(ys.begin(),ys.end());ys.erase(unique(ys.begin(),ys.end()),ys.end());}
     for(int y:ys){double score=0;if(mode!=0){auto xn=a.sub(x),yn=a.sub(y);int delta=a.area(xn)-a.area(yn),inter=0;for(int z:yn)if(whole.count(z))inter++;
       double f[8]={double(delta),double(a.dep[x]-a.dep[y]),double(inter),double(fan[x]),double(delta*fan[x]),double(yn.size()-inter),double(a.ns[y].op==5),double(a.ns[y].op==6)};
       for(int j=0;j<8;j++)score+=f[j]*weights[j];}
       acts.emplace_back(-score,x,y);
     }
   }
   if(mode!=0)sort(acts.begin(),acts.end());
   for(auto [sc,x,y]:acts){if(ev>=budget||timeout())break;ev++;auto t=a.replace(u,x,y);if(!seen.insert(t).second)continue;auto m=a.metric(t);int k=objective(m,limit);if(make_pair(k,m)<make_pair(bk,bm)){bk=k;bm=m;best=t;}if(m.first<=cap)q.push({k,serial++,t});}
 }
 auto r=a.reach(best);if((int)r.size()>capacity)return -2;map<int,int>m;int k=0;for(int x:r){N z=a.ns[x];m[x]=k;onodes[4*k]=z.op;onodes[4*k+1]=z.op>=2?m.at(z.a):z.a;onodes[4*k+2]=z.op>=3?m.at(z.b):-1;onodes[4*k+3]=z.op==6?m.at(z.c):-1;k++;}
 for(int i=0;i<no;i++)oout[i]=m.at(best[i]);*evals=ev;*elapsed=double(clock()-start)/CLOCKS_PER_SEC;return k;
 }catch(...){return -1;}
}
}
extern "C" int native_features(const int*in,int count,const int*out,int no,double*result){
 try{
  if(no<3)return -2;Arena a;auto o=import_nodes(a,in,count,out,no);
  int x=o[no-2],y=o[no-1];o.resize(no-2);auto all=a.reach(o);set<int>whole(all.begin(),all.end());map<int,int>fan;for(int z:o)fan[z]++;for(int z:all)for(int c:a.ch(z))fan[c]++;
  auto xn=a.sub(x),yn=a.sub(y);int delta=a.area(xn)-a.area(yn),inter=0;for(int z:yn)if(whole.count(z))inter++;
  double f[8]={double(delta),double(a.dep[x]-a.dep[y]),double(inter),double(fan[x]),double(delta*fan[x]),double(yn.size()-inter),double(a.ns[y].op==5),double(a.ns[y].op==6)};
  copy(f,f+8,result);return 0;
 }catch(...){return -1;}
}
// V0.5: fixed rewrite rank, native CPU slice allocation across output cones.
static const double fixed_rank[8]={1.,1.,.1,.1,.2,-.1,.8,0.};
static vector<int> regional_search(Arena&a,vector<int> const&initial,int n,int region,bool cutMode,clock_t deadline,int&ev){
 vector<int>best=initial;auto bm=a.metric(best);int L=n+1,bk=objective(bm,L),serial=0,cap=2*bm.first+10;
 using Item=tuple<int,int,vector<int>>;priority_queue<Item,vector<Item>,greater<Item>>q;q.push({bk,serial++,best});set<vector<int>>seen{best};
 while(!q.empty()&&clock()<deadline){
   auto u=get<2>(q.top());q.pop();auto whole=a.reach(u);set<int>global(whole.begin(),whole.end());map<int,int>fan;for(int x:u)fan[x]++;for(int x:whole)for(int y:a.ch(x))fan[y]++;
   auto ns=(region<0?whole:a.reach({u.at(region)}));
   sort(ns.begin(),ns.end(),[&](int x,int y){return a.dep[x]!=a.dep[y]?a.dep[x]>a.dep[y]:x<y;});
   vector<tuple<double,int,int>> acts;
   for(int x:ns){if(clock()>=deadline)break;if(a.ns[x].op<2)continue;
      auto ys=cutMode?a.cut(x):a.local(x);
      for(int y:ys){auto xn=a.sub(x),yn=a.sub(y);int delta=a.area(xn)-a.area(yn),inter=0;for(int z:yn)if(global.count(z))inter++;
       double f[8]={double(delta),double(a.dep[x]-a.dep[y]),double(inter),double(fan[x]),double(delta*fan[x]),double(yn.size()-inter),double(a.ns[y].op==5),double(a.ns[y].op==6)},sc=0;
       for(int j=0;j<8;j++)sc+=f[j]*fixed_rank[j];acts.emplace_back(-sc,x,y);
      }
   }
   sort(acts.begin(),acts.end());
   for(auto [sc,x,y]:acts){if(clock()>=deadline)break;ev++;auto t=a.replace(u,x,y);if(!seen.insert(t).second)continue;
      auto m=a.metric(t);int k=objective(m,L);if(make_pair(k,m)<make_pair(bk,bm)){bk=k;bm=m;best=t;}if(m.first<=cap)q.push({k,serial++,t});
   }
 }
 return best;
}
extern "C" int native_allocate(const int*in,int count,const int*out,int no,int n,double seconds,int mode,const double*weights,int*onodes,int capacity,int*oout,int*evals,double*elapsed,int*steps){
 try{
  clock_t start=clock(),deadline=start+clock_t(seconds*CLOCKS_PER_SEC);
  Arena a;auto orig=import_nodes(a,in,count,out,no);auto best=a.normalize(orig);int ev=0,L=n+1;
  // local / cut dictionary choices per output cone, plus global local search as a candidate.
  int arms=2*no+1;vector<int>visits(arms),gain(arms);int rounds=0;
  auto cost=[&](const vector<int>&x){return objective(a.metric(x),L);};
  if(mode==0){best=regional_search(a,best,n,-1,false,deadline,ev);rounds=1;}
  else {
    int slices=max(2,min(16,max(no,int(seconds/.0008))));
    while(clock()<deadline&&rounds<slices){
      int selected=0;vector<double>pri(arms,-1e99);
      auto all=a.reach(best);map<int,int>occ;for(int j:all)for(int k:a.ch(j))occ[k]++;for(int j:best)occ[j]++;
      if(mode==1)selected=2*(rounds%no);
      else if(mode==5)selected=(rounds*arms/slices)%arms;
      else{
       for(int arm=0;arm<arms;arm++){
         int reg=arm==2*no?-1:arm/2;bool cutMode=arm<2*no&&arm%2;auto sub=reg<0?all:a.reach({best[reg]});
         int depth=reg<0?a.metric(best).second:a.dep[best[reg]],area=a.area(sub),overlap=0,xorn=0,notn=0;for(int x:sub){if(occ[x]>1)overlap++;xorn+=a.ns[x].op==5;notn+=a.ns[x].op==2;}
         double f[10]={1.0,double(area)/40.0,double(max(0,depth-L))/4.0,double(depth)/12.0,double(overlap)/20.0,double(xorn+notn)/20.0,double(cutMode),double(reg<0),double(gain[arm])/max(1,visits[arm]),sqrt(log(double(rounds+2))/(visits[arm]+1))};
         if(mode==2)pri[arm]=f[1]+2*f[2]+.2*f[4]-.8*f[6]-.1*visits[arm];
         else if(mode==3)pri[arm]=f[8]+2*f[9]+.2*f[1]+.4*f[2]-.5*f[6];
         if(mode>=4){pri[arm]=0;for(int j=0;j<10;j++)pri[arm]+=weights[j]*f[j];}
       }
       selected=max_element(pri.begin(),pri.end())-pri.begin();
      }
      int reg=selected==2*no?-1:selected/2;bool cutMode=selected<2*no&&selected%2;
      int before=cost(best);clock_t local=min(deadline,start+clock_t((rounds+1)*seconds*CLOCKS_PER_SEC/slices));
      if(local<=clock())local=min(deadline,clock()+1);
      best=regional_search(a,best,n,reg,cutMode,local,ev);int after=cost(best);visits[selected]++;gain[selected]+=max(0,before-after);rounds++;
    }
  }
  auto r=a.reach(best);if((int)r.size()>capacity)return -2;map<int,int>m;int k=0;for(int x:r){N z=a.ns[x];m[x]=k;onodes[4*k]=z.op;onodes[4*k+1]=z.op>=2?m.at(z.a):z.a;onodes[4*k+2]=z.op>=3?m.at(z.b):-1;onodes[4*k+3]=z.op==6?m.at(z.c):-1;k++;}
  for(int i=0;i<no;i++)oout[i]=m.at(best[i]);*evals=ev;*elapsed=double(clock()-start)/CLOCKS_PER_SEC;*steps=rounds;return k;
 }catch(...){return -1;}
}

static vector<int> regional_search_units(Arena&a,vector<int> const&initial,int n,int region,bool cutMode,int budget,int&ev){
 vector<int>best=initial;auto bm=a.metric(best);int L=n+1,bk=objective(bm,L),serial=0,cap=2*bm.first+10;
 using Item=tuple<int,int,vector<int>>;priority_queue<Item,vector<Item>,greater<Item>>q;q.push({bk,serial++,best});set<vector<int>>seen{best};
 while(!q.empty()&&ev<budget){
   auto u=get<2>(q.top());q.pop();auto whole=a.reach(u);set<int>global(whole.begin(),whole.end());map<int,int>fan;for(int x:u)fan[x]++;for(int x:whole)for(int y:a.ch(x))fan[y]++;
   auto ns=(region<0?whole:a.reach({u.at(region)}));
   sort(ns.begin(),ns.end(),[&](int x,int y){return a.dep[x]!=a.dep[y]?a.dep[x]>a.dep[y]:x<y;});
   vector<tuple<double,int,int>> acts;
   for(int x:ns){if(ev>=budget)break;if(a.ns[x].op<2)continue;
      auto ys=cutMode?a.cut(x):a.local(x);
      for(int y:ys){auto xn=a.sub(x),yn=a.sub(y);int delta=a.area(xn)-a.area(yn),inter=0;for(int z:yn)if(global.count(z))inter++;
       double f[8]={double(delta),double(a.dep[x]-a.dep[y]),double(inter),double(fan[x]),double(delta*fan[x]),double(yn.size()-inter),double(a.ns[y].op==5),double(a.ns[y].op==6)},sc=0;
       for(int j=0;j<8;j++)sc+=f[j]*fixed_rank[j];acts.emplace_back(-sc,x,y);
      }
   }
   sort(acts.begin(),acts.end());
   for(auto [sc,x,y]:acts){if(ev>=budget)break;ev++;auto t=a.replace(u,x,y);if(!seen.insert(t).second)continue;
      auto m=a.metric(t);int k=objective(m,L);if(make_pair(k,m)<make_pair(bk,bm)){bk=k;bm=m;best=t;}if(m.first<=cap)q.push({k,serial++,t});
   }
 }
 return best;
}

extern "C" int native_region_step(const int*in,int count,const int*out,int no,int n,int region,int cutmode,int budget,int*onodes,int capacity,int*oout,int*evals){
 try{
  if(region>=no||region< -1||budget<1)return -2;
  Arena a;auto orig=import_nodes(a,in,count,out,no);auto norm=a.normalize(orig);int ev=0;
  auto best=regional_search_units(a,norm,n,region,cutmode!=0,budget,ev);
  auto r=a.reach(best);if((int)r.size()>capacity)return -3;map<int,int>m;int k=0;
  for(int x:r){N z=a.ns[x];m[x]=k;onodes[4*k]=z.op;onodes[4*k+1]=z.op>=2?m.at(z.a):z.a;onodes[4*k+2]=z.op>=3?m.at(z.b):-1;onodes[4*k+3]=z.op==6?m.at(z.c):-1;k++;}
  for(int i=0;i<no;i++)oout[i]=m.at(best[i]);*evals=ev;return k;
 }catch(...){return -1;}
}
extern "C" int native_region_observe(const int*in,int count,const int*out,int no,int n,float*result){
 try{
  Arena a;auto o=import_nodes(a,in,count,out,no);auto m=a.metric(o);result[0]=m.first;result[1]=m.second;
  auto whole=a.reach(o);map<int,int>occ;for(int j:whole)for(int k:a.ch(j))occ[k]++;for(int j:o)occ[j]++;
  for(int i=0;i<no;i++){auto sub=a.reach({o[i]});int sh=0;for(int j:sub)sh+=occ[j]>1;result[2+3*i]=a.area(sub);result[3+3*i]=a.dep[o[i]];result[4+3*i]=sh;}
  return 0;
 }catch(...){return -1;}
}
static void residual_features_impl(Arena&a,const vector<int>&o,int n,int step,int initial,const int*visits,const int*gains,float*result){
  const int no=o.size();if(no<1||no>32)throw runtime_error("unsupported output count");
  auto whole=a.reach(o);int maxdep=0;for(int x:o)maxdep=max(maxdep,a.dep[x]);
  pair<int,int>m={a.area(whole),maxdep};int cur=objective(m,n+1);
  vector<int>occ(a.ns.size());vector<uint32_t>membership(a.ns.size(),0);
  // Shared node identities are global; counts match previous reach/children loops.
  for(int x:whole){const N&z=a.ns[x];if(z.op>=2)occ[z.a]++;if(z.op>=3)occ[z.b]++;if(z.op==6)occ[z.c]++;}
  for(int i=0;i<no;i++){occ[o[i]]++;membership[o[i]]|=uint32_t(1)<<i;}
  // Arena ids are topological. A single reverse pass propagates every output cone.
  for(auto it=whole.rbegin();it!=whole.rend();++it){int x=*it;const N&z=a.ns[x];uint32_t bits=membership[x];
    if(z.op>=2)membership[z.a]|=bits;if(z.op>=3)membership[z.b]|=bits;if(z.op==6)membership[z.c]|=bits;}
  struct Stat{int area=0,shared=0,exclusive=0,reconv=0,op[7]={0};};
  array<Stat,32>stats{};
  for(int x:whole){const N&z=a.ns[x];const int gatearea=z.op<2?0:(z.op==6?3:1);
    const bool shared=occ[x]>1,exclusive=!shared&&z.op>=2;
    const bool reconv=z.op>=3&&(occ[z.a]>1||occ[z.b]>1||(z.op==6&&occ[z.c]>1));
    uint32_t bits=membership[x];while(bits){int i=__builtin_ctz(bits);bits&=bits-1;Stat&t=stats[i];
      t.area+=gatearea;t.shared+=shared;t.exclusive+=exclusive;t.reconv+=reconv;t.op[z.op]++;}
  }
  for(int i=0;i<no;i++){const Stat&t=stats[i];int area=t.area,d=a.dep[o[i]],shared=t.shared,exclusive=t.exclusive,reconv=t.reconv;
    float f[24]={(float)n/32,(float)step/8,(float)initial/256,(float)cur/256,(float)m.first/256,(float)m.second/64,
      (float)i/max(1,no-1),(float)area/256,(float)d/64,(float)shared/256,(float)exclusive/256,(float)area/max(1,m.first),
      (float)t.op[2]/64,(float)t.op[3]/64,(float)t.op[4]/64,(float)t.op[5]/64,(float)t.op[6]/64,(float)reconv/64,
      (float)visits[i]/8,(float)gains[i]/128,(float)max(0,d-n-1)/16,(float)t.op[0]/32,(float)no/18,(float)(initial-cur)/128};
    copy(f,f+24,result+24*i);
  }
}
extern "C" int native_residual_features(const int*in,int count,const int*out,int no,int n,int step,int initial,const int*visits,const int*gains,float*result){
 try {Arena a;auto o=import_nodes(a,in,count,out,no);residual_features_impl(a,o,n,step,initial,visits,gains,result);return 0;}catch(...){return -1;}
}
// Flat forest with compact native inference, no candidate evaluation/preview.
extern "C" int native_residual_choose(const float*features,int no,const int*roots,int nt,const int*idx,const float*threshold,const int*left,const int*right,const float*value,float gate,float*best_score){
 try{
  float best=-1e30;int bi=-1;
  for(int i=0;i<no;i++){double v=0;for(int j=0;j<nt;j++){int k=roots[j];while(idx[k]>=0)k=features[24*i+idx[k]]<=threshold[k]?left[k]:right[k];v+=value[k];}float score=float(v/nt);
    if(score>best){best=score;bi=i;}
  }
  *best_score=best;return best>gate?bi:-1;
 }catch(...){return -2;}
}
// V11: one native import per step and identical feature/prediction/decision semantics.
static int residual_hand_region(const float*f,int no,int kind){
 float best=-1e30f;int bi=0;
 for(int i=0;i<no;i++){
  const float*z=f+24*i;float area=z[7],depth=z[8],share=z[9],exclusive=z[10],frac=z[11],xo=z[15],mux=z[16],vis=z[18],gain=z[19],v;
  if(kind==0)v=10.f*area+2.f*depth+.2f*share-vis;
  else if(kind==1)v=-fabsf(frac-.45f)+.15f*depth+.15f*exclusive-.10f*vis;
  else if(kind==2)v=2.f*exclusive+xo+.5f*mux+.5f*share-.4f*vis+.2f*gain;
  else v=gain/max(.125f,vis)+.5f/sqrtf(vis+.125f)+.2f*area;
  if(v>best){best=v;bi=i;}
 }
 return bi;
}
extern "C" int native_fused_step(const int*in,int count,const int*out,int no,int n,int j,int initial,const int*visits,const int*gains,
 int control,const int*roots,int nt,const int*idx,const float*threshold,const int*left,const int*right,const float*value,float gate,
 int*onodes,int capacity,int*oout,int*evals,int*chosen,int*finalcost,float*predicted){
 try {
  Arena a;auto orig=import_nodes(a,in,count,out,no);int region=-1;
  *predicted=0.f;
  if(control<0){
    vector<float>f(24*no);residual_features_impl(a,orig,n,j,initial,visits,gains,f.data());
    region=native_residual_choose(f.data(),no,roots,nt,idx,threshold,left,right,value,gate,predicted);
    if(region < -1)return -4;
  } else {
    // Same list and schedule as v10 core.py CONTROLS.
    bool local=false;int kind=0;
    switch(control){
      case 0:break;
      case 1:local=true;break;
      case 2:local=true;kind=1;break;
      case 3:local=j<1;break;
      case 4:local=j<2;break;
      case 5:local=j<3;break;
      case 6:local=j<4;break;
      case 7:local=j<2;kind=1;break;
      case 8:local=j<3;kind=1;break;
      case 9:local=j<2;kind=2;break;
      case 10:local=j<3;kind=2;break;
      case 11:local=n>16&&j<2;break;
      case 12:local=n>16&&j<3;break;
      case 13:local=n>16&&j<2;kind=1;break;
      case 14:local=n>16&&j<3;kind=2;break;
      case 15:local=j>=2;break;
      case 16:local=true;kind=3;break;
      default:return -5;
    }
    if(local){vector<float>f(24*no);residual_features_impl(a,orig,n,j,initial,visits,gains,f.data());region=residual_hand_region(f.data(),no,kind);}
  }
  auto norm=a.normalize(orig);int ev=0;auto best=regional_search_units(a,norm,n,region,false,32,ev);
  auto r=a.reach(best);if((int)r.size()>capacity)return -3;map<int,int>m;int k=0;
  for(int x:r){N z=a.ns[x];m[x]=k;onodes[4*k]=z.op;onodes[4*k+1]=z.op>=2?m.at(z.a):z.a;onodes[4*k+2]=z.op>=3?m.at(z.b):-1;onodes[4*k+3]=z.op==6?m.at(z.c):-1;k++;}
  for(int i=0;i<no;i++)oout[i]=m.at(best[i]);
  *evals=ev;*chosen=region;*finalcost=objective(a.metric(best),n+1);return k;
 }catch(...){return -1;}
}
