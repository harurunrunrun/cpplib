#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_NEGATIVE_SSSP_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_NEGATIVE_SSSP_HPP_INCLUDED
#include<algorithm>
#include<array>
#include<cassert>
#include<chrono>
#include<climits>
#include<cstddef>
#include<cstdint>
#include<cstdlib>
#include<deque>
#include<memory>
#include<new>
#include<numeric>
#include<random>
#include<stdexcept>
#include<tuple>
#include<type_traits>
#include<utility>
#include<vector>
namespace negative_sssp_rim{
using std::min;using std::max;
using I=long long;
inline constexpr I INF=LLONG_MAX;
struct NegativeCycle{};
inline std::vector<int>restore_path(const std::vector<int>&parent,int t){if(parent.empty()||parent[t]<0)return{};std::vector<int>path;for(;;){path.push_back(t);if(parent[t]==t)break;t=parent[t];}
std::reverse(path.begin(),path.end());return path;}
template<class T>struct LineAllocator{
using value_type=T;using is_always_equal=std::true_type;LineAllocator()noexcept=default;
template<class U>LineAllocator(const LineAllocator<U>&)noexcept{}T*allocate(std::size_t ct){if(ct>SIZE_MAX/sizeof(T))throw std::bad_alloc();
return static_cast<T*>(::operator new(ct*sizeof(T),std::align_val_t(64)));}void deallocate(T*p,std::size_t)noexcept{::operator delete(p,std::align_val_t(64));}
template<class U>bool operator==(const LineAllocator<U>&)const noexcept{return true;}
template<class U>bool operator!=(const LineAllocator<U>&)const noexcept{return false;}};
struct Solver{
using J=int;using B=bool;using Y=__int128_t;static constexpr Y ii=Y(1)<<125;
template<class T>static auto Sz(const T&a){return a.size();}
template<class T>static void Pb(T&a,const typename T::value_type&x){a.push_back(x);}
template<class T>static bool Em(const T&a){return a.empty();}
using u64=std::uint64_t;using ll=long long;using ull=unsigned long long;using ui=unsigned;
using Vi=std::vector<J>;using Vd=std::vector<Y>;using II=std::pair<J,J>;
template<class T>using V=std::vector<T>;
template<class T,class U>static void Z(T&a,U x){std::fill(a.begin(),a.end(),x);}[[noreturn]]static void Q(){throw NegativeCycle{};}
static J tz(u64 x){return __builtin_ctzll(x);}
static J lz(ui x){return __builtin_clz(x);}
template<J W,J L>static void pr(const void*p){__builtin_prefetch(p,W,L);}
struct Ed{J to,id;};
struct Gr{Vi o,so;using Ro=std::vector<Ed,LineAllocator<Ed>>;Ro S;
struct Ra{
using It=Ro::const_iterator;It P,lS;
It begin()const{return P;}
It end()const{return lS;}
J size()const{return J(lS-P);}Ed operator[](J i)const{return P[i];}};Ra operator[](J u)const{return{S.begin()+o[u],S.begin()+(Em(so)?o[u+1]:so[u])};}
void bu(J n,const V<II>&X,B bW,Vi*ic=nullptr){so.clear();o.assign(n+1,0);if(ic){for(auto[u,v]:X){++o[u];++(*ic)[v];}}else{for(auto[u,v]:X)++o[bW?v:u];}
std::partial_sum(o.begin(),o.end(),o.begin());S.resize(Sz(X));for(J i=(J)Sz(X)-1;i>=0;--i){auto[u,v]=X[i];if(bW)std::swap(u,v);S[--o[u]]={v,i};}}};
struct MS{J mn=-1,sf=0;u64 ms=0;V<MS>ch;V<u64>w0,gr;
void bu(J bt){if(bt<=6)return;if(bt<=18){sf=-1;w0.assign(1<<(bt-6),0);gr.assign(1<<max(0,bt-12),0);return;}sf=bt/2;J h0=bt-sf;ch.resize((1<<h0)+1);ch[0].bu(h0);for(J i=1;i<(J)Sz(ch);++i)ch[i].bu(sf);
}
void ie(J x){if(!sf){ms|=u64(1)<<x;mn=tz(ms);}else if(sf<0){J i=x>>6,j=i>>6;if(!w0[i]){gr[j]|=1ULL<<(i&63);ms|=1ULL<<j;}w0[i]|=1ULL<<(x&63);if(mn<0||x<mn)mn=x;}else if(mn<0)mn=x;else{if(x<mn)std::swap(x,mn);
J hi=x>>sf;auto&c=ch[hi+1];if(c.mn<0)ch[0].ie(hi);c.ie(x&((1<<sf)-1));}}
void pm(){if(!sf){ms&=ms-1;mn=ms?tz(ms):-1;}else if(sf<0){J i=mn>>6;w0[i]&=w0[i]-1;if(!w0[i]){J j=i>>6;gr[j]&=gr[j]-1;if(!gr[j]){ms&=ms-1;if(!ms){mn=-1;return;}j=tz(ms);}i=(j<<6)+tz(gr[j]);}
mn=(i<<6)+tz(w0[i]);}else if(ch[0].mn<0)mn=-1;else{J hi=ch[0].mn;auto&c=ch[hi+1];mn=(hi<<sf)+c.mn;c.pm();if(c.mn<0)ch[0].pm();}}};
struct BQ{MS ks;V<ui>hd;V<std::pair<J,ui>>eN;
void iI(J lb){hd.assign(lb,UINT_MAX);ks.bu(32-lz((ui)(lb-1)));}
B empty()const{return ks.mn<0;}
void pu(J k,J u){ui&h=hd[k];if(h==UINT_MAX)ks.ie(k);eN.emplace_back(u,h);h=ui(Sz(eN))-1;}
II pp(){J k=ks.mn;auto[u,nx]=eN[hd[k]];hd[k]=nx;if(nx==UINT_MAX)ks.pm();if(empty())eN.clear();return{k,u};}};
template<class Ke>struct BH{
struct No{Ke ky;J sL=-1,pv,nx;J pa,ch,lt,rt,dg;B mk;};V<No>a;J r0=-1;
void jo(J&h,J u){No&x=a[u];if(h<0){h=u;x.lt=x.rt=u;return;}x.lt=h;x.rt=a[h].rt;a[x.rt].lt=u;a[h].rt=u;}
void da(J&h,J u){No&x=a[u];if(x.lt==u)h=-1;else{if(h==u)h=x.rt;a[x.rt].lt=x.lt;a[x.lt].rt=x.rt;}}
void ad(J u){a[u].pa=-1;a[u].mk=0;jo(r0,u);if(a[u].ky<a[r0].ky)r0=u;}
void fe(J u){a[u].ch=-1;a[u].dg=0;ad(u);}
void ds(J u){J x=u,y=a[x].pa;if(y>=0&&a[y].ky>a[x].ky){for(;;){da(a[y].ch,x);--a[y].dg;ad(x);x=y;y=a[x].pa;if(y<0)break;if(!a[x].mk){a[x].mk=1;break;}}}if(a[u].ky<a[r0].ky)r0=u;}
void er(){J u=r0;da(r0,u);while(a[u].ch>=0){J v=a[u].ch;da(a[u].ch,v);ad(v);}if(r0<0)return;J bi[64];J k=2*bt+2;std::fill(bi,bi+k,-1);while(r0>=0){J v=r0;da(r0,v);J d=a[v].dg;while(bi[d]>=0){J w=bi[d];bi[d]=-1;if(a[w].ky<a[v].ky)std::swap(v,w);
a[w].pa=v;a[w].mk=0;jo(a[v].ch,w);d=++a[v].dg;assert(d<k);}bi[d]=v;}for(J i=0;i<k;i++)if(bi[i]>=0)ad(bi[i]);}
struct Li{J pv,nx;};V<Li>ne;Vi P;ui bs=0;
J oe(J u)const{return ra?a[u].rt:J(a[u].ky);}
struct Go{J parent,pv,size,it[8];};V<Go>gs;J cp=0,av=-1,cr=0,tO[16],be=INT_MAX;ui oc=0;
void fg(){cr=0;av=-1;oc=0;be=INT_MAX;}
J mg(){J g=av;if(g>=0)av=gs[g].pv;else{g=cr++;if(g==J(Sz(gs)))gs.emplace_back();}gs[g].size=0;gs[g].parent=-1;gs[g].pv=-1;return g;}
void rl(J g){gs[g].pv=av;av=g;}
void pU(J g,J u){auto&t=gs[g];assert(t.size<cp);a[u].pa=g;a[u].lt=t.size;t.it[t.size++]=u;}
void tk(J u){auto&t=gs[a[u].pa];J v=t.it[--t.size];t.it[a[u].lt]=v;a[v].lt=a[u].lt;}
J lE(J g)const{const auto&t=gs[g];J u=t.it[0];for(J i=1;i<t.size;i++)if(oe(t.it[i])<oe(u))u=t.it[i];return u;}
J mi()const{J v=-1;for(ui z=oc;z;z&=z-1){J u=lE(tO[__builtin_ctz(z)]);if(v<0||oe(u)<oe(v))v=u;}return v;}
void me(J i,J g){while(oc&(1u<<i)){J h=tO[i];if(gs[g].size>gs[h].size)std::swap(g,h);while(gs[g].size&&gs[h].size<cp){J x=gs[g].it[gs[g].size-1];tk(x);pU(h,x);}if(!gs[g].size){rl(g);tO[i]=h;return;}
J x=gs[g].it[gs[g].size-1];tk(x);J y=lE(h);if(oe(y)<oe(x)){tk(y);pU(h,x);x=y;}gs[h].parent=x;gs[h].pv=a[x].ch;a[x].ch=h;++a[x].dg;if(!gs[g].size){rl(g);oc&=~(1u<<i);}else tO[i]=g;
g=mg();pU(g,x);++i;assert(i<16);}tO[i]=g;oc|=1u<<i;}
void si(J u){J g=mg();pU(g,u);me(a[u].dg,g);}
void oh(J u){J g=a[u].ch;for(J i=a[u].dg-1;i>=0;i--){J nx=gs[g].pv;gs[g].parent=-1;gs[g].pv=-1;if(gs[g].size)me(i,g);else rl(g);g=nx;}a[u].dg=0;a[u].ch=-1;}
void ig(J u){a[u].ch=-1;a[u].dg=0;be=min(be,oe(u));si(u);}
void dp(J u){be=min(be,oe(u));if(gs[a[u].pa].parent<0)return;J hl[16],cn=0,x=u;for(;;){J g=a[x].pa,y=gs[g].parent;tk(x);if(y<0){if(!gs[g].size){oc&=~(1u<<a[x].dg);rl(g);}break;}if(gs[g].size>=cp/2)break;
hl[cn++]=y;x=y;}si(u);while(cn){J v=hl[--cn];oh(v);si(v);}}
J eg(){J u=mi(),g=a[u].pa;assert(oe(u)==be);tk(u);if(!gs[g].size){oc&=~(1u<<a[u].dg);rl(g);}oh(u);be=oc?oe(mi()):INT_MAX;return u;}J bt=0,ra=0,lv=0,aC=0,de=0;J bk=0,ct=0;ui ac=0;Vi hd;V<u64>mK;
void iI(J lb,J n){J p=32-lz(ui(lb-1));bt=1;while(2*bt*bt*bt<p*p)++bt;lv=(p+bt-1)/bt;ra=1<<bt;cp=1<<min(3,(lv+3)/2);assert(bt<=8&&lv<=4&&cp<=8);de=lv;bk=lv*ra;
a.resize(n);hd.assign(bk+1,-1);mK.assign((bk+63)/64,0);ne.resize(n);P.assign(bk+1,-1);}
B empty()const{return ct==0&&aC==0;}
J pl(ui ky)const{ui x=ky^ac;if(!x)return bk;J i=(31-lz(x))/bt;return i<de?bk:i*ra+J((ky>>(i*bt))&(ra-1));}
J cd(ui k)const{ui x=k^bs;if(!x)return 0;J i=(31-lz(x))/bt;return 1+i*ra+J((k>>(i*bt))&(ra-1));}
void bc(J u,J c){J v=P[c];ne[u]={-1,v};if(v>=0)ne[v].pv=u;P[c]=u;a[u].rt=c;}
void uc(J u){auto[p,q]=ne[u];if(p>=0)ne[p].nx=q;else P[a[u].rt]=q;if(q>=0)ne[q].pv=p;}
void lc(J u,J c){if(a[u].rt==c)return;assert(c<a[u].rt);uc(u);bc(u,c);dp(u);}
B rf(J ca){if(!be)return 1;if(ca!=INT_MAX&&cd(ca)<be)return 0;J c=be,v=P[c];assert(v>=0);ui nx=ui(ca);for(J u=v;u>=0;u=ne[u].nx)nx=min(nx,ui(a[u].ky));assert(nx>bs&&cd(nx)==c);bs=nx;while(P[c]>=0){J u=P[c];lc(u,cd(a[u].ky));}
return be==0;}
void ln(J u,J b){No&x=a[u];x.pv=-1;x.nx=hd[b];x.sL=b;if(x.nx>=0)a[x.nx].pv=u;hd[b]=u;if(b==bk){++ct;x.rt=-1;if(de&&ct<=ra){bc(u,cd(x.ky));ig(u);}}else{mK[b>>6]|=u64(1)<<(b&63);aC|=1<<(b>>6);}}
void un(J u){No&x=a[u];J b=x.sL;if(x.nx>=0)a[x.nx].pv=x.pv;if(x.pv>=0)a[x.pv].nx=x.nx;else hd[b]=x.nx;x.sL=-1;if(b==bk)--ct;else if(hd[b]<0){mK[b>>6]&=~(u64(1)<<(b&63));if(!mK[b>>6])aC&=~(1<<(b>>6));
}}
void ex(){while(de&&ct>ra){--de;for(J v=hd[bk];v>=0;v=a[v].nx)if(a[v].rt>=0)P[a[v].rt]=-1;fg();ct=0;J u=hd[bk];hd[bk]=-1;while(u>=0){J t=a[u].nx;ln(u,pl(a[u].ky));u=t;}}}
void pu(J k,J u){if(empty()){ac=bs=0;de=lv;}assert(ui(k)>=ac&&ui(k)>=bs);No&x=a[u];if(x.sL>=0){assert(k<x.ky);if(x.sL==bk){assert(de&&pl(k)==bk);x.ky=k;lc(u,cd(k));return;}un(u);}
x.ky=k;ln(u,pl(k));ex();}
B ry(J ca){while(!ct&&aC){J m=__builtin_ctz(ui(aC)),b=64*m+tz(mK[m]);J i=b/ra,j=b%ra;ull pE=ac;pE=(pE>>((i+1)*bt))<<((i+1)*bt);pE|=(u64(j)<<(i*bt));if(pE>ui(ca))return 0;
ac=ui(pE);de=i;bs=max(bs,ac);while(hd[b]>=0){J u=hd[b];un(u);ln(u,bk);}ex();}return ct&&(de?rf(ca):a[hd[bk]].ky<=ca);}
II pp(){J u=de?eg():hd[bk];if(de){assert(a[u].rt==0);uc(u);}un(u);return{a[u].ky,u};}};
struct SQ{V<ui>hd;V<u64>li,sm;V<std::pair<J,ui>>ce;ui cu=0,ct=0;
void iI(J lb){hd.assign(lb,UINT_MAX);li.assign((ui(lb)+63)/64,0);sm.assign((ui(lb)+4095)/4096,0);}
void pu(J x,J u){ui g=ui(x)>>6;if(!ct||(g>>6)<cu)cu=g>>6;if(!li[g])sm[g>>6]|=u64(1)<<(g&63);++ct;li[g]|=u64(1)<<(x&63);ce.emplace_back(u,hd[x]);hd[x]=ui(Sz(ce)-1);}
II pp(){while(!sm[cu])++cu;ui g=64*cu+tz(sm[cu]);ui x=64*g+tz(li[g]);auto[u,nx]=ce[hd[x]];hd[x]=nx;if(nx==UINT_MAX){li[g]&=li[g]-1;if(!li[g])sm[cu]&=sm[cu]-1;}if(!--ct)ce.clear();return{J(x),u};}
};
struct AQ{SQ sc;B us=0,ws=0;BQ lI;BH<J>ho;V<char>hv;J lb=0,th=0;
void iI(J bd,J n){assert(empty());if(lb&&lb!=bd){lI=BQ{};sc=SQ{};if(!Em(ho.a)){ho.fg();ho.iI(bd,n);}}lb=bd;J p=32-lz(ui(bd-1)),r=1;J t=max(1,Solver::l2(p));while(2*r*r*r<p*p)++r;
th=max(1,8*((p+r-1)/r)/t);hv.resize(n);}
B empty()const{return!sc.ct&&Em(lI)&&Em(ho);}
void pu(J ky,J u){assert(0<=ky&&ky<lb);if(us){if(Em(sc.hd))sc.iI(lb);sc.pu(ky,u);return;}if(hv[u]){if(Em(ho.a))ho.iI(lb,J(Sz(hv)));ho.pu(ky,u);}else{if(Em(lI.hd))lI.iI(lb);lI.pu(ky,u);}}
II pp(){if(us)return sc.pp();J ca=Em(lI)?INT_MAX:lI.ks.mn;if(ho.ry(ca))return ho.pp();return lI.pp();}}bq;int n;Gr G,re;V<II>X;Vd w,d,p;Vi O,le,hp,tM;Vi parent;V<char>iN,iq,mk;
// Count random draws (including rejected samples) and graph searches across all scales.
struct WorkLimit{};
struct Random:std::mt19937_64{
    using std::mt19937_64::mt19937_64;
    ll left=LLONG_MAX;
    void charge(ll amount){if((left-=amount)<0)throw WorkLimit{};}
    result_type operator()(){charge(1);return std::mt19937_64::operator()();}
}rn;
Vd ta(){return std::move(d);}bool used_scaling=0;
static J cc(J n){if(n<1||n>INT_MAX/4)throw std::out_of_range("vertex count");return n;}B sa=0;
void sT(J s){if(sa)throw std::logic_error("Use a fresh Solver for each run");if(unsigned(s)>=unsigned(n))throw std::out_of_range("source");sa=1;}
explicit Solver(int n,u64 seed=std::chrono::steady_clock::now().time_since_epoch().count()):n(cc(n)),d(n,ii),hp(n),parent(n,-1),iq(n),mk(n),rn(seed){}
void reserve_edges(int m){if(m<0||m>INT_MAX-n)throw std::out_of_range("edge count");X.reserve(m);w.reserve(m);}
void add(int u,int v,long long cost){if(unsigned(u)>=unsigned(n)||unsigned(v)>=unsigned(n)||Sz(X)>=unsigned(INT_MAX-n))throw std::out_of_range("edge");X.emplace_back(u,v);Pb(w,cost);}
std::vector<int>path_to(int t)const{if(unsigned(t)>=unsigned(n))throw std::out_of_range("target");return restore_path(parent,t);}
void im(J u,J v,Y nd,J h){d[v]=nd;hp[v]=hp[u]+1;if(hp[v]>h)Q();}
B qi(J l,J r,J h,J s,ll bU){std::deque<J>q;for(J i=l;i<r;++i){J u=O[i];d[u]=(s<0||u==s)?0:ii;hp[u]=0;iq[u]=1;}J i=l;while(i<r||!Em(q)){J u;if(i<r)u=O[i++];else{u=q.front();q.pop_front();}iq[u]=0;if(d[u]==ii)continue;
bU-=1LL+G[u].size();if(bU<0){for(;i<r;++i)iq[O[i]]=0;for(J v:q)iq[v]=0;return 0;}for(auto[v,e]:G[u])if(iN[v]&&d[u]+w[e]<d[v]){if(v==s||v==u)Q();if(s>=0)parent[v]=u;im(u,v,d[u]+w[e],h);if(!iq[v]){iq[v]=1;Pb(q,v);}
}}return 1;}
B sw(J s,J rN=-1){const J N=J(Sz(O));for(J u:O)mk[u]=(d[u]!=ii);if(rN<0)rN=l2(N);for(J rD=0;rD<rN+2;++rD){B cg=0;for(J pS=0;pS<2;++pS){for(J i=0;i<N;++i){J u=O[pS?N-1-i:i];if(!mk[u])continue;
mk[u]=0;for(auto[v,e]:G[u])if(d[u]+w[e]<d[v]){if(v==s||u==v)Q();im(u,v,d[u]+w[e],N-1);parent[v]=u;mk[v]=1;cg=1;}}}if(!cg)return 1;}for(J v:O)mk[v]=0;mk[s]=2;for(J v:O)if(!mk[v]&&d[v]!=ii){J x=v;while(!mk[x]){mk[x]=1;x=parent[x];}if(mk[x]==1)Q();for(x=v;mk[x]==1;x=parent[x])mk[x]=2;
}for(J v:O)mk[v]=0;return 0;}
Vi bA(const Gr&g,J x,J R){auto&q=bq;
const ll price=q.us?1:1+l2(1+l2(n));
if(q.us)rn.charge(1+R/4096);
Vi sn;tM[x]=0;q.pu(0,x);while(!Em(q)){auto[a,u]=q.pp();if(tM[u]!=a)continue;Pb(sn,u);rn.charge(price*(1LL+g[u].size()));for(auto[v,e]:g[u])if(iN[v]&&le[e]<=R-a){if(a+le[e]<tM[v]){tM[v]=a+le[e];q.pu(tM[v],v);}
}}for(J u:sn)tM[u]=INT_MAX;return sn;}
static J l2(J x){return x<=1?0:32-lz((ui)(x-1));}Vi pi,ni;V<char>mp;J pk=0;
J pP(J l,J r,J s0){if(Em(pi)){pi.resize(n);ni.resize(n);mp.resize(n);}Vi tD;tD.reserve(r-l);for(J i=l;i<r;i++){J u=O[i];ni[u]=pi[u]=mp[u]=0;}for(J i=l;i<r;i++)for(auto[v,e]:G[O[i]])if(w[e]<0)++ni[v];for(J i=l;i<r;i++)if(!ni[O[i]])Pb(tD,O[i]);
J M=0;for(J i=0;i<J(Sz(tD));i++){J u=tD[i];M=min(M,pi[u]);for(auto[v,e]:G[u])if(w[e]<0){pi[v]=min(pi[v],pi[u]+J(w[e]));if(!--ni[v])Pb(tD,v);}}if(J(Sz(tD))!=r-l)Q();
const J sz=min(-M,2*s0);Vi hd(sz+1,-1);V<II>lk;auto pu=[&](J u,J ky){pi[u]=ky;J j=J(Sz(lk));lk.emplace_back(u,hd[ky]);hd[ky]=j;};for(J u:tD)pu(u,max(0,sz+pi[u]));for(J z=0;z<=sz;++z)while(hd[z]>=0){auto[u,nx]=lk[hd[z]];hd[z]=nx;if(pi[u]!=z)continue;for(auto[v,e]:G[u])if(w[e]>=0&&z+w[e]<pi[v])pu(v,z+J(w[e]));
}J k=0;for(J u:tD)if(!mp[u])for(auto[v,e]:G[u])if(!mp[v]&&pi[u]+w[e]<pi[v]){assert(w[e]<0);mp[u]=mp[v]=1;k+=2;break;}if(k>=s0){for(J u:tD)pi[u]=0;k=s0;}return k;}V<char>nG;Vi nh;J nl=0;
J mf=1;struct Pr{J l,r,h;};V<Pr>sp(J l,J r,J H,J bs,J ss,J sg,J h,J size){J a=l,b=r;J lg=l2(bs);J exp=min(lg,1<<sg);J ca=J(min<ll>(size,(16LL*lg)<<exp));J k=1+l2(ca);
J rad=H/mf;auto wd=[&](J i){return rad/(8*ss)+rad/(16<<i);};J D=wd(sg),lo=0;for(J j=sg+1;j<ss;++j)lo+=wd(j);Vi cs(O.begin()+l,O.begin()+r);std::shuffle(cs.begin(),cs.end(),rn);
V<Pr>pR;std::uniform_int_distribution<J>dw(0,2*D-1);J tr=0;for(J x:cs)if(iN[x]&&nG[x]){if(tr==ca)break;++tr;J z;do{z=dw(rn);for(J i=1;i<k&&z;++i)z=min(z,dw(rn));}while(z>=D);
J R=lo+z;auto A=bA(G,x,R),C=bA(re,x,R);J na=0,nc=0;for(J v:A)na+=nG[v];for(J v:C)nc+=nG[v];B bg=4LL*na>3LL*size;B bC=4LL*nc>3LL*size;if(bg!=bC)(bg?A:C).clear();for(J u:A)mk[u]=1;for(J u:C)if(mk[u])mk[u]=2;
J st=a;for(J u:C)if(!mk[u])O[a++]=u;if(a>st)Pb(pR,{st,a,h});st=a;for(J u:C)if(mk[u])O[a++]=u;if(a>st)Pb(pR,{st,a,H/2});J end=b;for(J u:A)if(mk[u]==1)O[--b]=u;if(b<end)Pb(pR,{b,end,h});for(J u:C)iN[u]=0;for(J u:A)iN[u]=mk[u]=0;
}if(a<b){Pb(pR,{a,b,-1});for(J u:cs)if(iN[u]){O[a++]=u;iN[u]=0;}}return pR;}
struct Wa{J gn,hp,ng;};V<Wa>pd;
void mr(J l,J r,J h,J lb=-1){J ct=r-l;if(Em(pd))pd.resize(n);Vi sd,fi,hd;V<II>lk;sd.reserve(ct);fi.reserve(ct);for(J i=l;i<r;i++){J u=O[i];d[u]=0;pd[u]={0,0,0};Pb(sd,u);}auto ee=[&](J u,J v,J e){auto&c=pd[v];Y df=d[v]-d[u]-w[e];if(c.gn<0||df<=c.gn)return 0;
J lN=hp[u]+1,ns=nh[u]+J(w[e]<0);if(lN>h||ns>nl||u==v)Q();assert(df<=2*ct);c={J(df),lN,ns};return 1;};B P=1;J pK=0;while(!Em(sd)){if(lb>=0&&!P&&!lb--)Q();
const J sz=P?2*ct:pK;
B dl=P||sz<=64+4LL*J(Sz(sd));
if(dl){hd.assign(sz+1,-1);lk.clear();}
// A summary word covers 4096 keys. Switch queues when the scan would exceed the seed count.
bq.us=dl||sz/4096<=J(Sz(sd));
const ll price=bq.us?1:1+l2(1+l2(n));
J cr=0;auto ky=[&](J v){return(P?-J(p[v]):pK)-pd[v].gn;};auto pu=[&](J v){J a=ky(v);assert(a>=0&&a<=sz);if(dl){J z=J(Sz(lk));lk.emplace_back(v,hd[a]);hd[a]=z;
}else bq.pu(a,v);};for(J v:sd)pu(v);fi.clear();while(1){J a,u;if(dl){while(cr<=sz&&hd[cr]<0)++cr;if(cr>sz)break;a=cr;auto x=lk[hd[a]];u=x.first;hd[a]=x.second;}else{if(Em(bq))break;
std::tie(a,u)=bq.pp();}auto&f=pd[u];if(f.gn<0||a!=ky(u))continue;d[u]-=f.gn;hp[u]=f.hp;nh[u]=f.ng;f.gn=-1;Pb(fi,u);rn.charge(price*(1LL+G[u].size()));for(auto[v,e]:G[u])if(iN[v]&&pd[v].gn>=0&&w[e]+p[u]>=p[v]&&ee(u,v,e))pu(v);}for(J u:fi)pd[u].gn=0;
sd.clear();pK=0;for(J u:fi)for(auto[v,e]:G[u])if(iN[v]&&w[e]+p[u]<p[v]){B fe=pd[v].gn==0;if(ee(u,v,e)){if(fe)Pb(sd,v);pK=max(pK,pd[v].gn);}}P=0;}}
void sv(J l,J r,J hc,J bs=0,J sg=0,J H=0){if(!bs){if(Em(nG)){nG.resize(n);nh.resize(n);}for(J i=l;i<r;i++)nG[O[i]]=0;for(J i=l;i<r;i++){J u=O[i];if(!nG[u])for(auto[v,e]:G[u])if(w[e]<0&&!nG[v]){nG[u]=nG[v]=1;break;}
}}J h=min(hc,r-l-1),s0=0;ll vl=r-l;for(J i=l;i<r;i++){J u=O[i];iN[u]=1;vl+=G[u].size();s0+=nG[u];}if(!bs){if(3LL*(r-l)>=n){J z=l;for(J u=n-1;u>=0;--u)if(iN[u])O[z++]=u;assert(z==r);}
bq.ws=2LL*s0*s0<=4096LL*vl*(1+l2(s0));pk=pP(l,r,s0);bq.iI(J(min(4LL*(r-l),6LL*max(1,s0)+1)),n);for(J i=l;i<r;i++){J u=O[i];bq.hv[u]=1LL+G[u].size()+re[u].size()>=bq.th;}J lg=1+l2(s0);if(s0&&pk<=lg*(1+l2(lg))){nl=2*s0;J h0=0;for(J i=l;i<r;i++)h0=max(h0,pi[O[i]]);for(J i=l;i<r;i++){J u=O[i];p[u]=pi[u]-h0;}
mr(l,r,h,2*pk);for(J i=l;i<r;i++){J u=O[i];p[u]=d[u];iN[u]=0;}return;}}if(sg==0){bs=s0;H=min(h,2*s0);}if(!s0){for(J i=l;i<r;i++){J u=O[i];p[u]=0;iN[u]=0;}return;}
J ss=1+l2(l2(bs));J sM=max(32,8*ss*mf);ll wl=4*vl;if(!qi(l,r,h,-1,h<=sM?LLONG_MAX:wl)){B lr=bq.ws||1LL*s0*H<=4096LL*vl;if(2*s0<=sM){for(J i=l;i<r;i++)p[O[i]]=0;}else{if(Em(tM))tM.assign(n,INT_MAX);
bq.us=lr;auto pR=sp(l,r,H,bs,ss,sg,h,s0);for(auto[a,b,g]:pR){if(g<0)sv(a,b,h,bs,sg+1,H);else sv(a,b,g,-1);for(J i=a;i<b;i++)p[O[i]]-=2*(a-l);}for(J i=l;i<r;i++)iN[O[i]]=1;}
nl=2*s0;mr(l,r,h);}for(J i=l;i<r;i++){J u=O[i];p[u]=d[u];iN[u]=0;}}bool rounded=0;
Vd dd(J s){BH<Y>h;h.bt=l2(J(Sz(O)));h.a.resize(n);h.a[s].ky=d[s]=0;parent[s]=s;h.fe(s);while(h.r0>=0){J u=h.r0;h.er();for(auto[v,e]:G[u]){Y z=d[u]+w[e];if(z>=d[v])continue;
B P=d[v]==ii;h.a[v].ky=d[v]=z;parent[v]=u;if(P)h.fe(v);else h.ds(v);}}return ta();}
Vd dj(J s){Z(d,ii);Z(parent,-1);if(Sz(w)>8*Sz(O))return dd(s);Vi ps(n,-1),he;auto ud=[&](J v){J i=ps[v];if(i<0){i=(J)Sz(he);Pb(he,v);}while(i>0&&d[v]<d[he[(i-1)/2]]){J a=he[(i-1)/2];he[i]=a;ps[a]=i;i=(i-1)/2;}
he[i]=v;ps[v]=i;};d[s]=0;parent[s]=s;ud(s);while(!Em(he)){J u=he.front(),lS=he.back();he.pop_back();ps[u]=-1;if(!Em(he)){J i=0,lm=(J)Sz(he);while(2*i+1<lm){J j=2*i+1;if(j+1<lm&&d[he[j+1]]<d[he[j]])++j;if(d[lS]<=d[he[j]])break;
he[i]=he[j];ps[he[i]]=i;i=j;}he[i]=lS;ps[lS]=i;}for(auto[v,e]:G[u])if(d[u]+w[e]<d[v]){d[v]=d[u]+w[e];parent[v]=u;ud(v);}}return ta();}
template<B Lg=0>B dr(J s,Y ca=0){d[s]=0;O.reserve(n);Pb(O,s);for(J v=0;v<n;++v)if(v!=s&&!hp[v])Pb(O,v);for(std::size_t i=0;i<Sz(O);++i){J u=O[i];Y du=d[u];for(auto[v,e]:G[u])if(!Lg||w[e]<=ca){if(du!=ii&&du+w[e]<d[v]){if(v==s)Q();
d[v]=du+w[e];parent[v]=u;}if(v!=s&&--hp[v]==0)Pb(O,v);}}if((J)Sz(O)==n)return 1;O.clear();return 0;}
B ld(J s){Y M=0,h0=0;for(Y x:w){M=min(M,x);h0=max(h0,x);}Y ca=-2*M;if(M==0||h0<=ca)return 0;Z(hp,0);for(J i=0;i<(J)Sz(w);++i)if(w[i]<=ca)++hp[X[i].second];Z(d,ii);if(dr<1>(s,ca)){B vd=1;for(J i=0;i<(J)Sz(w);++i)if(w[i]>ca){auto[u,v]=X[i];if(d[u]!=ii&&d[u]+w[i]<d[v]){if(v==s)Q();
vd=0;}}if(vd)return 1;}O.clear();return 0;}
Y of(J s){Y M=0;iN.assign(n,0);
struct Fr{J u,i,end;};V<Fr>sk;sk.reserve(n);auto vt=[&](J v){iN[v]=1;Pb(sk,{v,G.o[v],G.o[v+1]});};vt(s);O.reserve(n);while(!Em(sk)){auto&f=sk.back();if(f.i==f.end){Pb(O,f.u);sk.pop_back();continue;}
auto[v,e]=G.S[f.i++];M=min(M,w[e]);if(!iN[v])vt(v);}std::reverse(O.begin(),O.end());return M;}
void lh(Y ca){Vi oe,sk,at(n);oe.reserve(Sz(O));for(J r0:O)if(!mk[r0]){Pb(sk,r0);mk[r0]=1;while(!Em(sk)){J u=sk.back();if(at[u]==G[u].size()){Pb(oe,u);sk.pop_back();continue;}
auto[v,e]=G[u][at[u]++];if(!mk[v]&&w[e]<=ca){mk[v]=1;Pb(sk,v);}}}for(J u:O)mk[u]=0;std::reverse(oe.begin(),oe.end());O.swap(oe);}
void cm(){Vi ps(n,-1),ke;ke.reserve(Sz(w));J ue=0;for(J u:O){J st=ue;for(auto[v,e]:G[u]){if(ps[v]<st){ps[v]=ue;Pb(ke,e);++ue;}else{J&id=ke[ps[v]];if(w[e]<w[id])id=e;}}}if(ue==(J)Sz(w))return;
V<II>E;Vd W;E.reserve(ue);W.reserve(ue);for(J i=0;i<ue;++i){J e=ke[i];Pb(E,X[e]);Pb(W,w[e]);}X.swap(E);w.swap(W);G.bu(n,X,0);}
Vd sP(J s,Y M){const J N=J(Sz(O));Vi on(n,-1),fr;fr.reserve(N);for(J u:O)hp[u]=0;for(J u:O)for(auto z:G[u])++hp[z.to];for(J u:O)if(u==s||hp[u]>=2){on[u]=J(Sz(fr));Pb(fr,u);}
J k=J(Sz(fr)),sr=on[s];J pe=J(Sz(w))-N+k;Solver su(k,rn());su.reserve_edges(pe);Vi oi;oi.reserve(pe);for(J i=0;i<k;i++){d[fr[i]]=0;parent[fr[i]]=-1;}parent[s]=s;for(J i=0;i<(J)Sz(fr);i++){J u=fr[i];for(auto[v,e]:G[u]){if(v==s||hp[v]>=2){Pb(oi,e);su.X.emplace_back(on[u],on[v]);
Pb(su.w,d[u]+w[e]);}else{on[v]=on[u];parent[v]=u;d[v]=d[u]+w[e];Pb(fr,v);}}}assert(J(Sz(fr))==N&&J(Sz(su.w))==pe);su.parent[sr]=sr;su.G.bu(k,su.X,0);su.iN.assign(k,1);su.O.reserve(k);
auto sc=[&](){su.O.clear();for(J u:O)if(u==s||hp[u]>=2)Pb(su.O,on[u]);return su.qi(0,k,k-1,sr,4LL*(k+pe))||su.sw(sr,l2(N));};Vd an;auto dI=[&](){for(Y x:w)if(x>-2*M)return 1;return 0;};if(sc()||(M<0&&dI()&&(lh(-2*M),sc())))an=std::move(su.d);else{su.O.clear();Z(su.hp,0);
Z(su.parent,-1);Z(su.d,ii);an=su.br(sr);used_scaling=su.used_scaling;rounded=su.rounded;if(Em(an))Q();}for(J u:fr)d[u]+=an[on[u]];for(J e:oi){auto[u,v]=X[e];if(parent[v]<0&&on[u]==su.parent[on[v]]&&d[u]+w[e]==d[v])parent[v]=u;
}return ta();}
void rs(J s,Vi&t0,[[maybe_unused]]J N){Z(parent,-1);parent[s]=s;t0.clear();Pb(t0,s);for(J i=0;i<(J)Sz(t0);i++){J u=t0[i];for(auto[v,e]:G[u])if(parent[v]<0&&d[u]+w[e]==d[v]){parent[v]=u;Pb(t0,v);}
}assert(J(Sz(t0))==N);}
B ti(J s,J N,ll vo,Y M){if(qi(0,N,N-1,s,8*vo)||sw(s))return 1;lh(-2*M);return qi(0,N,N-1,s,4*vo)||sw(s);}
Vd rw(J s){p.swap(d);d.resize(n);for(J u:O)for(auto[v,e]:G[u])w[e]+=p[u]-p[v];auto an=dj(s);for(J v:O)an[v]+=p[v]-p[s];return an;}B dc=0;
Vd kr(J s,Y M){J N=J(Sz(O));ll vo=N+(ll)Sz(w);if(32LL*((ll)Sz(w)-N+1)>=N){if(qi(0,N,N-1,s,8*vo))return ta();if(M<0){auto dF=O;lh(-2*M);if(qi(0,N,N-1,s,4*vo))return ta();O.swap(dF);}}re.bu(n,X,1);if(2LL*((ll)Sz(w)-N+1)>=N)V<II>().swap(X);
Vi ci(n,-1),vx,o(1,0),in(n),od(n);V<char>fl;ll wk=0;vx.reserve(N);for(J r0:O)if(ci[r0]<0){J c=J(Sz(fl)),st=J(Sz(vx));Pb(vx,r0);ci[r0]=c;for(J i=st;i<(J)Sz(vx);++i){for(auto[v,e]:re[vx[i]])if(ci[v]<0){ci[v]=c;Pb(vx,v);}
}J nc=J(Sz(vx))-st;J ec=0,a=0,b=0;for(J i=st;i<(J)Sz(vx);++i){J u=vx[i];for(auto[v,e]:G[u])if(ci[v]==c){if(u==v){if(w[e]<0)Q();continue;}++in[v];++od[u];++ec;}}for(J i=st;i<(J)Sz(vx);++i){J u=vx[i];a+=(in[u]>1);b+=(od[u]>1);}
Pb(o,J(Sz(vx)));Pb(fl,b<a);if(nc>1){J k=max(1,min(a,b));wk+=1LL*k*(ec-nc+k);}}ll R=(ll)Sz(w)-N+1;B tn=(2*R<N);ll ca=vo*(2+l2(N));if(tn)ca=min(ca,vo+2*R*(2+l2(N)));dc=wk<=ca;if(!dc){if(tn)return sP(s,M);if(!M)return dj(s);
const B dn=Sz(w)>8ULL*N;B fa=dn&&qi(0,N,N-1,-1,4*vo);if(!fa){if(ti(s,N,vo,M))return ta();if(!dn)fa=qi(0,N,N-1,-1,4*vo);}if(fa)return rw(s);}Z(d,ii);d[s]=0;Vd dt(n);Vi ow(n,-1),t0;
struct Ar{J u,v;Y wt;};V<Ar>ar;for(J c=0;c<(J)Sz(fl);++c){J l=o[c],r=o[c+1];if(r-l>1){B back=fl[c];const Gr&g=back?re:G;const auto&dg=back?od:in;t0.clear();ar.clear();for(J i=l;i<r;++i){J u=vx[i];if(dg[u]>1)Pb(t0,u);
}if(Em(t0))Pb(t0,vx[l]);J k=J(Sz(t0));for(J i=0;i<k;++i)ow[t0[i]]=i;for(J i=0;i<(J)Sz(t0);++i){J u=t0[i];for(auto[v,e]:g[u])if(ci[v]==c&&v!=u){if(dg[v]>1||v==t0[0]){J a=ow[u],b=ow[v];if(back)std::swap(a,b);
Pb(ar,{a,b,dt[u]+w[e]});}else{assert(ow[v]<0);ow[v]=ow[u];dt[v]=dt[u]+w[e];Pb(t0,v);}}}assert((J)Sz(t0)==r-l);auto pO=[&](J u){if(d[u]==ii)return;for(auto[v,e]:G[u])if(ci[v]==c&&d[u]+w[e]<d[v])d[v]=d[u]+w[e];
};auto fr=[&](){if(!back){for(J i=k;i<r-l;++i)pO(t0[i]);}else{for(J i=r-l-1;i>=k;--i)pO(t0[i]);}};fr();if(dc){for(J i=0;i<k;++i)hp[t0[i]]=0;for(J pS=0;pS<k;++pS){B cg=0;for(auto[a,b,wt]:ar){J u=t0[a],v=t0[b];if(d[u]!=ii&&d[u]+wt<d[v]){im(u,v,d[u]+wt,k-1);cg=1;}
}if(!cg)break;if(pS==k-1)Q();}}else{Y bs=ii;J sr=-1,sd=0;for(J i=0;i<k;++i)if(d[t0[i]]!=ii){sr=i;++sd;bs=min(bs,d[t0[i]]);}assert(sd>0);Solver su(k+(sd>1),rn());
su.reserve_edges(J(Sz(ar))+(sd>1?sd:0));auto a2=[&](J a,J b,Y wt){su.X.emplace_back(a,b);Pb(su.w,wt);};for(auto[a,b,wt]:ar)a2(a,b,wt);if(sd>1){sr=k;for(J i=0;i<k;++i)if(d[t0[i]]!=ii)a2(k,i,d[t0[i]]-bs);
}auto an=su.br(sr);used_scaling|=su.used_scaling;rounded|=su.rounded;if(Em(an))Q();for(J i=0;i<k;++i)d[t0[i]]=bs+an[i];}for(J i=0;i<k;++i)pO(t0[i]);fr();}for(J i=l;i<r;++i){J u=vx[i];assert(d[u]!=ii);for(auto[v,e]:G[u])if(ci[v]!=c)d[v]=min(d[v],d[u]+w[e]);
}}rs(s,t0,N);return ta();}
struct Pl{ll va=LLONG_MAX;J pA=-1,le=0;};
B tw(J s,V<Pl>&a){auto&e=G.S;
struct Pi{ll df;J mt[2];};V<Pi>wk(n);Z(hp,-1);for(J u=0;u<n;u++){J j=2*u;if(e[j].to==e[j+1].to)return 0;wk[u].df=1LL*e[j].id-e[j+1].id;for(J i=0;i<2;i++){J v=e[j+i].to;if(v==u)return 0;J k=hp[v];if(k==-2)return 0;if(k<0)hp[v]=j+i;else{wk[k/2].mt[k&1]=j+i;wk[u].mt[i]=k;hp[v]=-2;}
}}for(J u=0;u<n;u++){auto&t=wk[u];J a0=t.mt[0],a1=t.mt[1];if(a0/2==u)continue;auto&y=wk[a0/2];y.df+=(a0&1)?t.df:-t.df;y.mt[a0&1]=a1;wk[a1/2].mt[a1&1]=a0;}V<Ed>nx(n);for(J u=n-1;u>=0;--u){J k=wk[u].mt[0];J i=hp[u]=k/2==u?(wk[u].df>0):(hp[k/2]==(k&1));
nx[u]=e[2*u+i];}J u=s,le=0;ll tt=0;a[s]={0,s,0};do{auto[v,c]=nx[u];tt+=c;++le;if(v==s)break;a[v]={tt,u,le};u=v;}while(1);if(tt<0)Q();if(le!=n)return 0;for(J i=0;i<n;i++)for(J j=2*i;j<2*i+2;j++)if(a[i].va+e[j].id<a[e[j].to].va)return 0;
return 1;}
B cv(J s,V<Pl>&a,B&tc){const B fu=Sz(G.S)==2u*ui(n);auto&o=G.o;
struct Pa{Ed ed[2];J pq[2];J pc=-1;};auto rd=[&](J u){J dE=0;for(auto e:G[u])if(e.to!=u&&o[e.to+1]-o[e.to]<=8)for(auto z:G[e.to])if(z.to==u){++dE;break;}return dE;};auto g2=[&](J u,Pa&p)->B{if(o[u+1]-o[u]>8)return 0;
J ct=0;for(auto e:G[u]){J v=e.to;if(u==v)continue;B ok=fu;if(!ok&&o[v+1]-o[v]<=8)for(auto z:G[v])if(z.to==u){ok=1;break;}if(ok){if(ct==2){J k=0;for(auto z:G[u])if(z.to!=u&&o[z.to+1]-o[z.to]<=8){for(auto f:G[z.to])if(f.to==u){if(rd(z.to)==2){if(k==2)return 0;
p.ed[k++]=z;}break;}}return k==2&&p.ed[0].to!=p.ed[1].to;}p.ed[ct++]=e;}}return ct==2&&p.ed[0].to!=p.ed[1].to;};Pa pb;if(!g2(s,pb))return 0;tc=1;auto rC=[&](){for(auto e:pb.ed){B fn=0;for(auto z:G[e.to])if(z.to==s){fn=1;break;}if(!fn)return 0;
}V<std::array<Ed,2>>nx;if(!fu)nx.resize(n);for(J u=0;u<n;u++){if(fu){J v=G.S[2*u].to,z=G.S[2*u+1].to;if(v==u||z==u||v==z)return 0;continue;}if(u+12<n){for(auto e:G[u+12])if(o[e.to+1]!=o[e.to])pr<0,2>(G.S.data()+o[e.to]);
}Pa p;if(!g2(u,p))return 0;nx[u]={p.ed[0],p.ed[1]};}
struct St{J v,fW,back;};V<St>pt(n);auto ro=[&](J v){return fu?std::array<Ed,2>{G.S[2*v],G.S[2*v+1]}:nx[v];};J x=s,y=s;Ed e=pb.ed[0],z=pb.ed[1];ll f=0,b=0;for(J j=0;j<n/2;j++){J u=e.to,v=z.to;auto a0=ro(u),a1=ro(v);
J i=a0[0].to==x?0:1,k=a1[0].to==y?0:1;if(a0[i].to!=x||a1[k].to!=y)return 0;if(1LL*e.id+a0[i].id<0||1LL*z.id+a1[k].id<0)Q();if(u==s||v==s||(u==y&&v==x))return 0;if((u==v)!=(2*j+2==n))return 0;
pt[j]={u,e.id,a0[i].id};pt[n-1-j]={y,a1[k].id,z.id};f+=1LL*e.id+a1[k].id;b+=1LL*z.id+a0[i].id;x=u;y=v;e=a0[i^1];z=a1[k^1];}if(n%2){if(e.to!=y||z.to!=x)return 0;if(1LL*e.id+z.id<0)Q();
pt[n/2]={y,e.id,z.id};f+=e.id;b+=z.id;}if(min(f,b)<0)Q();a[s]={0,s,0};J lS=s;ll fw=0,bw=b;for(J j=0;j<n-1;j++){if(j+16<n)pr<1,3>(a.data()+pt[j+16].v);J v=pt[j].v;fw+=pt[j].fW;bw-=pt[j].back;if(fw<=bw)a[v]={fw,lS,j+1};else a[v]={bw,pt[j+1].v,n-1-j};
lS=v;}if(fu)return 1;for(J i=0;i<n;i++){ll du=a[i].va;for(auto[v,c]:G[i])if(du+c<a[v].va)return 0;}return 1;};if(rC())return 1;if(fu)return tw(s,a);V<Pa>op(n);Vi xr(n);Z(hp,0);for(J u=0;u<n;++u){if(!g2(u,op[u]))return 0;for(auto[v,c]:op[u].ed){if(++hp[v]>2)return 0;
xr[v]^=u;}}for(J u=0;u<n;++u)for(J i=0;i<2;i++)op[u].pq[i]=xr[op[u].ed[i].to]^u;Vi l1;l1.reserve(n);for(J st=0;st<n;st++)if(op[st].pc<0){l1.clear();ll df=0;J u=st,t=-1;do{Pa&x=op[u];J i=x.ed[0].to==t;x.pc=i;Pb(l1,u);
df+=1LL*x.ed[i].id-x.ed[1-i].id;t=x.ed[i].to;u=x.pq[i];}while(u!=st);if(df>0)for(J v:l1)op[v].pc^=1;}J u=s,cn=0;ll tt=0;a[s]={0,s,0};for(;;){auto[v,c]=op[u].ed[op[u].pc];tt+=c;++cn;if(v==s)break;
a[v]={tt,u,cn};u=v;}if(tt<0)Q();if(cn!=n)return 0;for(J v=0;v<n;v++){ll du=a[v].va;for(auto[z,c]:G[v])if(du+c<a[z].va)return 0;}return 1;}
B fy(J s){const J m=J(Sz(w));if(m<2*n)return 0;for(Y x:w)if(x<INT_MIN||x>INT_MAX)return 0;auto&o=G.o;auto&S=G.S;o.assign(n+1,0);for(auto[u,v]:X)++o[u];J fx=n>=64?o[0]:0;for(J u=0;u<n;++u){if(o[u]<2)return 0;if(o[u]!=fx)fx=0;
}std::partial_sum(o.begin(),o.end(),o.begin());S.resize(m);if(fx&&fx<=8){for(J i=m-1;i>=0;--i){if(i>=24)pr<1,1>(S.data()+fx*X[i-24].first);auto[u,v]=X[i];S[--o[u]]={v,J(w[i])};}
}else for(J i=m-1;i>=0;--i){if(i>=40)pr<1,3>(o.data()+X[i-40].first);if(i>=20)pr<1,1>(S.data()+o[X[i-20].first]-1);auto[u,v]=X[i];S[--o[u]]={v,J(w[i])};}return fc(s,fx);}
template<J D>B fo(J s,V<Pl>&a){const J m=J(Sz(G.S));auto&o=G.o;auto&S=G.S;Vi q(n+1);J f=0,b=1;q[0]=s;a[s]={0,s,0};ll bU=6LL*(m+n);while(f!=b){J u=q[f++];if(f>n)f=0;if constexpr(D==0){if(n>=64&&(b>=f?b-f:b-f+n+1)>31){J i=f+31;if(i>n)i-=n+1;pr<0,2>(o.data()+q[i]);
i=f+17;if(i>n)i-=n+1;pr<0,3>(a.data()+q[i]);pr<0,2>(S.data()+o[q[i]]);i=f+6;if(i>n)i-=n+1;J y=q[i];J pA=a[y].pA;if(pA>=0)pr<0,3>(a.data()+pA);J j=o[y],k=min(8,o[y+1]-j);for(J t=0;t<k;t++)pr<0,3>(a.data()+S[j+t].to);
}}if constexpr(D>0)if((b>=f?b-f:b-f+n+1)>19){J i=f+(D>=5?16:19);if(i>n)i-=n+1;J x=q[i];pr<0,2>(S.data()+D*x);if constexpr(D>=5&&D!=8)pr<0,2>(S.data()+D*x+D-1);pr<0,3>(a.data()+x);i=f+(D>=5?4:5);if(i>n)i-=n+1;
J y=q[i];J pA=a[y].pA;if(pA>=0)pr<0,3>(a.data()+pA);J ps=D*y;for(J t=0;t<D;t++)pr<0,3>(a.data()+S[ps+t].to);}J begin=D?D*u:o[u];J end=D?begin+D:o[u+1];if((bU-=1+end-begin)<0)break;
auto&x=a[u];J de=x.le=std::abs(x.le);if(a[x.pA].le<0)continue;ll va=x.va;for(J i=begin;i<end;++i){if constexpr(D==0)if(i<end-18)pr<0,3>(a.data()+S[i+18].to);auto[v,c]=S[i];ll nd=va+c;auto&y=a[v];if(nd>=y.va)continue;if(v==s||v==u||de+1>=n)Q();if(y.va!=LLONG_MAX&&y.pA>=0){if(x.pA==v||a[x.pA].pA==v)Q();}if(y.le>=0){q[b++]=v;if(b>n)b=0;}
y={nd,u,-de-1};}}return f==b&&bU>=0;}
struct Sm{J va=INT_MAX,link=0;};template<J D>B sf6(J s){static_assert(D>=5&&D<=8);auto&S=G.S;V<Sm>a(n);Vi q(n+1);J f=0,b=1;q[0]=s;a[s]={0,-s-1};ll left=6LL*n;while(f!=b){if(!--left)return 0;
J u=q[f++];if(f>n)f=0;constexpr J lead=D==6?24:(D==5||D==7)?21:16;if((b>=f?b-f:b-f+n+1)>lead+3){J i=f+lead;if(i>n)i-=n+1;J x=q[i];pr<0,2>(S.data()+D*x);if constexpr(D!=8)pr<0,2>(S.data()+D*x+D-1);
pr<0,3>(a.data()+x);i=f+(D==6?8:(D==5||D==7)?6:4);if(i>n)i-=n+1;J y=q[i];pr<0,3>(a.data()+(-a[y].link-1));for(J t=0;t<D;t++)pr<0,3>(a.data()+S[D*y+t].to);}auto&x=a[u];
x.link=-x.link;J p1=x.link-1,p2=a[p1].link;if(p2<0)continue;J va=x.va;for(J t=0;t<D;++t){auto[v,c]=S[D*u+t];J nd;if(__builtin_add_overflow(va,c,&nd)||nd==INT_MAX)return 0;auto&y=a[v];if(nd>=y.va)continue;
if(v==s||v==u||p1==v||p2==v+1){Q();}if(y.link>=0){q[b++]=v;if(b>n)b=0;}y={nd,-u-1};}}for(J i=0;i<n;i++){d[i]=a[i].link?Y(a[i].va):ii;parent[i]=a[i].link-1;}return 1;}
B pt4(J s){struct Row{Y va;Ed next[4];J dg,ls,par,size;};for(J u=0;u<n;++u)if(G.o[u+1]-G.o[u]>4)return 0;std::vector<Row,LineAllocator<Row>>a(n);Vi ic(n);for(auto e:G.S)++ic[e.to];for(J u=0;u<n;++u){auto&row=a[u];
for(auto e:G[u])row.next[row.size++]=e;}for(J flip=0;flip<2;++flip){for(J v=0;v<n;++v){a[v].dg=ic[v];a[v].ls=0;a[v].va=ii;}a[s].va=0;a[s].par=s;J u=s,step=0;B valid=1;while(u>=0&&valid){Row&x=a[u];x.ls=-1;++step;
J best=INT_MAX,age=INT_MAX,pick=-1;for(J j=0;j<x.size;++j){auto[v,c]=x.next[j];Row&y=a[v];Y nd=x.va+c;if(nd<y.va){if(v==s||v==u)Q();if(y.ls<0){valid=0;break;}y.va=nd;y.par=u;}if(y.ls<0)continue;J k=--y.dg;
if(k<best||(k==best&&(y.ls<age||(flip&&y.ls==age)))){pick=v;best=k;age=y.ls;}y.ls=step;}u=pick;}if(valid&&step==n){for(J i=0;i<n;++i){d[i]=a[i].va;parent[i]=a[i].par;}return 1;}}return 0;}
B fc(J s,J fx=0){if(!fx&&Sz(G.S)>3ULL*n&&Sz(G.S)<4ULL*n&&G.o[s+1]-G.o[s]<=3&&pt4(s))return 1;
if(fx>=5&&fx<=8){if(fx==5?sf6<5>(s):fx==6?sf6<6>(s):fx==7?sf6<7>(s):sf6<8>(s))return 1;}const J m=J(Sz(G.S));V<Pl>a(n);auto ou=[&](){for(J i=0;i<n;++i){d[i]=a[i].va==LLONG_MAX?ii:Y(a[i].va);parent[i]=a[i].pA;}return 1;};if(n>=64&&m>=3LL*n&&m<=8LL*n&&G.o[s+1]-G.o[s]<=8){J q[256]={s},P=0,lS=1;a[s]={0,s,1};B la=1;while(la&&P!=lS){J u=q[P++&255];auto&x=a[u];x.le=2;if(P<lS){J t=q[P&255];if(G.o[t]<m)pr<0,2>(G.S.data()+G.o[t]);
}for(auto[v,c]:G[u]){ll cA=x.va+c;auto&y=a[v];if(cA>=y.va)continue;if(v==u||v==s)Q();if(y.le==2){la=0;continue;}if(!y.le){if(lS-P>=32){la=0;break;}q[lS++&255]=v;}y={cA,u,1};}}if(la)return ou();if(lS<=256){for(J i=0;i<lS;++i)a[q[i]]=Pl{};}else Z(a,Pl{});
}B tc=0;if(m<=8LL*n&&cv(s,a,tc))return ou();if(tc){Z(hp,0);Z(a,Pl{});}B ok;switch(fx){case 2:ok=fo<2>(s,a);break;case 3:ok=fo<3>(s,a);break;case 4:ok=fo<4>(s,a);break;case 5:ok=fo<5>(s,a);break;
case 6:ok=fo<6>(s,a);break;case 7:ok=fo<7>(s,a);break;case 8:ok=fo<8>(s,a);break;default:ok=fo<0>(s,a);}if(ok)return ou();mk[s]=2;for(J v=0;v<n;++v)if(a[v].pA>=0&&!mk[v]){J u=v;while(!mk[u]){mk[u]=1;u=a[u].pA;}if(mk[u]==1)Q();for(u=v;mk[u]==1;u=a[u].pA)mk[u]=2;
}Z(mk,0);return 0;}
struct Ri{ll c=0;J v=-1;B sn=0;};
B ri(J s,J m){V<Ri>nx(n);for(J i=0;i<m;++i){if(i+24<m)pr<1,3>(nx.data()+X[i+24].first);auto[u,v]=X[i];ll c=(ll)w[i];auto&t=nx[u];if(t.v<0||c<t.c){t.v=v;t.c=c;}}J u=s;Y wt=0;V<II>pt;pt.reserve(n);for(J i=0;i<n;++i){auto&e=nx[u];if(e.sn)return 0;e.sn=1;if(i+1==n){if(e.v==s&&wt+e.c<0)Q();
break;}if(e.v<0)return 0;wt+=e.c;if(e.v==s){if(wt<0)Q();return 0;}pt.emplace_back(u,e.v);u=e.v;}d[s]=0;wt=0;for(J i=0;i<n-1;i++){if(i+20<n-1){auto[v,x]=pt[i+20];pr<0,3>(nx.data()+v);
pr<1,3>(d.data()+x);}auto[a,b]=pt[i];wt+=nx[a].c;d[b]=wt;}for(J i=0;i<m;++i){if(i+28<m){auto[u,v]=X[i+28];pr<0,3>(d.data()+u);pr<0,3>(d.data()+v);}auto[a,b]=X[i];if(d[a]+w[i]<d[b]){if(a==b||b==s)Q();
Z(d,ii);return 0;}}parent[s]=s;for(auto[a,b]:pt)parent[b]=a;return 1;}
B vp(J s){for(J i=0;i<(J)Sz(X);++i){auto[x,y]=X[i];if(d[x]!=ii&&d[x]+w[i]<d[y]){if(y==s)Q();for(J j=0;x!=s;++j,x=parent[x])if(x==y||j>=n)Q();Z(hp,0);Z(d,ii);Z(parent,-1);parent[s]=s;return 0;}}
return 1;}
struct Ne{J v=-1;ll c=0;};
// A zero-cost edge from s to every vertex gives initial distances of zero.
B try_dag(J s){
    const J m=J(Sz(w));
    V<char> seen(n);
    seen[s]=1;
    Y loss=0;
    for(J e=0;e<m;++e){
        auto [u,v]=X[e];
        if(u==s){
            if(w[e]<0)return 0;
            if(!w[e])seen[v]=1;
        }else if(w[e]<0)loss-=w[e];
    }
    if(std::find(seen.begin(),seen.end(),0)!=seen.end())return 0;

    // A simple path or cycle containing an edge of weight >= loss cannot be negative.
    struct Row{ll value=0;J pred=-1,head=-1,in=0;};
    struct Arc{ll cost;J to,next;};
    V<Row> row(n);
    V<Arc> edges;
    edges.reserve(m-n+1);
    for(J e=0;e<m;++e){
        auto [u,v]=X[e];
        if(u==s||w[e]>=loss)continue;
        if(u==v){if(w[e]<0)Q();continue;}
        edges.push_back({ll(w[e]),v,row[u].head});
        row[u].head=J(edges.size())-1;
        ++row[v].in;
    }
    Vi q;
    q.reserve(n);
    for(J u=0;u<n;++u)if(!row[u].in)Pb(q,u);
    for(J i=0;i<J(q.size());++i){
        J u=q[i];
        for(J j=row[u].head;j!=-1;j=edges[j].next){
            J v=edges[j].to;
            ll z=row[u].value+edges[j].cost;
            if(z<row[v].value){
                if(v==s)Q();
                row[v].value=z;
                row[v].pred=u;
            }
            if(!--row[v].in)Pb(q,v);
        }
    }
    if(J(q.size())<n)return 0;
    for(J u=0;u<n;++u){
        d[u]=row[u].value;
        parent[u]=row[u].pred<0?s:row[u].pred;
    }
    return 1;
}
B sy(J s){
struct Rw{J v=-1,dE=0;ll wt=0;};const J m=J(Sz(w));J ct=1;d[s]=0;auto reset=[&](){Z(d,ii);Z(parent,-1);parent[s]=s;return 0;};for(J j=0;j<m;j++)if(X[j].first==s){J v=X[j].second;if(w[j]>=d[v])continue;if(v==s)Q();if(d[v]==ii)++ct;
d[v]=w[j];parent[v]=s;}if(ct<n)return reset();V<Rw>a(n);for(J j=0;j<m;j++){auto[u,v]=X[j];if(u==s||v==s)continue;Y z=w[j]-d[v];if(z>-d[u])continue;if(u==v){if(w[j]<0)Q();continue;}auto&r=a[u];if(r.v<0||z<r.wt-d[r.v]){r.v=v;r.wt=(ll)w[j];}
}for(auto&x:a)if(x.v>=0)++a[x.v].dE;auto g0=[&](J u){J v=a[u].v;Y z=d[u]+a[u].wt;if(z<d[v]){d[v]=z;parent[v]=u;}return v;};for(J j=0;j<n;++j)if(a[j].dE==0){J u=j;while(a[u].v>=0){a[u].dE=-1;u=g0(u);if(--a[u].dE)break;
}}for(J j=0;j<n;++j)if(a[j].dE>0){J u=j;Y sU=0;do{a[u].dE=-1;sU+=a[u].wt;u=g0(u);}while(u!=j);if(sU<0)Q();do{u=g0(u);}while(u!=j);}for(J j=0;j<m;++j){auto[u,v]=X[j];if(d[u]+w[j]<d[v]){if(v==s||v==u)Q();
return reset();}}return 1;}J bl=0;
B za(J s){const J m=J(Sz(w));if(m<n||n<2)return 0;J th=max(8,2*(m/n));for(auto e:X)++hp[e.first];Vi tm(n,-1),rp;for(J u=0;u<n;u++)if(hp[u]>=th){tm[u]=bl++;Pb(rp,u);}ll vl=0;for(J x:rp)vl+=hp[x];if(!bl||vl+bl<n)return 0;for(auto[u,v]:X)if(hp[u]>=th&&hp[v]<th){if(tm[v]!=-1&&tm[v]!=tm[u])return 0;
tm[v]=tm[u];}if(std::find(tm.begin(),tm.end(),-1)!=tm.end())return 0;
struct Ar{J v=-1;ll wt=0;};V<Ar>nx(n);for(J j=0;j<m;j++){auto[u,v]=X[j];if(tm[u]!=tm[v]||u==v)continue;auto&a=nx[u];if(a.v<0||w[j]<a.wt)a={v,(ll)w[j]};}V<char>ba(bl);J ct=0;for(J i=0;i<bl;i++){J b=rp[i],u=b;Y x=0;do{if(d[u]!=ii||nx[u].v<0)return 0;
++ct;d[u]=x;x+=nx[u].wt;parent[nx[u].v]=u;u=nx[u].v;}while(u!=b);if(x>0)return 0;ba[i]=x<0;}if(ct!=n)return 0;Vi dE(bl),P(bl,-1),ln(m);for(J j=0;j<m;++j){auto[u,v]=X[j];J a=tm[u],b=tm[v];if(a==b){if(d[u]+w[j]<d[v])ba[a]=1;
}else{++dE[b];ln[j]=P[a];P[a]=j;}}Vd di(bl,ii);Vi en(bl,-1),qu;di[tm[s]]=-d[s];for(J i=0;i<bl;++i)if(!dE[i])Pb(qu,i);for(J i=0;i<J(Sz(qu));++i){J a=qu[i];if(ba[a]&&di[a]!=ii)Q();for(J j=P[a];j!=-1;j=ln[j]){auto[u,v]=X[j];J b=tm[v];if(di[a]!=ii){Y x=di[a]+d[u]+w[j]-d[v];if(x<di[b]){di[b]=x;en[b]=j;}
}if(!--dE[b])Pb(qu,b);}}if((J)Sz(qu)!=bl)return 0;for(J u=0;u<n;u++){Y x=di[tm[u]];if(x==ii){d[u]=ii;parent[u]=-1;}else d[u]+=x;}for(J e:en)if(e>=0)parent[X[e].second]=X[e].first;parent[s]=s;
return 1;}
B ph(J s){if(n<64||Sz(w)<std::size_t(n-1))return 0;if(32LL*((ll)Sz(w)-n+1)<n){V<Ne>nx(n);for(auto[u,v]:X)++hp[v];for(J i=0;i<(J)Sz(X);++i){auto[u,v]=X[i];if(hp[v]==1||nx[u].v<0)nx[u]={v,(ll)w[i]};
}d[s]=0;J u=s;while(1){auto[v,c]=nx[u];if(v<0)break;if(parent[v]!=-1){if(d[u]+c<d[v])Q();break;}parent[v]=u;d[v]=d[u]+c;u=v;}}else{J ct=0;for(auto[u,v]:X)ct+=u==s;if(ct<n/2)return 0;if(ct>=n-1&&try_dag(s))return 1;if(ct>=n-1&&Sz(w)>=std::size_t(2*n)&&ri(s,J(Sz(w))))return 1;if(ct>=n-1&&(ll)Sz(w)>=3LL*n-8&&sy(s))return 1;
V<Ne>nx(n);d[s]=0;for(J i=0;i<(J)Sz(X);++i){auto[u,v]=X[i];ll c=(ll)w[i];if(u==s){if(c<d[v]){if(v==s)Q();d[v]=c;parent[v]=s;}}else if(nx[u].v<0||c<nx[u].c)nx[u]={v,c};}for(J i=0;i<2*n;++i){J u=i<n?i:2*n-1-i;auto[v,c]=nx[u];if(v<0||d[u]==ii)continue;
Y nd=d[u]+c;if(nd<d[v]){if(v==s||u==v)Q();d[v]=nd;parent[v]=u;}}}return vp(s);}
B tr(J s){Z(d,ii);Z(parent,-1);struct State{J dg,ls;};V<State>a(n);Vi od;od.reserve(n);for(J flip=0;flip<2;flip++){for(J v=0;v<n;v++)a[v]={hp[v],0};J u=s;od.clear();d[s]=0;parent[s]=s;B dirty=0;while(u>=0){Pb(od,u);a[u].ls=-1;
J pick=-1,best=INT_MAX,age=INT_MAX;for(auto[v,e]:G[u]){auto&x=a[v];if(x.ls>=0){J k=--x.dg;if(k<best||(k==best&&(x.ls<age||(flip&&x.ls==age)))){best=k;age=x.ls;pick=v;}x.ls=J(od.size());}Y nd=d[u]+w[e];if(nd>=d[v])continue;
if(v==s||u==v){Q();}if(x.ls<0)dirty=1;d[v]=nd;parent[v]=u;}u=pick;}if(J(od.size())==n){if(dirty){dirty=0;for(J x:od)a[x].ls=0;for(J x:od){a[x].ls=-1;for(auto[v,e]:G[x]){Y nd=d[x]+w[e];if(nd>=d[v])continue;
if(v==s||x==v){Q();}if(a[v].ls<0)dirty=1;d[v]=nd;parent[v]=x;}if(dirty)break;}}if(!dirty){return 1;}}Z(d,ii);Z(parent,-1);}parent[s]=s;return 0;}
static V<ll>fd(Vd a){for(Y&x:a)if(x==ii)x=INF;return{a.begin(),a.end()};}
std::vector<I>run(int s,bool tried=false){return fd(rU(s,tried));}
Vd rU(J s,B tried){sT(s);try{parent[s]=s;if(ph(s))return ta();if(Sz(w)>=2u*ui(n)){if(za(s)){return ta();}Z(hp,0);if(bl){Z(parent,-1);parent[s]=s;Z(d,ii);}}if(!tried&&fy(s))return ta();
G.bu(n,X,0,&hp);if(tr(s)||dr(s)||ld(s))return ta();Y M=of(s);cm();return kr(s,M);}catch(NegativeCycle&){parent.clear();return{};}}
struct Tr{
using U=u64;V<U>tO;std::unique_ptr<U[]>bo;std::unique_ptr<J[]>hd;Vi ln;
void iI(J sl,J m){tO.assign((sl+4095)/4096,0);bo.reset(new U[(sl+63)/64]);hd.reset(new J[sl]);ln.resize(m);}
void pu(J x,J e){J g=x>>6,h=g>>6;U a=U(1)<<(g&63),b=U(1)<<(x&63);if(!(tO[h]&a)){tO[h]|=a;bo[g]=0;}ln[e]=(bo[g]&b)?hd[x]:-1;hd[x]=e;bo[g]|=b;}
J tk(J&x,J end){while(x<=end){J g=x>>6,h=g>>6;U ms=tO[h]&(~U(0)<<(g&63));if(!ms){x=(h+1)<<12;continue;}J a=(h<<6)+tz(ms);if((a<<6)>end)return-1;U b=bo[a];if(a==g)b&=~U(0)<<(x&63);if(!b){x=(a+1)<<6;continue;}
J y=(a<<6)+tz(b);if(y>end)return-1;x=y;J P=hd[y];bo[a]&=~(U(1)<<(y&63));if(!bo[a])tO[h]&=~(U(1)<<(a&63));return P;}return-1;}};B ef=0;
std::vector<I>run_integer(int s){sT(s);ef=1;return fd(br(s));}
B gt(J s){if(n>(1<<25))return 0;const J N=J(Sz(O)),m=J(Sz(w));ll et=0,vo=N+1LL*m;const ll bU=vo*(1+l2(N));const J lb=J(min(1LL<<27,4096LL*bU));Vd up(n,ii);Vi wk;wk.reserve(N);Pb(wk,s);up[s]=0;for(J i=0;i<N;++i){J u=wk[i];for(auto[v,e]:G[u])if(up[v]==ii){up[v]=up[u]+w[e];Pb(wk,v);}
}auto rq=[&](J e)->Y{auto[u,v]=X[e];return w[e]+up[u]-up[v];};Y g=0;B px=0;for(J e=0;e<m;++e){Y x=rq(e);if(x<0){px=1;if(X[e].second==s||X[e].first==X[e].second)Q();x=-x;}if(g!=1)while(x){Y r=g%x;g=x;x=r;}
}Vi gn(n);auto fs=[&](){Z(d,ii);for(J u:O)d[u]=up[u]-g*gn[u];rs(s,wk,N);return 1;};if(!px)return fs();auto cq=[&](J e)->Y{Y z=rq(e);return g==1?z:z/g;};Vi ca(n),st(n);J tt=0;{Vi l0(n);for(J j=0;j<m;++j){J v=X[j].second;Y z=-cq(j);if(z>l0[v])l0[v]=J(min<Y>(z,lb+1));
}ll D=0;for(J u:O)D+=l0[u];D=min(D,lb+1LL);for(J u:O)ca[u]=J(D);ca[s]=0;Gr back;back.bu(n,X,1);Vd rE(n,ii);rE[s]=0;wk.clear();Pb(wk,s);for(std::size_t i=0;i<Sz(wk);++i){J u=wk[i];Y bd=up[u]+rE[u];if(bd<0)Q();
ca[u]=J(min<Y>(ca[u],bd/g));for(auto[v,e]:back[u])if(rE[v]==ii){rE[v]=rE[u]+w[e];Pb(wk,v);}}for(J v:O){if(ca[v]>=lb-tt)return 0;st[v]=tt;tt+=ca[v]+1;}}Tr ev;ev.iI(tt,m);auto sC=[&](J e,Y c){auto[u,v]=X[e];Y P=Y(gn[v])+c+1;if(P<=ca[u])ev.pu(st[u]+J(max<Y>(0,P)),e);
};for(J j=0;j<m;++j)sC(j,cq(j));Vi lS(n,-1);V<char>eq(n,0);std::deque<J>q;for(J u:O){Pb(q,u);eq[u]=1;}while(!Em(q)){J u=q.front();q.pop_front();eq[u]=0;
J x=st[u]+lS[u]+1,end=st[u]+gn[u];lS[u]=gn[u];for(;;){J e=ev.tk(x,end);if(e<0)break;while(e>=0){if(++et>bU)return 0;J nx=ev.ln[e],v=X[e].second;Y c=cq(e),z=gn[u]-c;if(z>gn[v]){if(z>ca[v]||v==u||v==s)Q();
gn[v]=J(z);if(!eq[v]){eq[v]=1;Pb(q,v);}}sC(e,c);e=nx;}++x;}}return fs();}Y dv=1;
Y nm(J s,Y&M,Vd&rm){Vi q;q.reserve(Sz(O));Pb(q,s);Z(parent,-1);d[s]=0;parent[s]=s;Y g=0;for(std::size_t i=0;i<Sz(q);i++){J u=q[i];for(auto[v,e]:G[u]){Y t=d[u]+w[e];if(parent[v]<0){parent[v]=u;d[v]=t;Pb(q,v);
}else{Y x=t<d[v]?d[v]-t:t-d[v];while(x){Y r=g%x;g=x;x=r;}if(g==1)return 1;}}}if(!g)return 0;rm.resize(n);for(J v:O){Y x=d[v]%g;rm[v]=x<0?x+g:x;}M=0;for(J i=0;i<J(Sz(w));i++){auto[u,v]=X[i];Y x=w[i]+rm[u]-rm[v];assert(x%g==0);
w[i]=x/g;M=min(M,w[i]);}return g;}B wp(const Gr&al,const Vi&vs,const Vd&wt,Vd&po,Y A){const J N=J(Sz(vs));for(J v:vs){Y z=po[v];d[v]=z/A-(z%A<0);hp[v]=0;iq[v]=1;}
ll bU=4LL*(N+(ll)Sz(wt));std::deque<J>q;J i=N;while(i||!Em(q)){J u;if(i){--i;u=(N==n?i:vs[i]);}else{u=q.front();q.pop_front();}iq[u]=0;if((bU-=1+al[u].size())<0){for(J v:vs)iq[v]=0;return 0;}for(auto[v,e]:al[u])if(d[u]+wt[e]<d[v]){if(u==v)Q();
im(u,v,d[u]+wt[e],N-1);if(!iq[v]){iq[v]=1;if(!Em(q)&&d[v]<d[q.front()])q.push_front(v);else Pb(q,v);}}}for(J v:vs)po[v]=d[v];return 1;}ll fb=LLONG_MAX;B rr(const Gr&al,const Vi&vs,const Vd&wt,Vd&po,Y A,J K){std::deque<J>q;for(J v:vs){Y y=po[v];d[v]=y/A-(y%A<0);hp[v]=0;iq[v]=1;
parent[v]=0;}std::size_t j=0;while(j<Sz(vs)||!Em(q)){J u;if(j<Sz(vs))u=vs[j++];else{u=q.front();q.pop_front();}iq[u]=0;if((fb-=1LL+al[u].size())<0){for(J y:vs)iq[y]=0;return 0;}Y du=d[u]+hp[u];for(auto[v,e]:al[u]){Y x=du+wt[e]-d[v];if(x>=hp[v])continue;if((parent[v]=parent[u]+1)>=J(Sz(vs)))Q();if(x<-K){for(J y:vs)iq[y]=0;
return 0;}hp[v]=J(x);if(!iq[v]){iq[v]=1;Pb(q,v);}}}for(J v:vs){po[v]=d[v]+hp[v];}return 1;}Vi sh,is,ls;V<char>vi;Vi td;
void sH(){ll vl=Sz(O);for(J u:O){iN[u]=1;vl+=G[u].size();}const J q=J(Sz(O));B o0=qi(0,q,q-1,-1,4LL*vl);for(J u:O)iN[u]=0;if(o0){for(J u:O)p[u]=d[u];return;}if(Em(sh)){sh.resize(n);is.resize(n);ls.resize(n);vi.resize(n);td.resize(n);}
Vi tp,ry,f0;tp.reserve(q);ry.reserve(q);f0.reserve(q);for(J u:O){is[u]=ls[u]=vi[u]=0;sh[u]=J(d[u]);td[u]=re[u].size();for(auto a:re[u]){if(w[a.id]<=0)++is[u];}if(!td[u])Pb(f0,u);else if(!is[u])Pb(ry,u);
}while(!Em(f0)||!Em(ry)){auto&l1=Em(f0)?ry:f0;J u=l1.back();l1.pop_back();if(vi[u])continue;Pb(tp,u);vi[u]=1;for(auto[v,e]:G[u])if(!vi[v]){--td[v];if(w[e]<=0)--is[v];if(!td[v])Pb(f0,v);else if(w[e]<=0&&!is[v])Pb(ry,v);
}}if(J(Sz(tp))!=q)Q();for(J i=0;i<q;i++){J u=tp[i];vi[u]=0;td[u]=i;}Vi hd;V<II>lk;J M=0;for(J u:O)M=min(M,sh[u]);const J floor=-2*(q-1);const J rN=1+l2(q);B cl=0;for(J rD=0;rD<rN;rD++){B go=0;for(J u:tp){for(auto[v,e]:G[u]){Y va=sh[u]+w[e];if(va>=sh[v])continue;if(v==u||va<floor)Q();if(td[v]<td[u])go=1;
sh[v]=J(va);M=min(M,sh[v]);}}if(!go){cl=1;break;}hd.assign(1-M,-1);lk.clear();auto pU=[&](J u,J va){sh[u]=va;J z=va-M;J j=J(Sz(lk));lk.emplace_back(u,hd[z]);hd[z]=j;};for(J u:O)pU(u,sh[u]);for(J z=M;z<=0;z++)while(hd[z-M]>=0){auto[u,nx]=lk[hd[z-M]];hd[z-M]=nx;if(sh[u]!=z)continue;for(auto[v,e]:G[u])if(z+le[e]<sh[v])pU(v,z+le[e]);
}B vI=0;for(J u:tp){for(auto[v,e]:G[u])if(w[e]<0&&sh[u]+w[e]<sh[v]){vI=1;break;}if(vI)break;}if(!vI){cl=1;break;}}if(cl){for(J u:O)p[u]=sh[u];return;}J bd=0;for(J u:O)for(auto[v,e]:G[u]){w[e]+=sh[u]-sh[v];if(w[e]<0){assert(w[e]>=-2);J b=-J(w[e]);if(b>ls[v]){bd+=b-ls[v];ls[v]=b;}
}}for(J u:O)p[u]=0;if(bd){Vi ol;ol.swap(O);auto ft=[&](Gr&g){for(J u:ol){J ps=g.o[u];for(auto[v,e]:g[u])if(w[e]<bd){g.S[ps++]={v,e};le[e]=J(max<Y>(0,w[e]));if(!vi[u]){vi[u]=1;Pb(O,u);}}
g.so[u]=ps;}};ft(G);ft(re);J ct=J(Sz(O));sv(0,ct,ct-1);ol.swap(O);}for(J u:O){p[u]+=sh[u];assert(p[u]>=-2LL*(q-1)&&p[u]<=0);}}
Vd br(J s){try{parent[s]=s;G.bu(n,X,0,&hp);if((ef&&tr(s))||dr(s))return ta();Y M=of(s);cm();J N=(J)Sz(O);if(ef&&gt(s))return ta();if(M==0)return dj(s);const ll vo=N+(ll)Sz(w);if(ti(s,N,vo,M))return ta();
p.resize(n);if(qi(0,N,N-1,-1,4*vo))return rw(s);if(!ef&&gt(s))return ta();Vd rm;dv=nm(s,M,rm);if(!dv)return ta();auto uo=[&](Vd an){if(dv>1)for(J v:O)an[v]=an[v]*dv+rm[v]-rm[s];return an;};if(M==0)return uo(dj(s));
used_scaling=1;rn.left=N*vo;ll ns=0;J nt=0;B ru=0;Y F=1;const J m=J(w.size());Gr al=std::move(G);Vi rc=std::move(O);O.clear();O.reserve(N);Vd po(n),bs;bs.swap(w);w.resize(m);le.resize(m);const Vd wt=bs;Vd df(n);Vi si(n),so(n),mi(n),mo(n);
Vi heads;Y mass=ii;Vi li(m),se;std::iota(li.begin(),li.end(),0);se.reserve(m);Vi l0(n,0);for(J u:rc)iN[u]=0;for(Gr*g:{&G,&re}){g->o.assign(n+1,0);g->so.resize(n);g->S.resize(m);}const J bN=1+l2(N);const J K=bN*(1+l2(bN));
J root=1;while(root*root*root<bN)++root;const J factor=J(min(1LL+l2(bN),1+1LL*root*N/(N+1LL*m)));const J credit=K*factor;fb=(4LL+bN)*(N+1LL*m);for(J u:rc)p[u]=0;Y nE=-M;while(nE>0&&(nE>1||F<=N)){const J bu=ns?J(min(1LL*INT_MAX/4,ns*credit)):bN;
J lim=bu+1,avoid=0;if(nE==1){const J slots=J(F),stamp=1+nt;Vi in(slots),from(slots),bd(slots);J todo=slots;for(J e:li){auto[u,v]=X[e];if(mi[v]==stamp&&mo[u]==stamp)continue;if(bs[e]+po[u]-po[v]!=-1)continue;
Y nz=-po[v];J z=slots==1?0:nz<=LLONG_MAX?J((ll)nz%slots):J(nz%slots);J before=min({in[z],from[z],bd[z]});if(before>bu)continue;if(si[v]!=stamp){si[v]=stamp;++in[z];}if(so[u]!=stamp){so[u]=stamp;++from[z];
}if(mi[v]!=stamp&&mo[u]!=stamp){mi[v]=mo[u]=stamp;bd[z]+=2;}if(min({in[z],from[z],bd[z]})>bu&&!--todo)break;}if(todo)for(J z=0;z<slots;z++){J t=min({in[z],from[z],bd[z]});if(t<lim){lim=t;avoid=z;}}}else if(F==1&&nE<=bu){for(J v:rc)mi[v]=mo[v]=0;
J total=0;for(J e:li){auto[u,v]=X[e];Y x=po[v]-bs[e]-po[u];if(x<=0)continue;J inc=J(x)-mi[v]-mo[u];if(inc<=0)continue;total+=2*inc;if(total>bu)break;mi[v]+=inc;mo[u]+=inc;}for(J v:rc)mi[v]=mo[v]=0;if(total<=bu){lim=total;
}if(mass<lim)lim=J(mass);}if(lim<=bu){for(J v:rc){Y z=po[v]+avoid;po[v]=z/F-(z%F<0);}if(lim){Vi debt(n);V<unsigned char>queued(n,1);std::deque<J>q(rc.begin(),rc.end());while(!q.empty()){J u=q.front();q.pop_front();
queued[u]=0;for(auto[v,e]:al[u]){Y delta=wt[e]+po[u]-po[v];if(delta>=0)continue;if(delta<Y(debt[v])-lim)Q();debt[v]-=J(delta);po[v]+=delta;if(!queued[v]){queued[v]=1;Pb(q,v);}}}}rounded=1;break;}if(nE<(K+1)*F&&fb>=N+1LL*m&&(((fb-=5LL*(N+1LL*m)),wp(al,rc,wt,po,F))||rr(al,rc,wt,po,F,K))){rounded=1;
break;}B finer=(nE==1);if(finer){++nt;F*=3;for(J v:rc)po[v]*=3;if(mass<ii)mass=min(ii,mass*3);}const Y ut=1+(128*nE-1)/385;const Y bias=max(1+(ut-1)/128,nE+1-3*ut);const Y cl=ut+bias-1;mf=J(1+(ut-1)/bias);
J bd=0;++ns;J remain=0;for(J e:li){auto[u,v]=X[e];if(finer)bs[e]*=3;Y x=bs[e]+po[u]-po[v];if(mass<ii&&x>=mass){continue;}li[remain++]=e;if(ut==1)w[e]=1+x;else{Y y=x+bias;Y z=y>0?y+ut-1:y;if(z>=LLONG_MIN&&z<=LLONG_MAX&&ut<=LLONG_MAX)w[e]=(ll)z/(ll)ut;
else w[e]=z/ut;}if(w[e]<0){J b=J(-w[e]);assert(b<=2);if(b>l0[v]){bd+=b-l0[v];l0[v]=b;}}}li.resize(remain);assert(bd>0);se.clear();O.clear();auto include=[&](J u){if(!iN[u]){iN[u]=1;Pb(O,u);G.o[u]=re.o[u]=0;
}};for(J e:li)if(w[e]<bd){auto[u,v]=X[e];include(u);include(v);++G.o[u];++re.o[v];le[e]=J(max<Y>(0,w[e]));Pb(se,e);}J no=0,nr=0;for(J u:O){iN[u]=0;no+=G.o[u];nr+=re.o[u];G.so[u]=G.o[u]=no;re.so[u]=re.o[u]=nr;
}for(J j=(J)se.size()-1;j>=0;--j){J e=se[j];auto[u,v]=X[e];G.S[--G.o[u]]={v,e};re.S[--re.o[v]]={u,e};}
try{sH();}
catch(const WorkLimit&){
    // Restore the graph before rounding and finish with FIFO relaxation.
    G=std::move(al);O=std::move(rc);w=wt;
    Z(d,ii);Z(parent,-1);parent[s]=s;
    for(J u:O)iN[u]=1;
    qi(0,N,N-1,s,LLONG_MAX);
    return uo(ta());
}
if(ns==1){V<unsigned char>tight(m);Vi seq;seq.reserve(N);for(J u:rc){hp[u]=0;d[u]=0;parent[u]=u;
}for(J e:li){auto[u,v]=X[e];if(bs[e]+bias<=ut*(p[v]-p[u])){tight[e]=1;++hp[v];}}for(J u:rc)if(hp[u]==0)Pb(seq,u);for(J i=0;i<J(seq.size());++i){J u=seq[i];hp[u]=-1;for(auto[v,e]:al[u]){if(hp[v]<0)continue;
Y t=d[u]+wt[e];if(t<d[v]){d[v]=t;parent[v]=parent[u];}if(tight[e]&&!--hp[v])Pb(seq,v);}}if(J(seq.size())<N){Q();}Y gap=0;J target=-1,root=-1;for(J e:li){auto[u,v]=X[e];Y y=d[v]-wt[e]-d[u];if(y<=0)continue;
if(parent[u]==v||u==v){Q();}if(target==-1)target=v;else if(target!=v)target=-2;if(y>gap){gap=y;root=parent[u];}}if(target>=0){Y fixed=d[target]-gap;B clean=1;for(auto[v,e]:al[target]){Y t=fixed+wt[e];if(t>=(v==target?fixed:d[v]))continue;
if(v==root||v==target){Q();}clean=0;}if(clean){d[target]=fixed;gap=0;}}if(!gap){for(J v:rc)po[v]=d[v];rounded=1;break;}if(!finer&&gap<cl){Y rounded_gap=0;for(J e:li){auto[u,v]=X[e];Y a=p[u]-p[v];rounded_gap=max(rounded_gap,-(wt[e]+ut*a));
if(rounded_gap>gap)break;}if(rounded_gap>gap){ru=1;for(J v:rc)po[v]=d[v];}}}for(J u:O){if(!ru||ns>1)po[u]+=ut*p[u];l0[u]=0;}for(J v:heads)df[v]=0;heads.clear();mass=0;nE=0;J keep=0;for(J e:li){auto[u,v]=X[e];
Y x=bs[e]+po[u]-po[v];assert(x>=-cl);if(x<0){nE=max(nE,-x);if(-x>df[v]){if(!df[v])Pb(heads,v);mass=min(ii,mass+min(ii,-x-df[v]));df[v]=-x;}}if(x>=cl*(N-1))continue;li[keep++]=e;}li.resize(keep);}G=std::move(al);
O=std::move(rc);for(J e=0;e<m;++e){auto[u,v]=X[e];w[e]=(rounded?wt[e]:F*wt[e]+(nE>0))+po[u]-po[v];assert(w[e]>=0);}auto ans=dj(s);for(J v:O){Y z=ans[v]-po[s]+po[v];ans[v]=rounded?z:z/F-(z%F<0);}return uo(std::move(ans));}catch(NegativeCycle&){parent.clear();return{};}}};
}
struct NegativeSSSP{
using I=negative_sssp_rim::I;
using Solver=negative_sssp_rim::Solver;
static constexpr I INF=negative_sssp_rim::INF;std::vector<I>dist;std::vector<int>parent;bool has_negative_cycle;
template<class Edge>NegativeSSSP(const std::vector<std::vector<Edge>>&graph,int source){if(graph.size()>INT_MAX/4||unsigned(source)>=graph.size())throw std::out_of_range("source");
const int n=int(graph.size());Solver solver(n);int m=0;for(const auto&row:graph){if(row.size()>unsigned(INT_MAX-n-m))throw std::out_of_range("edge count");m+=int(row.size());}
solver.reserve_edges(m);for(int u=0;u<n;++u){for(const auto&[to,cost]:graph[u]){static_assert(std::is_integral_v<decltype(to)>);static_assert(std::is_integral_v<decltype(cost)>&&std::is_signed_v<decltype(cost)>&&sizeof(cost)<=sizeof(long long));if(static_cast<std::size_t>(to)>=graph.size())throw std::out_of_range("vertex");
solver.add(u,int(to),cost);}}dist=solver.run(source);has_negative_cycle=dist.empty();parent=std::move(solver.parent);}
std::vector<int>path_to(int t)const{if(has_negative_cycle)return{};if(unsigned(t)>=parent.size())throw std::out_of_range("target");return negative_sssp_rim::restore_path(parent,t);}
};
#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_NEGATIVE_SSSP_HPP_INCLUDED
