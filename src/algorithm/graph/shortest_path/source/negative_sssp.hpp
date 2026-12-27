#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_NEGATIVE_SSSP_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_NEGATIVE_SSSP_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <memory>
#include <new>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace negative_sssp_rim {
using std::min; using std::max;
using I = __int128_t;
inline constexpr I INF = I(1) << 125;
struct NegativeCycle {};

inline std::vector<int> restore_path(const std::vector<int>& parent, int t){
	if(parent.empty() || parent[t] < 0) return {};
	std::vector<int> path;
	for(;;){
		path.push_back(t);
		if(parent[t] == t) break;
		t = parent[t];
	}
	std::reverse(path.begin(), path.end());
	return path;
}

template<class T>struct LineAllocator{
	using value_type=T;using is_always_equal=std::true_type;
	LineAllocator()noexcept=default;
	template<class U>LineAllocator(const LineAllocator<U>&)noexcept{}
	T*allocate(std::size_t ct){
		if(ct>SIZE_MAX/sizeof(T))throw std::bad_alloc();
		return static_cast<T*>(::operator new(ct*sizeof(T),std::align_val_t(64)));
	}
	void deallocate(T*p,std::size_t)noexcept{::operator delete(p,std::align_val_t(64));}
	template<class U>bool operator==(const LineAllocator<U>&)const noexcept{return true;}
	template<class U>bool operator!=(const LineAllocator<U>&)const noexcept{return false;}
};

struct Solver{
	using u64=std::uint64_t; using ll=long long; using ull=unsigned long long; using ui=unsigned;
	using Vi=std::vector<int>; using Vd=std::vector<I>; using II=std::pair<int,int>;
	template<class T> using Vec=std::vector<T>;
	template<class T,class U> static void fill_all(T& a,U x){std::fill(a.begin(),a.end(),x);}
	[[noreturn]] static void fail(){throw NegativeCycle{};}

	static int tz(u64 x){return __builtin_ctzll(x);}
	static int lz(ui x){return __builtin_clz(x);}
	template<int W,int L>static void pref(const void*p){__builtin_prefetch(p,W,L);}

	struct Edge{int to,id;};
	struct Graph{
		Vi off,stop;using Rows=std::vector<Edge,LineAllocator<Edge>>;Rows arc;
		struct Range{
			using It=Rows::const_iterator;It fst,lst;
			It begin()const{return fst;}
			It end()const{return lst;}
			int size()const{return int(lst-fst);}
			Edge operator[](int i)const{return fst[i];}
		};
		Range operator[](int u)const{
			return{arc.begin()+off[u],arc.begin()+(stop.empty()?off[u+1]:stop[u])};
		}
		void build(int n,const Vec<II>&es,bool bwd,Vi*inc=nullptr){
			stop.clear();off.assign(n+1,0);
			if(inc){
				for(auto[u,v]:es){++off[u];++(*inc)[v];}
			}else{for(auto[u,v]:es)++off[bwd?v:u];}
			std::partial_sum(off.begin(),off.end(),off.begin());arc.resize(es.size());
			for(int i=(int)es.size()-1;i>=0;--i){
				auto[u,v]=es[i];
				if(bwd)std::swap(u,v);
				arc[--off[u]]={v,i};
			}
		}
	};

	// Nonempty bucket indices
	struct MinSet{
		int mn=-1,shf=0;u64 msk=0;Vec<MinSet>ch;Vec<u64>wd0,gr;
		void build(int bt){
			if(bt<=6)return;
			if(bt<=18){shf=-1;wd0.assign(1<<(bt-6),0);gr.assign(1<<max(0,bt-12),0);return;}
			shf=bt/2;int hi0=bt-shf;ch.resize((1<<hi0)+1);ch[0].build(hi0);
			for(int i=1;i<(int)ch.size();++i)ch[i].build(shf);
		}
		void insert(int x){
			if(!shf){
				msk|=u64(1)<<x;mn=tz(msk);
			}else if(shf<0){
				int i=x>>6,j=i>>6;
				if(!wd0[i]){gr[j]|=1ULL<<(i&63);msk|=1ULL<<j;}
				wd0[i]|=1ULL<<(x&63);
				if(mn<0||x<mn)mn=x;
			}else if(mn<0)mn=x;
			else{
				if(x<mn)std::swap(x,mn);
				int hi=x>>shf;auto&c=ch[hi+1];
				if(c.mn<0)ch[0].insert(hi);
				c.insert(x&((1<<shf)-1));
			}
		}
		void pop_min(){
			if(!shf){
				msk&=msk-1;mn=msk?tz(msk):-1;
			}else if(shf<0){
				int i=mn>>6;wd0[i]&=wd0[i]-1;
				if(!wd0[i]){
					int j=i>>6;gr[j]&=gr[j]-1;
					if(!gr[j]){
						msk&=msk-1;
						if(!msk){mn=-1;return;}
						j=tz(msk);
					}
					i=(j<<6)+tz(gr[j]);
				}
				mn=(i<<6)+tz(wd0[i]);
			}else if(ch[0].mn<0)mn=-1;
			else{
				int hi=ch[0].mn;auto&c=ch[hi+1];mn=(hi<<shf)+c.mn;c.pop_min();
				if(c.mn<0)ch[0].pop_min();
			}
		}
	};
	struct BucketQueue{
		MinSet ks;Vec<ui>hd;Vec<std::pair<int,ui>>ent;
		void init(int lb){hd.assign(lb,UINT_MAX);ks.build(32-lz((ui)(lb-1)));}
		bool empty()const{return ks.mn<0;}
		void push(int k,int u){
			ui&h=hd[k];
			if(h==UINT_MAX)ks.insert(k);
			ent.emplace_back(u,h);h=ui(ent.size())-1;
		}
		II pop(){
			int k=ks.mn;auto[u,nx]=ent[hd[k]];hd[k]=nx;
			if(nx==UINT_MAX)ks.pop_min();
			if(empty())ent.clear();
			return{k,u};
		}
	};

	// HOT queue
	template<class Key>struct BasicHot{
		struct Node{Key key;int sl0=-1,pv,nx;int pa,ch,lt,rt,dg;bool mk;};
		Vec<Node>a;int rt0=-1;
		void join(int&h,int u){
			Node&x=a[u];
			if(h<0){h=u;x.lt=x.rt=u;return;}
			x.lt=h;x.rt=a[h].rt;a[x.rt].lt=u;a[h].rt=u;
		}
		void detach(int&h,int u){
			Node&x=a[u];
			if(x.lt==u)h=-1;
			else{
				if(h==u)h=x.rt;
				a[x.rt].lt=x.lt;a[x.lt].rt=x.rt;
			}
		}
		void add_root(int u){
			a[u].pa=-1;a[u].mk=false;join(rt0,u);
			if(a[u].key<a[rt0].key)rt0=u;
		}
		void fresh(int u){a[u].ch=-1;a[u].dg=0;add_root(u);}
		void decreased(int u){
			int x=u,y=a[x].pa;
			if(y>=0&&a[y].key>a[x].key){
				for(;;){
					detach(a[y].ch,x);--a[y].dg;add_root(x);x=y;y=a[x].pa;
					if(y<0)break;
					if(!a[x].mk){a[x].mk=true;break;}
				}
			}
			if(a[u].key<a[rt0].key)rt0=u;
		}
		void extract(){
			int u=rt0;detach(rt0,u);
			while(a[u].ch>=0){int v=a[u].ch;detach(a[u].ch,v);add_root(v);}
			if(rt0<0)return;
			int bin[64];int k=2*bt+2;std::fill(bin,bin+k,-1);
			while(rt0>=0){
				int v=rt0;detach(rt0,v);int d=a[v].dg;
				while(bin[d]>=0){
					int w=bin[d];bin[d]=-1;
					if(a[w].key<a[v].key)std::swap(v,w);
					a[w].pa=v;a[w].mk=false;join(a[v].ch,w);d=++a[v].dg;assert(d<k);
				}
				bin[d]=v;
			}
			for(int i=0;i<k;i++)if(bin[i]>=0)add_root(bin[i]);
		}
		struct Links{int pv,nx;};
		Vec<Links>near;Vi fst;ui bs=0;
		int order(int u)const{return rad?a[u].rt:int(a[u].key);}
		struct Group{int parent,pv,size,it[8];};
		Vec<Group>gs;int cp=0,av=-1,crs=0,top[16],best=INT_MAX;ui occ=0;
		void forget(){crs=0;av=-1;occ=0;best=INT_MAX;}
		int make_group(){
			int g=av;
			if(g>=0)av=gs[g].pv;
			else{
				g=crs++;
				if(g==int(gs.size()))gs.emplace_back();
			}
			gs[g].size=0;gs[g].parent=-1;gs[g].pv=-1;
			return g;
		}
		void release(int g){gs[g].pv=av;av=g;}
		void put(int g,int u){
			auto&t=gs[g];assert(t.size<cp);a[u].pa=g;a[u].lt=t.size;t.it[t.size++]=u;
		}
		void take(int u){auto&t=gs[a[u].pa];int v=t.it[--t.size];t.it[a[u].lt]=v;a[v].lt=a[u].lt;}
		int least(int g)const{
			const auto&t=gs[g];int u=t.it[0];
			for(int i=1;i<t.size;i++)if(order(t.it[i])<order(u))u=t.it[i];
			return u;
		}
		int minimum()const{
			int v=-1;
			for(ui z=occ;z;z&=z-1){
				int u=least(top[__builtin_ctz(z)]);
				if(v<0||order(u)<order(v))v=u;
			}
			return v;
		}
		void meld(int i,int g){
			while(occ&(1u<<i)){
				int h=top[i];
				if(gs[g].size>gs[h].size)std::swap(g,h);
				while(gs[g].size&&gs[h].size<cp){int x=gs[g].it[gs[g].size-1];take(x);put(h,x);}
				if(!gs[g].size){release(g);top[i]=h;return;}
				int x=gs[g].it[gs[g].size-1];take(x);int y=least(h);
				if(order(y)<order(x)){take(y);put(h,x);x=y;}
				gs[h].parent=x;gs[h].pv=a[x].ch;a[x].ch=h;++a[x].dg;
				if(!gs[g].size){release(g);occ&=~(1u<<i);}
				else top[i]=g;
				g=make_group();put(g,x);++i;assert(i<16);
			}
			top[i]=g;occ|=1u<<i;
		}
		void single(int u){int g=make_group();put(g,u);meld(a[u].dg,g);}
		void open_children(int u){
			int g=a[u].ch;
			for(int i=a[u].dg-1;i>=0;i--){
				int nx=gs[g].pv;gs[g].parent=-1;gs[g].pv=-1;
				if(gs[g].size)meld(i,g);else release(g);
				g=nx;
			}
			a[u].dg=0;a[u].ch=-1;
		}
		void insert_grouped(int u){a[u].ch=-1;a[u].dg=0;best=min(best,order(u));single(u);}
		void decrease_grouped(int u){
			best=min(best,order(u));
			if(gs[a[u].pa].parent<0)return;
			int held[16],cnt=0,x=u;
			for(;;){
				int g=a[x].pa,y=gs[g].parent;take(x);
				if(y<0){
					if(!gs[g].size){occ&=~(1u<<a[x].dg);release(g);}
					break;
				}
				if(gs[g].size>=cp/2)break;
				held[cnt++]=y;x=y;
			}
			single(u);
			while(cnt){int v=held[--cnt];open_children(v);single(v);}
		}
		int extract_grouped(){
			int u=minimum(),g=a[u].pa;assert(order(u)==best);take(u);
			if(!gs[g].size){occ&=~(1u<<a[u].dg);release(g);}
			open_children(u);best=occ?order(minimum()):INT_MAX;
			return u;
		}
		int bt=0,rad=0,lv=0,act=0,dep=0;int bk=0,ct=0;ui anc=0;Vi hd;
		Vec<u64>mks;
		void init(int lb,int n){
			int p=32-lz(ui(lb-1));bt=1;while(2*bt*bt*bt<p*p)++bt;
			lv=(p+bt-1)/bt;rad=1<<bt;cp=1<<min(3,(lv+3)/2);
			assert(bt<=8&&lv<=4&&cp<=8);dep=lv;bk=lv*rad;
			a.resize(n);hd.assign(bk+1,-1);mks.assign((bk+63)/64,0);
			near.resize(n);fst.assign(bk+1,-1);
		}
		bool empty()const{return ct==0&&act==0;}
		int place(ui key)const{
			ui x=key^anc;
			if(!x)return bk;
			int i=(31-lz(x))/bt;
			return i<dep?bk:i*rad+int((key>>(i*bt))&(rad-1));
		}
		int code(ui k)const{
			ui x=k^bs;
			if(!x)return 0;
			int i=(31-lz(x))/bt;
			return 1+i*rad+int((k>>(i*bt))&(rad-1));
		}
		void bind_code(int u,int c){
			int v=fst[c];near[u]={-1,v};
			if(v>=0)near[v].pv=u;
			fst[c]=u;a[u].rt=c;
		}
		void unbind_code(int u){
			auto[p,q]=near[u];
			if(p>=0)near[p].nx=q;else fst[a[u].rt]=q;
			if(q>=0)near[q].pv=p;
		}
		void lower_code(int u,int c){
			if(a[u].rt==c)return;
			assert(c<a[u].rt);unbind_code(u);bind_code(u,c);decrease_grouped(u);
		}
		bool refine(int cap){
			if(!best)return true;
			if(cap!=INT_MAX&&code(cap)<best)return false;
			int c=best,v=fst[c];assert(v>=0);ui nx=ui(cap);
			for(int u=v;u>=0;u=near[u].nx)nx=min(nx,ui(a[u].key));
			assert(nx>bs&&code(nx)==c);bs=nx;
			while(fst[c]>=0){int u=fst[c];lower_code(u,code(a[u].key));}
			return best==0;
		}
		void ln(int u,int b){
			Node&x=a[u];x.pv=-1;x.nx=hd[b];x.sl0=b;
			if(x.nx>=0)a[x.nx].pv=u;
			hd[b]=u;
			if(b==bk){
				++ct;x.rt=-1;
				if(dep&&ct<=rad){bind_code(u,code(x.key));insert_grouped(u);}
			}else{mks[b>>6]|=u64(1)<<(b&63);act|=1<<(b>>6);}
		}
		void unlink(int u){
			Node&x=a[u];int b=x.sl0;
			if(x.nx>=0)a[x.nx].pv=x.pv;
			if(x.pv>=0)a[x.pv].nx=x.nx;else hd[b]=x.nx;
			x.sl0=-1;
			if(b==bk)--ct;
			else if(hd[b]<0){
				mks[b>>6]&=~(u64(1)<<(b&63));
				if(!mks[b>>6])act&=~(1<<(b>>6));
			}
		}
		void expand(){
			while(dep&&ct>rad){
				--dep;
				for(int v=hd[bk];v>=0;v=a[v].nx)
					if(a[v].rt>=0)fst[a[v].rt]=-1;
				forget();ct=0;int u=hd[bk];hd[bk]=-1;
				while(u>=0){int t=a[u].nx;ln(u,place(a[u].key));u=t;}
			}
		}
		void push(int k,int u){
			if(empty()){anc=bs=0;dep=lv;}
			assert(ui(k)>=anc&&ui(k)>=bs);Node&x=a[u];
			if(x.sl0>=0){
				assert(k<x.key);
				if(x.sl0==bk){assert(dep&&place(k)==bk);x.key=k;lower_code(u,code(k));return;}
				unlink(u);
			}
			x.key=k;ln(u,place(k));expand();
		}
		bool ready(int cap){
			while(!ct&&act){
				int m=__builtin_ctz(ui(act)),b=64*m+tz(mks[m]);
				int i=b/rad,j=b%rad;ull pre=anc;pre=(pre>>((i+1)*bt))<<((i+1)*bt);
				pre|=(u64(j)<<(i*bt));
				if(pre>ui(cap))return false;
				anc=ui(pre);dep=i;bs=max(bs,anc);
				while(hd[b]>=0){int u=hd[b];unlink(u);ln(u,bk);}
				expand();
			}
			return ct&&(dep?refine(cap):a[hd[bk]].key<=cap);
		}
		II pop(){
			int u=dep?extract_grouped():hd[bk];
			if(dep){assert(a[u].rt==0);unbind_code(u);}
			unlink(u);return{a[u].key,u};
		}
	};
	struct ScanQueue{
		Vec<ui>hd;Vec<u64>live,sm;Vec<std::pair<int,ui>>cell;ui cur=0,ct=0;
		void init(int lb){
			hd.assign(lb,UINT_MAX);live.assign((ui(lb)+63)/64,0);
			sm.assign((ui(lb)+4095)/4096,0);
		}
		void push(int x,int u){
			ui g=ui(x)>>6;
			if(!ct||(g>>6)<cur)cur=g>>6;
			if(!live[g])sm[g>>6]|=u64(1)<<(g&63);
			++ct;live[g]|=u64(1)<<(x&63);
			cell.emplace_back(u,hd[x]);hd[x]=ui(cell.size()-1);
		}
		II pop(){
			while(!sm[cur])++cur;
			ui g=64*cur+tz(sm[cur]);ui x=64*g+tz(live[g]);
			auto[u,nx]=cell[hd[x]];hd[x]=nx;
			if(nx==UINT_MAX){
				live[g]&=live[g]-1;
				if(!live[g])sm[cur]&=sm[cur]-1;
			}
			if(!--ct)cell.clear();
			return{int(x),u};
		}
	};
	struct AdaptiveQueue{
		ScanQueue scan;bool us=false,ws=false;BucketQueue lit;BasicHot<int>hot;
		Vec<char>hv;int lb=0,th=0;
		void init(int bd,int n){
			assert(empty());
			if(lb&&lb!=bd){
				lit=BucketQueue{};scan=ScanQueue{};
				if(!hot.a.empty()){hot.forget();hot.init(bd,n);}
			}
			lb=bd;int p=32-lz(ui(bd-1)),r=1;
			int t=max(1,Solver::lg2(p));
			while(2*r*r*r<p*p)++r;
			th=max(1,8*((p+r-1)/r)/t);hv.resize(n);
		}
		bool empty()const{return!scan.ct&&lit.empty()&&hot.empty();}
		void push(int key,int u){
			assert(0<=key&&key<lb);
			if(us){
				if(scan.hd.empty())scan.init(lb);
				scan.push(key,u);return;
			}
			if(hv[u]){
				if(hot.a.empty())hot.init(lb,int(hv.size()));
				hot.push(key,u);
			}else{
				if(lit.hd.empty())lit.init(lb);
				lit.push(key,u);
			}
		}
		II pop(){
			if(us)return scan.pop();
			int cap=lit.empty()?INT_MAX:lit.ks.mn;
			if(hot.ready(cap))return hot.pop();
			return lit.pop();
		}
	}bq;

	int n;Graph out,rev;Vec<II>es;Vd w,d,p;Vi ord,len,hp,tmp;Vi parent;Vec<char>ins,iq,mk;
	std::mt19937_64 rng;
	Vd take_dist(){return std::move(d);}
	bool used_scaling=false;

	static int checked_size(int n){
		if(n < 1 || n > INT_MAX/4) throw std::out_of_range("vertex count");
		return n;
	}
	bool started = false;
	void start(int s){
		if(started) throw std::logic_error("Use a fresh Solver for each run");
		if(unsigned(s) >= unsigned(n)) throw std::out_of_range("source");
		started = true;
	}

	explicit Solver(int n, u64 seed = std::chrono::steady_clock::now().time_since_epoch().count())
		: n(checked_size(n)), d(n,INF), hp(n), parent(n,-1), iq(n), mk(n), rng(seed){}

	void reserve_edges(int m){
		if(m < 0 || m > INT_MAX-n) throw std::out_of_range("edge count");
		es.reserve(m);
		w.reserve(m);
	}

	void add(int u, int v, long long cost){
		if(unsigned(u) >= unsigned(n) || unsigned(v) >= unsigned(n) || es.size() >= unsigned(INT_MAX-n))
			throw std::out_of_range("edge");
		es.emplace_back(u,v);
		w.push_back(cost);
	}

	std::vector<int> path_to(int t) const{
		if(unsigned(t) >= unsigned(n)) throw std::out_of_range("target");
		return restore_path(parent,t);
	}

	void improve(int u,int v,I nd,int h){
		d[v]=nd;hp[v]=hp[u]+1;
		if(hp[v]>h)fail();
	}

	// Budgeted relaxations
	bool quick(int l,int r,int h,int s,ll bud){
		std::deque<int>q;
		for(int i=l;i<r;++i){int u=ord[i];d[u]=(s<0||u==s)?0:INF;hp[u]=0;iq[u]=true;}
		int i=l;
		while(i<r||!q.empty()){
			int u;
			if(i<r)u=ord[i++];
			else{u=q.front();q.pop_front();}
			iq[u]=false;
			if(d[u]==INF)continue;
			bud-=1LL+out[u].size();
			if(bud<0){
				for(;i<r;++i)iq[ord[i]]=false;
				for(int v:q)iq[v]=false;
				return false;
			}
			for(auto[v,e]:out[u])if(ins[v]&&d[u]+w[e]<d[v]){
				if(v==s||v==u)fail();
				if(s>=0)parent[v]=u;
				improve(u,v,d[u]+w[e],h);
				if(!iq[v]){iq[v]=true;q.push_back(v);}
			}
		}
		return true;
	}
	bool sweep(int s,int rnd=-1){
		const int N=int(ord.size());
		for(int u:ord)mk[u]=(d[u]!=INF);
		if(rnd<0)rnd=lg2(N);
		for(int rd0=0;rd0<rnd+2;++rd0){
			bool chg=false;
			for(int pass=0;pass<2;++pass){
				for(int i=0;i<N;++i){
					int u=ord[pass?N-1-i:i];
					if(!mk[u])continue;
					mk[u]=false;
					for(auto[v,e]:out[u])if(d[u]+w[e]<d[v]){
						if(v==s||u==v)fail();
						improve(u,v,d[u]+w[e],N-1);parent[v]=u;mk[v]=true;chg=true;
					}
				}
			}
			if(!chg)return true;
		}
		for(int v:ord)mk[v]=false;
		mk[s]=2;
		for(int v:ord)if(!mk[v]&&d[v]!=INF){
			int x=v;
			while(!mk[x]){mk[x]=1;x=parent[x];}
			if(mk[x]==1)fail();
			for(x=v;mk[x]==1;x=parent[x])mk[x]=2;
		}
		for(int v:ord)mk[v]=false;
		return false;
	}

	Vi ball(const Graph&g,int x,int R){
		auto&q=bq;Vi sn;tmp[x]=0;q.push(0,x);
		while(!q.empty()){
			auto[a,u]=q.pop();
			if(tmp[u]!=a)continue;
			sn.push_back(u);
			for(auto[v,e]:g[u])if(ins[v]&&len[e]<=R-a){
				if(a+len[e]<tmp[v]){tmp[v]=a+len[e];q.push(tmp[v],v);}
			}
		}
		for(int u:sn)tmp[u]=INT_MAX;
		return sn;
	}
	static int lg2(int x){return x<=1?0:32-lz((ui)(x-1));}
	bool ms=false,alt=false;Vd oth;Vi pi,ni;Vec<char>mp;int pk=0;
	int prepare_pivot(int l,int r,int sz0){
		if(pi.empty()){pi.resize(n);ni.resize(n);mp.resize(n);}
		Vi todo;todo.reserve(r-l);
		for(int i=l;i<r;i++){int u=ord[i];ni[u]=pi[u]=mp[u]=0;}
		for(int i=l;i<r;i++)for(auto[v,e]:out[ord[i]])if(w[e]<0)++ni[v];
		for(int i=l;i<r;i++)if(!ni[ord[i]])todo.push_back(ord[i]);
		int low=0;
		for(int i=0;i<int(todo.size());i++){
			int u=todo[i];low=min(low,pi[u]);
			for(auto[v,e]:out[u])if(w[e]<0){
				pi[v]=min(pi[v],pi[u]+int(w[e]));
				if(!--ni[v])todo.push_back(v);
			}
		}
		if(int(todo.size())!=r-l)fail();
		const int sz=min(-low,2*sz0);Vi hd(sz+1,-1);Vec<II>lk;
		auto push=[&](int u,int key){
			pi[u]=key;int j=int(lk.size());lk.emplace_back(u,hd[key]);hd[key]=j;
		};
		for(int u:todo)push(u,max(0,sz+pi[u]));
		for(int z=0;z<=sz;++z)while(hd[z]>=0){
			auto[u,nx]=lk[hd[z]];hd[z]=nx;
			if(pi[u]!=z)continue;
			for(auto[v,e]:out[u])if(w[e]>=0&&z+w[e]<pi[v])
				push(v,z+int(w[e]));
		}
		int k=0;
		for(int u:todo)if(!mp[u])for(auto[v,e]:out[u])
			if(!mp[v]&&pi[u]+w[e]<pi[v]){assert(w[e]<0);mp[u]=mp[v]=true;k+=2;break;}
		if(k>=sz0){
			for(int u:todo)pi[u]=0;
			k=sz0;
		}
		return k;
	}
	Vi cr;
	ull cover_cost(int l,int r,int k){
		const int P=1+lg2(k);const int pr=max(1,(k+P-1)/P);
		if(cr.empty())cr.resize(n);
		for(int i=l;i<r;i++)cr[ord[i]]=0;
		ull tot=0;
		for(int i=l;i<r;i++){
			int u=ord[i],lt=pr;
			for(auto[v,e]:out[u]){
				int&b=cr[v];int take=min(lt,min(pr,len[e])-b);
				if(take<=0)continue;
				b+=take;lt-=take;
				if(!lt)break;
			}
			tot+=pr-lt;
		}
		return 2*tot;
	}
	static bool mask_bound(int k,int q,ll V,ull lam,int bt=64){
		I msk=I(bt)*bt;int P=1+lg2(k),T=1+lg2(P);
		return lam<=msk*V||I(k)*k*q<=msk*msk*V*V*P*T;
	}
	Vec<char>ngc;Vi nh;int nl=0;
	struct Part{int l,r,h;};

	// Randomized low-diameter decomposition
	Vec<Part>split(int l,int r,int H,int bs,int sts,int stg,int h,int size){
		int a=l,b=r;int lg=lg2(bs);int exp=min(lg,1<<stg);
		int cap=int(min<ll>(size,(16LL*lg)<<exp));int k=1+lg2(cap);
		auto wd=[&](int i){return H/(8*sts)+H/(16<<i);};
		int D=wd(stg),lo=0;
		for(int j=stg+1;j<sts;++j)lo+=wd(j);
		Vi cs(ord.begin()+l,ord.begin()+r);std::shuffle(cs.begin(),cs.end(),rng);
		Vec<Part>parts;std::uniform_int_distribution<int>draw(0,2*D-1);int tr=0;
		for(int x:cs)if(ins[x]&&ngc[x]){
			if(tr==cap)break;
			++tr;int z;
			do{
				z=draw(rng);
				for(int i=1;i<k&&z;++i)z=min(z,draw(rng));
			}while(z>=D);
			int R=lo+z;auto A=ball(out,x,R),C=ball(rev,x,R);int na=0,nc=0;
			for(int v:A)na+=ngc[v];
			for(int v:C)nc+=ngc[v];
			bool bigA=4LL*na>3LL*size;bool bigC=4LL*nc>3LL*size;
			if(bigA!=bigC)(bigA?A:C).clear();
			for(int u:A)mk[u]=1;
			for(int u:C)if(mk[u])mk[u]=2;
			int st=a;
			for(int u:C)if(!mk[u])ord[a++]=u;
			if(a>st)parts.push_back({st,a,h});
			st=a;
			for(int u:C)if(mk[u])ord[a++]=u;
			if(a>st)parts.push_back({st,a,H/2});
			int end=b;
			for(int u:A)if(mk[u]==1)ord[--b]=u;
			if(b<end)parts.push_back({b,end,h});
			for(int u:C)ins[u]=false;
			for(int u:A)ins[u]=mk[u]=false;
		}
		if(a<b){
			parts.push_back({a,b,-1});
			for(int u:cs)if(ins[u]){ord[a++]=u;ins[u]=false;}
		}
		return parts;
	}

	struct Wave{int gn,hp,ng;};
	Vec<Wave>pd;
	template<bool Alt=false>void merge_parts(int l,int r,int h,int lb=-1){
		if(Alt&&oth.empty())oth.assign(n,INF);
		bool side=false,ib=true;const bool ss=bq.us;int ct=r-l;
		if(pd.empty())pd.resize(n);
		Vi sd,fin,hd;Vec<II>lk;sd.reserve(ct);fin.reserve(ct);
		for(int i=l;i<r;i++){
			int u=ord[i];d[u]=0;if constexpr(Alt)oth[u]=pi[u];pd[u]={0,0,0};
			sd.push_back(u);
		}
		auto extend=[&](int u,int v,int e){
			auto&c=pd[v];I df=d[v]-d[u]-w[e];
			if(c.gn<0||df<=c.gn)return false;
			int ln0=hp[u]+1,ns=nh[u]+int(w[e]<0);
			if(ln0>h||ns>nl||u==v)fail();
			assert(df<=2*ct+(Alt?pi[v]:0));c={int(df),ln0,ns};
			return true;
		};
		bool fst=true;int peak=0;
		while(!sd.empty()){
			if constexpr(Alt){
				bq.us=side&&ib?false:ss;if(side)ib=false;
			}else if(lb>=0&&!fst){
				if(!lb)fail();
				--lb;
			}
			const int sz=fst?2*ct:peak;bool dial=fst||sz<=64+4LL*int(sd.size());
			if(dial){hd.assign(sz+1,-1);lk.clear();}
			int crs=0;auto key=[&](int v){return(fst?-int(p[v]):peak)-pd[v].gn;};
			auto push=[&](int v){
				int a=key(v);assert(a>=0&&a<=sz);
				if(dial){
					int z=int(lk.size());lk.emplace_back(v,hd[a]);hd[a]=z;
				}else bq.push(a,v);
			};
			for(int v:sd)push(v);
			fin.clear();
			while(true){
				int a,u;
				if(dial){
					while(crs<=sz&&hd[crs]<0)++crs;
					if(crs>sz)break;
					a=crs;auto x=lk[hd[a]];u=x.first;hd[a]=x.second;
				}else{
					if(bq.empty())break;
					std::tie(a,u)=bq.pop();
				}
				auto&f=pd[u];
				if(f.gn<0||a!=key(u))continue;
				d[u]-=f.gn;hp[u]=f.hp;nh[u]=f.ng;f.gn=-1;fin.push_back(u);
				for(auto[v,e]:out[u])if(ins[v]&&pd[v].gn>=0&&
						(side?w[e]+pi[u]>=pi[v]:w[e]+p[u]>=p[v])&&extend(u,v,e))push(v);
			}
			for(int u:fin)pd[u].gn=0;
			sd.clear();peak=0;
			if constexpr(Alt){
				for(int u:fin)if(d[u]<oth[u]){
					int gn=int(oth[u]-d[u]);pd[u]={gn,hp[u],nh[u]};peak=max(peak,gn);
					sd.push_back(u);
				}
				if(sd.empty())break;
				fst=false;side=!side;d.swap(oth);
			}else{
				for(int u:fin)for(auto[v,e]:out[u])if(ins[v]&&w[e]+p[u]<p[v]){
					bool fresh=pd[v].gn==0;
					if(extend(u,v,e)){
						if(fresh)sd.push_back(v);
						peak=max(peak,pd[v].gn);
					}
				}
				fst=false;
			}
		}
		if(side)d.swap(oth);
		bq.us=ss;
	}

	void solve(int l,int r,int hc,int bs=0,int stg=0,int H=0){
		if(!bs){
			if(ngc.empty()){ngc.resize(n);nh.resize(n);}
			for(int i=l;i<r;i++)ngc[ord[i]]=false;
			for(int i=l;i<r;i++){
				int u=ord[i];
				if(!ngc[u])for(auto[v,e]:out[u])if(w[e]<0&&!ngc[v]){ngc[u]=ngc[v]=true;break;}
			}
		}
		int h=min(hc,r-l-1),sz0=0;ll vl=r-l;
		for(int i=l;i<r;i++){int u=ord[i];ins[u]=true;vl+=out[u].size();sz0+=ngc[u];}
		if(!bs){
			if(3LL*(r-l)>=n){
				int z=l;
				for(int u=n-1;u>=0;--u)if(ins[u])ord[z++]=u;
				assert(z==r);
			}
			bq.ws=2LL*sz0*sz0<=4096LL*vl*(1+lg2(sz0));pk=prepare_pivot(l,r,sz0);
			alt=false;ms=bq.ws;
			if(!ms){
				ull lam=0;
				for(int i=l;i<r;i++){
					int mx=0;
					for(auto e:rev[ord[i]])mx=max(mx,len[e.id]);
					lam+=min<ll>(mx,4LL*sz0+2);
				}
				ms=mask_bound(sz0,r-l,vl,lam);
				if(!ms&&cover_cost(l,r,sz0)<=4096ULL*vl)
					ms=true;
				if(!ms&&mask_bound(sz0,pk,vl,lam))
					alt=ms=true;
			}
			bq.init(int(min(4LL*(r-l),6LL*max(1,sz0)+1)),n);
			for(int i=l;i<r;i++){int u=ord[i];bq.hv[u]=1LL+out[u].size()+rev[u].size()>=bq.th;}
			int lg=1+lg2(sz0);
			if(sz0&&pk<=lg*(1+lg2(lg))){
				nl=2*sz0;int hi0=0;
				for(int i=l;i<r;i++)hi0=max(hi0,pi[ord[i]]);
				for(int i=l;i<r;i++){int u=ord[i];p[u]=pi[u]-hi0;}
				bq.us=true;merge_parts(l,r,h,2*pk);
				for(int i=l;i<r;i++){int u=ord[i];p[u]=d[u];ins[u]=false;}
				return;
			}
		}
		if(stg==0){bs=sz0;H=min(h,2*sz0);}
		if(!sz0){
			for(int i=l;i<r;i++){int u=ord[i];p[u]=0;ins[u]=false;}
			return;
		}
		int sts=1+lg2(lg2(bs));int small=max(32,8*sts);ll wl=4*vl;
		if(!quick(l,r,h,-1,h<=small?LLONG_MAX:wl)){
			bool linear=bq.ws||1LL*sz0*H<=4096LL*vl;
			if(2*sz0<=small){
				for(int i=l;i<r;i++)p[ord[i]]=0;
			}else{
				if(tmp.empty())tmp.assign(n,INT_MAX);
				bq.us=linear;auto parts=split(l,r,H,bs,sts,stg,h,sz0);
				for(auto[a,b,g]:parts){
					if(g<0)solve(a,b,h,bs,stg+1,H);
					else solve(a,b,g,-1);
					for(int i=a;i<b;i++)p[ord[i]]-=2*(a-l);
				}
				for(int i=l;i<r;i++)ins[ord[i]]=true;
			}
			bq.us=linear||ms;nl=2*sz0;
			if(alt&&2*sz0>small)merge_parts<true>(l,r,h);
			else merge_parts(l,r,h);
		}
		for(int i=l;i<r;i++){int u=ord[i];p[u]=d[u];ins[u]=false;}
	}

	// Shortest paths after reweighting
	bool rounded=false;
	Vd dense_dijkstra(int s){
		BasicHot<I>h;h.bt=lg2(int(ord.size()));h.a.resize(n);
		h.a[s].key=d[s]=0;parent[s]=s;h.fresh(s);
		while(h.rt0>=0){
			int u=h.rt0;h.extract();
			for(auto[v,e]:out[u]){
				I z=d[u]+w[e];
				if(z>=d[v])continue;
				bool fst=d[v]==INF;h.a[v].key=d[v]=z;parent[v]=u;
				if(fst)h.fresh(v);else h.decreased(v);
			}
		}
		return take_dist();
	}
	Vd dijkstra(int s){
		fill_all(d,INF);fill_all(parent,-1);
		if(w.size()>8*ord.size())return dense_dijkstra(s);
		Vi pos(n,-1),heap;
		auto update=[&](int v){
			int i=pos[v];
			if(i<0){i=(int)heap.size();heap.push_back(v);}
			while(i>0&&d[v]<d[heap[(i-1)/2]]){int a=heap[(i-1)/2];heap[i]=a;pos[a]=i;i=(i-1)/2;}
			heap[i]=v;pos[v]=i;
		};
		d[s]=0;parent[s]=s;update(s);
		while(!heap.empty()){
			int u=heap.front(),lst=heap.back();heap.pop_back();pos[u]=-1;
			if(!heap.empty()){
				int i=0,lim=(int)heap.size();
				while(2*i+1<lim){
					int j=2*i+1;
					if(j+1<lim&&d[heap[j+1]]<d[heap[j]])++j;
					if(d[lst]<=d[heap[j]])break;
					heap[i]=heap[j];pos[heap[i]]=i;i=j;
				}
				heap[i]=lst;pos[lst]=i;
			}
			for(auto[v,e]:out[u])if(d[u]+w[e]<d[v]){d[v]=d[u]+w[e];parent[v]=u;update(v);}
		}
		return take_dist();
	}

	template<bool Light=false>bool dag_try(int s,I cap=0){
		d[s]=0;ord.reserve(n);ord.push_back(s);
		for(int v=0;v<n;++v)if(v!=s&&!hp[v])ord.push_back(v);
		for(std::size_t i=0;i<ord.size();++i){
			int u=ord[i];I du=d[u];
			for(auto[v,e]:out[u])if(!Light||w[e]<=cap){
				if(du!=INF&&du+w[e]<d[v]){
					if(v==s)fail();
					d[v]=du+w[e];parent[v]=u;
				}
				if(v!=s&&--hp[v]==0)ord.push_back(v);
			}
		}
		if((int)ord.size()==n)return true;
		ord.clear();
		return false;
	}
	bool light_dag_try(int s){
		I low=0,hi0=0;
		for(I x:w){low=min(low,x);hi0=max(hi0,x);}
		I cap=-2*low;
		if(low==0||hi0<=cap)return false;
		fill_all(hp,0);
		for(int i=0;i<(int)w.size();++i)if(w[i]<=cap)
			++hp[es[i].second];
		fill_all(d,INF);
		if(dag_try<true>(s,cap)){
			bool valid=true;
			for(int i=0;i<(int)w.size();++i)if(w[i]>cap){
				auto[u,v]=es[i];
				if(d[u]!=INF&&d[u]+w[i]<d[v]){
					if(v==s)fail();
					valid=false;
				}
			}
			if(valid)return true;
		}
		ord.clear();
		return false;
	}
	I order_from(int s){
		I low=0;ins.assign(n,false);
		struct Frame{int u,i,end;};
		Vec<Frame>stk;stk.reserve(n);
		auto visit=[&](int v){ins[v]=true;stk.push_back({v,out.off[v],out.off[v+1]});};
		visit(s);ord.reserve(n);
		while(!stk.empty()){
			auto&f=stk.back();
			if(f.i==f.end){ord.push_back(f.u);stk.pop_back();continue;}
			auto[v,e]=out.arc[f.i++];low=min(low,w[e]);
			if(!ins[v])visit(v);
		}
		std::reverse(ord.begin(),ord.end());
		return low;
	}
	void light_order(I cap){
		Vi order,stk,at(n);order.reserve(ord.size());
		for(int rt0:ord)if(!mk[rt0]){
			stk.push_back(rt0);mk[rt0]=true;
			while(!stk.empty()){
				int u=stk.back();
				if(at[u]==out[u].size()){order.push_back(u);stk.pop_back();continue;}
				auto[v,e]=out[u][at[u]++];
				if(!mk[v]&&w[e]<=cap){mk[v]=true;stk.push_back(v);}
			}
		}
		for(int u:ord)mk[u]=false;
		std::reverse(order.begin(),order.end());ord.swap(order);
	}
	void compact(){
		Vi pos(n,-1),ke;ke.reserve(w.size());int used=0;
		for(int u:ord){
			int st=used;
			for(auto[v,e]:out[u]){
				if(pos[v]<st){
					pos[v]=used;ke.push_back(e);++used;
				}else{
					int&id=ke[pos[v]];
					if(w[e]<w[id])id=e;
				}
			}
		}
		if(used==(int)w.size())return;
		Vec<II>E;Vd W;E.reserve(used);W.reserve(used);
		for(int i=0;i<used;++i){int e=ke[i];E.push_back(es[e]);W.push_back(w[e]);}
		es.swap(E);w.swap(W);out.build(n,es,false);
	}
	Vd sparse(int s,I low){
		const int N=int(ord.size());Vi own(n,-1),fr;fr.reserve(N);
		for(int u:ord)hp[u]=0;
		for(int u:ord)for(auto z:out[u])++hp[z.to];
		for(int u:ord)if(u==s||hp[u]>=2){own[u]=int(fr.size());fr.push_back(u);}
		int k=int(fr.size()),src=own[s];int pe=int(w.size())-N+k;Solver sub(k,rng());
		sub.reserve_edges(pe);Vi orig;orig.reserve(pe);
		for(int i=0;i<k;i++){d[fr[i]]=0;parent[fr[i]]=-1;}
		parent[s]=s;
		for(int i=0;i<(int)fr.size();i++){
			int u=fr[i];
			for(auto[v,e]:out[u]){
				if(v==s||hp[v]>=2){
					orig.push_back(e);sub.es.emplace_back(own[u],own[v]);
					sub.w.push_back(d[u]+w[e]);
				}else{own[v]=own[u];parent[v]=u;d[v]=d[u]+w[e];fr.push_back(v);}
			}
		}
		assert(int(fr.size())==N&&int(sub.w.size())==pe);sub.parent[src]=src;
		sub.out.build(k,sub.es,false);sub.ins.assign(k,true);sub.ord.reserve(k);
		auto scan=[&](){
			sub.ord.clear();
			for(int u:ord)if(u==s||hp[u]>=2)sub.ord.push_back(own[u]);
			return sub.quick(0,k,k-1,src,4LL*(k+pe))||
				sub.sweep(src,lg2(N));
		};
		Vd ans;
		auto differs=[&](){for(I x:w)if(x>-2*low)return true;return false;};
		if(scan()||(low<0&&differs()&&(light_order(-2*low),scan())))ans=std::move(sub.d);
		else{
			sub.ord.clear();fill_all(sub.hp,0);
			fill_all(sub.parent,-1);
			fill_all(sub.d,INF);ans=sub.base_run(src);
			used_scaling=sub.used_scaling;rounded=sub.rounded;
			if(ans.empty())fail();
		}
		for(int u:fr)d[u]+=ans[own[u]];
		for(int e:orig){
			auto[u,v]=es[e];
			if(parent[v]<0&&own[u]==sub.parent[own[v]]&&d[u]+w[e]==d[v])
				parent[v]=u;
		}
		return take_dist();
	}
	Vd restore(int s,Vi&tr0,[[maybe_unused]] int N){
		fill_all(parent,-1);parent[s]=s;
		tr0.clear();tr0.push_back(s);
		for(int i=0;i<(int)tr0.size();i++){
			int u=tr0[i];
			for(auto[v,e]:out[u])if(parent[v]<0&&d[u]+w[e]==d[v]){parent[v]=u;tr0.push_back(v);}
		}
		assert(int(tr0.size())==N);
		return take_dist();
	}

	// SCC contraction
	bool dc=false;
	Vd kernels(int s,I low){
		int N=int(ord.size());ll vol=N+(ll)w.size();
		if(32LL*((ll)w.size()-N+1)>=N){
			if(quick(0,N,N-1,s,8*vol))return take_dist();
			if(low<0){
				auto dfs=ord;light_order(-2*low);
				if(quick(0,N,N-1,s,4*vol))return take_dist();
				ord.swap(dfs);
			}
		}
		rev.build(n,es,true);
		if(2LL*((ll)w.size()-N+1)>=N)Vec<II>().swap(es);
		Vi cid(n,-1),vx,off(1,0),in(n),od(n);Vec<char>flip;ll wk=0;vx.reserve(N);
		for(int rt0:ord)if(cid[rt0]<0){
			int c=int(flip.size()),st=int(vx.size());vx.push_back(rt0);cid[rt0]=c;
			for(int i=st;i<(int)vx.size();++i){
				for(auto[v,e]:rev[vx[i]])if(cid[v]<0){cid[v]=c;vx.push_back(v);}
			}
			int nc=int(vx.size())-st;int ec=0,a=0,b=0;
			for(int i=st;i<(int)vx.size();++i){
				int u=vx[i];
				for(auto[v,e]:out[u])if(cid[v]==c){
					if(u==v){
						if(w[e]<0)fail();
						continue;
					}
					++in[v];++od[u];++ec;
				}
			}
			for(int i=st;i<(int)vx.size();++i){int u=vx[i];a+=(in[u]>1);b+=(od[u]>1);}
			off.push_back(int(vx.size()));flip.push_back(b<a);
			if(nc>1){int k=max(1,min(a,b));wk+=1LL*k*(ec-nc+k);}
		}
		ll R=(ll)w.size()-N+1;bool thin=(2*R<N);ll cap=vol*(2+lg2(N));
		if(thin)cap=min(cap,vol+2*R*(2+lg2(N)));
		dc=wk<=cap;
		if(!dc){
			if(thin)return sparse(s,low);
			if(!low)return dijkstra(s);
			const bool dn=w.size()>8ULL*N;bool feas=dn&&quick(0,N,N-1,-1,4*vol);
			if(!feas){
				if(quick(0,N,N-1,s,8*vol)||sweep(s))return take_dist();
				light_order(-2*low);
				if(quick(0,N,N-1,s,4*vol)||sweep(s))return take_dist();
				if(!dn)feas=quick(0,N,N-1,-1,4*vol);
			}
			if(feas){
				p.swap(d);d.resize(n);
				for(int u:ord)for(auto[v,e]:out[u])w[e]+=p[u]-p[v];
				auto ans=dijkstra(s);
				for(int v:ord)ans[v]+=p[v]-p[s];
				return ans;
			}
		}
		fill_all(d,INF);d[s]=0;Vd dt(n);Vi ow(n,-1),tr0;
		struct Arc{int u,v;I wt;};
		Vec<Arc>arcs;
		for(int c=0;c<(int)flip.size();++c){
			int l=off[c],r=off[c+1];
			if(r-l>1){
				bool back=flip[c];const Graph&g=back?rev:out;const auto&dg=back?od:in;
				tr0.clear();arcs.clear();
				for(int i=l;i<r;++i){
					int u=vx[i];
					if(dg[u]>1)tr0.push_back(u);
				}
				if(tr0.empty())tr0.push_back(vx[l]);
				int k=int(tr0.size());
				for(int i=0;i<k;++i)ow[tr0[i]]=i;
				for(int i=0;i<(int)tr0.size();++i){
					int u=tr0[i];
					for(auto[v,e]:g[u])if(cid[v]==c&&v!=u){
						if(dg[v]>1||v==tr0[0]){
							int a=ow[u],b=ow[v];
							if(back)std::swap(a,b);
							arcs.push_back({a,b,dt[u]+w[e]});
						}else{assert(ow[v]<0);ow[v]=ow[u];dt[v]=dt[u]+w[e];tr0.push_back(v);}
					}
				}
				assert((int)tr0.size()==r-l);
				auto prop=[&](int u){
					if(d[u]==INF)return;
					for(auto[v,e]:out[u])if(cid[v]==c&&d[u]+w[e]<d[v])
						d[v]=d[u]+w[e];
				};
				auto fr=[&](){
					if(!back){for(int i=k;i<r-l;++i)prop(tr0[i]);}
					else{for(int i=r-l-1;i>=k;--i)prop(tr0[i]);}
				};
				fr();
				if(dc){
					for(int i=0;i<k;++i)hp[tr0[i]]=0;
					for(int pass=0;pass<k;++pass){
						bool chg=false;
						for(auto[a,b,wt]:arcs){
							int u=tr0[a],v=tr0[b];
							if(d[u]!=INF&&d[u]+wt<d[v]){improve(u,v,d[u]+wt,k-1);chg=true;}
						}
						if(!chg)break;
						if(pass==k-1)fail();
					}
				}else{
					I bs=INF;int src=-1,sd=0;
					for(int i=0;i<k;++i)if(d[tr0[i]]!=INF){src=i;++sd;bs=min(bs,d[tr0[i]]);}
					assert(sd>0);Solver sub(k+(sd>1),rng());
					sub.reserve_edges(int(arcs.size())+(sd>1?sd:0));
					auto add128=[&](int a,int b,I wt){
						sub.es.emplace_back(a,b);sub.w.push_back(wt);
					};
					for(auto[a,b,wt]:arcs)add128(a,b,wt);
					if(sd>1){
						src=k;
						for(int i=0;i<k;++i)if(d[tr0[i]]!=INF)
							add128(k,i,d[tr0[i]]-bs);
					}
					auto ans=sub.base_run(src);
					used_scaling|=sub.used_scaling;rounded|=sub.rounded;
					if(ans.empty())fail();
					for(int i=0;i<k;++i)d[tr0[i]]=bs+ans[i];
				}
				for(int i=0;i<k;++i)prop(tr0[i]);
				fr();
			}
			for(int i=l;i<r;++i){
				int u=vx[i];assert(d[u]!=INF);
				for(auto[v,e]:out[u])if(cid[v]!=c)
					d[v]=min(d[v],d[u]+w[e]);
			}
		}
		return restore(s,tr0,N);
	}

	// Cycle covers and early exits
	struct Plain{
		ll val=LLONG_MAX;int par=-1,len=0;
	};
	bool two_cover(int s,Vec<Plain>&a){
		auto&e=out.arc;
		struct Pairing{ll df;int mt[2];};
		Vec<Pairing>wk(n);fill_all(hp,-1);
		for(int u=0;u<n;u++){
			if(out.off[u+1]-out.off[u]!=2)return false;
			int j=2*u;
			if(e[j].to==e[j+1].to)return false;
			wk[u].df=1LL*e[j].id-e[j+1].id;
			for(int i=0;i<2;i++){
				int v=e[j+i].to;
				if(v==u)return false;
				int k=hp[v];
				if(k==-2)return false;
				if(k<0)hp[v]=j+i;
				else{wk[k/2].mt[k&1]=j+i;wk[u].mt[i]=k;hp[v]=-2;}
			}
		}
		for(int u=0;u<n;u++){
			auto&t=wk[u];int a0=t.mt[0],a1=t.mt[1];
			if(a0/2==u)continue;
			auto&y=wk[a0/2];y.df+=(a0&1)?t.df:-t.df;y.mt[a0&1]=a1;wk[a1/2].mt[a1&1]=a0;
		}
		Vec<Edge>nx(n);
		for(int u=n-1;u>=0;--u){
			int k=wk[u].mt[0];int i=hp[u]=k/2==u?(wk[u].df>0):(hp[k/2]==(k&1));
			nx[u]=e[2*u+i];
		}
		int u=s,len=0;ll tot=0;a[s]={0,s,0};
		do{
			auto[v,c]=nx[u];tot+=c;++len;
			if(v==s)break;
			a[v]={tot,u,len};u=v;
		}while(true);
		if(tot<0)fail();
		if(len!=n)return false;
		for(int i=0;i<n;i++)for(int j=2*i;j<2*i+2;j++)
			if(a[i].val+e[j].id<a[e[j].to].val)return false;
		return true;
	}
	bool cover(int s,Vec<Plain>&a,bool*tch=nullptr){
		const bool full=out.arc.size()==2u*ui(n);auto&off=out.off;
		struct Pair{Edge ed[2];int peer[2];int pick=-1;};
		auto rd=[&](int u){
			int deg=0;
			for(auto e:out[u])if(e.to!=u&&off[e.to+1]-off[e.to]<=8)
				for(auto z:out[e.to])if(z.to==u){++deg;break;}
			return deg;
		};
		auto get2=[&](int u,Pair&p){
			if(off[u+1]-off[u]>8)return false;
			int ct=0;
			for(auto e:out[u]){
				int v=e.to;
				if(u==v)continue;
				bool ok=full;
				if(!ok&&off[v+1]-off[v]<=8)
					for(auto z:out[v])if(z.to==u){ok=true;break;}
				if(ok){
					if(ct==2){
						int k=0;
						for(auto z:out[u])if(z.to!=u&&off[z.to+1]-off[z.to]<=8){
							for(auto f:out[z.to])if(f.to==u){
								if(rd(z.to)==2){
									if(k==2)return false;
									p.ed[k++]=z;
								}
								break;
							}
						}
						return k==2&&p.ed[0].to!=p.ed[1].to;
					}
					p.ed[ct++]=e;
				}
			}
			return ct==2&&p.ed[0].to!=p.ed[1].to;
		};
		Pair pb;
		if(!get2(s,pb))return false;
		if(tch)*tch=true;
		auto rcp=[&](){
			for(auto e:pb.ed){
				bool found=false;
				for(auto z:out[e.to])if(z.to==s){found=true;break;}
				if(!found)return false;
			}
			Vec<std::array<Edge,2>>nx;
			if(!full)nx.resize(n);
			for(int u=0;u<n;u++){
				if(full){
					if(off[u+1]-off[u]!=2)return false;
					int v=out.arc[2*u].to,z=out.arc[2*u+1].to;
					if(v==u||z==u||v==z)return false;
					continue;
				}
				if(u+12<n){
					for(auto e:out[u+12])if(off[e.to+1]!=off[e.to])
						pref<0,2>(out.arc.data()+off[e.to]);
				}
				Pair p;
				if(!get2(u,p))return false;
				nx[u]={p.ed[0],p.ed[1]};
			}
			struct Step{int v,fwd,back;};
			Vec<Step>pth(n);
			auto row=[&](int v){
				return full?std::array<Edge,2>{out.arc[2*v],out.arc[2*v+1]}:nx[v];
			};
			int x=s,y=s;Edge e=pb.ed[0],z=pb.ed[1];ll f=0,b=0;
			for(int j=0;j<n/2;j++){
				int u=e.to,v=z.to;auto a0=row(u),a1=row(v);
				int i=a0[0].to==x?0:1,k=a1[0].to==y?0:1;
				if(a0[i].to!=x||a1[k].to!=y)return false;
				if(1LL*e.id+a0[i].id<0||1LL*z.id+a1[k].id<0)fail();
				if(u==s||v==s||(u==y&&v==x))return false;
				if((u==v)!=(2*j+2==n))return false;
				pth[j]={u,e.id,a0[i].id};pth[n-1-j]={y,a1[k].id,z.id};
				f+=1LL*e.id+a1[k].id;b+=1LL*z.id+a0[i].id;x=u;y=v;e=a0[i^1];z=a1[k^1];
			}
			if(n%2){
				if(e.to!=y||z.to!=x)return false;
				if(1LL*e.id+z.id<0)fail();
				pth[n/2]={y,e.id,z.id};f+=e.id;b+=z.id;
			}
			if(min(f,b)<0)fail();
			a[s]={0,s,0};int lst=s;ll fw=0,bw=b;
			for(int j=0;j<n-1;j++){
				if(j+16<n)pref<1,3>(a.data()+pth[j+16].v);
				int v=pth[j].v;fw+=pth[j].fwd;bw-=pth[j].back;
				if(fw<=bw)a[v]={fw,lst,j+1};
				else a[v]={bw,pth[j+1].v,n-1-j};
				lst=v;
			}
			if(full)return true;
			for(int i=0;i<n;i++){
				ll du=a[i].val;
				for(auto[v,c]:out[i])if(du+c<a[v].val)return false;
			}
			return true;
		};
		if(rcp())return true;
		if(full)return two_cover(s,a);
		Vec<Pair>opt(n);Vi xr(n);fill_all(hp,0);
		for(int u=0;u<n;++u){
			if(!get2(u,opt[u]))return false;
			for(auto[v,c]:opt[u].ed){
				if(++hp[v]>2)return false;
				xr[v]^=u;
			}
		}
		for(int u=0;u<n;++u)for(int i=0;i<2;i++)
			opt[u].peer[i]=xr[opt[u].ed[i].to]^u;
		Vi ls1;ls1.reserve(n);
		for(int st=0;st<n;st++)if(opt[st].pick<0){
			ls1.clear();ll df=0;int u=st,t=-1;
			do{
				Pair&x=opt[u];int i=x.ed[0].to==t;x.pick=i;ls1.push_back(u);
				df+=1LL*x.ed[i].id-x.ed[1-i].id;t=x.ed[i].to;u=x.peer[i];
			}while(u!=st);
			if(df>0)for(int v:ls1)opt[v].pick^=1;
		}
		int u=s,cnt=0;ll tot=0;a[s]={0,s,0};
		for(;;){
			auto[v,c]=opt[u].ed[opt[u].pick];tot+=c;++cnt;
			if(v==s)break;
			a[v]={tot,u,cnt};u=v;
		}
		if(tot<0)fail();
		if(cnt!=n)return false;
		for(int v=0;v<n;v++){
			ll du=a[v].val;
			for(auto[z,c]:out[v])if(du+c<a[z].val)return false;
		}
		return true;
	}
	bool first_try(int s){
		const int m=int(w.size());
		if(m<2*n)return false;
		for(I x:w)if(x<INT_MIN||x>INT_MAX)return false;
		auto&off=out.off;auto&arc=out.arc;off.assign(n+1,0);
		for(auto[u,v]:es)++off[u];
		int fx=n>=64?off[0]:0;
		for(int u=0;u<n;++u){
			if(off[u]<2)return false;
			if(off[u]!=fx)fx=0;
		}
		std::partial_sum(off.begin(),off.end(),off.begin());arc.resize(m);
		if(fx&&fx<=8){
			for(int i=m-1;i>=0;--i){
				if(i>=24)pref<1,1>(arc.data()+fx*es[i-24].first);
				auto[u,v]=es[i];arc[--off[u]]={v,int(w[i])};
			}
		}else for(int i=m-1;i>=0;--i){
			if(i>=40)pref<1,3>(off.data()+es[i-40].first);
			if(i>=20)pref<1,1>(arc.data()+off[es[i-20].first]-1);
			auto[u,v]=es[i];arc[--off[u]]={v,int(w[i])};
		}
		return first_csr(s,fx);
	}

	template<int D>bool frontier(int s,Vec<Plain>&a){
		const int m=int(out.arc.size());auto&off=out.off;auto&arc=out.arc;Vi q(n+1);
		int f=0,b=1;q[0]=s;a[s]={0,s,0};ll bud=6LL*(m+n);
		while(f!=b){
			int u=q[f++];if(f>n)f=0;
			if constexpr(D==0){
				if(n>=64&&(b>=f?b-f:b-f+n+1)>31){
					int i=f+31;if(i>n)i-=n+1;pref<0,2>(off.data()+q[i]);
					i=f+17;if(i>n)i-=n+1;pref<0,3>(a.data()+q[i]);
					pref<0,2>(arc.data()+off[q[i]]);i=f+6;if(i>n)i-=n+1;
					int y=q[i];int par=a[y].par;
					if(par>=0)pref<0,3>(a.data()+par);
					int j=off[y],k=min(8,off[y+1]-j);
					for(int t=0;t<k;t++)pref<0,3>(a.data()+arc[j+t].to);
				}
			}
			if constexpr(D>0)if((b>=f?b-f:b-f+n+1)>19){
				int i=f+(D>=5?16:19);
				if(i>n)i-=n+1;
				int x=q[i];pref<0,2>(arc.data()+D*x);
				if constexpr(D>=5&&D!=8)pref<0,2>(arc.data()+D*x+D-1);
				pref<0,3>(a.data()+x);i=f+(D>=5?4:5);
				if(i>n)i-=n+1;
				int y=q[i];int par=a[y].par;
				if(par>=0)pref<0,3>(a.data()+par);
				int pos=D*y;
				for(int t=0;t<D;t++)pref<0,3>(a.data()+arc[pos+t].to);
			}
			int begin=D?D*u:off[u];int end=D?begin+D:off[u+1];
			if((bud-=1+end-begin)<0)break;
			auto&x=a[u];int dep=x.len=std::abs(x.len);
			if(a[x.par].len<0)continue;
			ll val=x.val;
			for(int i=begin;i<end;++i){
				if constexpr(D==0)if(i<end-18)pref<0,3>(a.data()+arc[i+18].to);
				auto[v,c]=arc[i];ll nd=val+c;auto&y=a[v];
				if(nd>=y.val)continue;
				if(v==s||v==u||dep+1>=n)fail();
				if(y.val!=LLONG_MAX&&y.par>=0){if(x.par==v||a[x.par].par==v)fail();}
				if(y.len>=0){q[b++]=v;if(b>n)b=0;}
				y={nd,u,-dep-1};
			}
		}
		return f==b&&bud>=0;
	}
	bool first_csr(int s,int fx=0){
		const int m=int(out.arc.size());Vec<Plain>a(n);
		auto output=[&](){
			for(int i=0;i<n;++i){d[i]=a[i].val==LLONG_MAX?INF:I(a[i].val);parent[i]=a[i].par;}
			ord.push_back(s);
			return true;
		};
		if(n>=64&&m>=3LL*n&&m<=8LL*n&&out.off[s+1]-out.off[s]<=8){
			int q[256]={s},fst=0,lst=1;a[s]={0,s,1};bool legal=true;
			while(legal&&fst!=lst){
				int u=q[fst++&255];auto&x=a[u];x.len=2;
				if(fst<lst){
					int t=q[fst&255];if(out.off[t]<m)pref<0,2>(out.arc.data()+out.off[t]);
				}
				for(auto[v,c]:out[u]){
					ll cand=x.val+c;auto&y=a[v];
					if(cand>=y.val)continue;
					if(v==u||v==s)fail();
					if(y.len==2){legal=false;continue;}
					if(!y.len){
						if(lst-fst>=32){legal=false;break;}
						q[lst++&255]=v;
					}
					y={cand,u,1};
				}
			}
			if(legal)return output();
			if(lst<=256){for(int i=0;i<lst;++i)a[q[i]]=Plain{};}
			else fill_all(a,Plain{});
		}
		bool tch=false;
		if(m<=8LL*n&&cover(s,a,&tch))return output();
		if(tch){fill_all(hp,0);fill_all(a,Plain{});}
		bool ok;
		switch(fx){
			case 2:ok=frontier<2>(s,a);break;
			case 3:ok=frontier<3>(s,a);break;
			case 4:ok=frontier<4>(s,a);break;
			case 5:ok=frontier<5>(s,a);break;
			case 6:ok=frontier<6>(s,a);break;
			case 7:ok=frontier<7>(s,a);break;
			case 8:ok=frontier<8>(s,a);break;
			default:ok=frontier<0>(s,a);
		}
		if(ok)return output();
		mk[s]=2;
		for(int v=0;v<n;++v)if(a[v].par>=0&&!mk[v]){
			int u=v;
			while(!mk[u]){mk[u]=1;u=a[u].par;}
			if(mk[u]==1)fail();
			for(u=v;mk[u]==1;u=a[u].par)mk[u]=2;
		}
		fill_all(mk,0);
		return false;
	}

	struct RimStep{ll c=0;int v=-1;bool sn=false;};
	template<class Get>bool rim(int s,int m,Get get){
		Vec<RimStep>nx(n);
		for(int i=0;i<m;++i){
			if(i+24<m)pref<1,3>(nx.data()+get(i+24).u);
			auto[u,v,c]=get(i);auto&t=nx[u];
			if(t.v<0||c<t.c){t.v=v;t.c=c;}
		}
		int u=s;I wt=0;Vec<II>pth;pth.reserve(n);
		for(int i=0;i<n;++i){
			auto&e=nx[u];if(e.sn)return false;e.sn=true;
			if(i+1==n){
				if(e.v==s&&wt+e.c<0)fail();
				break;
			}
			if(e.v<0)return false;
			wt+=e.c;
			if(e.v==s){if(wt<0)fail();return false;}
			pth.emplace_back(u,e.v);u=e.v;
		}
		d[s]=0;wt=0;
		for(int i=0;i<n-1;i++){
			if(i+20<n-1){
				auto[v,x]=pth[i+20];pref<0,3>(nx.data()+v);
				pref<1,3>(d.data()+x);
			}
			auto[a,b]=pth[i];wt+=nx[a].c;d[b]=wt;
		}
		for(int i=0;i<m;++i){
			if(i+28<m){
				auto e=get(i+28);pref<0,3>(d.data()+e.u);
				pref<0,3>(d.data()+e.v);
			}
			auto[a,b,c]=get(i);
			if(d[a]+c<d[b]){
				if(a==b||b==s)fail();
				fill_all(d,INF);return false;
			}
		}
		parent[s]=s;
		for(auto[a,b]:pth)parent[b]=a;
		ord.push_back(s);return true;
	}
	bool verify_path(int s){
		for(int i=0;i<(int)es.size();++i){
			auto[x,y]=es[i];
			if(d[x]!=INF&&d[x]+w[i]<d[y]){
				if(y==s)fail();
				for(int j=0;x!=s;++j,x=parent[x])
					if(x==y||j>=n)fail();
				fill_all(hp,0);fill_all(d,INF);
				fill_all(parent,-1);parent[s]=s;
				return false;
			}
		}
		ord.push_back(s);
		return true;
	}
	struct Next{int v=-1;ll c=0;};
	bool star_try(int s){
		struct Row{int v=-1,deg=0;ll wt=0;};
		const int m=int(w.size());int ct=1;d[s]=0;
		auto reset=[&](){
			fill_all(d,INF);fill_all(parent,-1);
			parent[s]=s;
			return false;
		};
		for(int j=0;j<m;j++)if(es[j].first==s){
			int v=es[j].second;
			if(w[j]>=d[v])continue;
			if(v==s)fail();
			if(d[v]==INF)++ct;
			d[v]=w[j];parent[v]=s;
		}
		if(ct<n)return reset();
		Vec<Row>a(n);
		for(int j=0;j<m;j++){
			auto[u,v]=es[j];
			if(u==s||v==s)continue;
			I z=w[j]-d[v];
			if(z>-d[u])continue;
			if(u==v){if(w[j]<0)fail();continue;}
			auto&r=a[u];
			if(r.v<0||z<r.wt-d[r.v]){r.v=v;r.wt=(ll)w[j];}
		}
		for(auto&x:a)if(x.v>=0)++a[x.v].deg;
		auto go0=[&](int u){
			int v=a[u].v;I z=d[u]+a[u].wt;
			if(z<d[v]){d[v]=z;parent[v]=u;}
			return v;
		};
		for(int j=0;j<n;++j)if(a[j].deg==0){
			int u=j;
			while(a[u].v>=0){
				a[u].deg=-1;u=go0(u);
				if(--a[u].deg)break;
			}
		}
		for(int j=0;j<n;++j)if(a[j].deg>0){
			int u=j;I sum=0;
			do{
				a[u].deg=-1;sum+=a[u].wt;u=go0(u);
			}while(u!=j);
			if(sum<0)fail();
			do{u=go0(u);}while(u!=j);
		}
		for(int j=0;j<m;++j){
			auto[u,v]=es[j];
			if(d[u]+w[j]<d[v]){
				if(v==s||v==u)fail();
				return reset();
			}
		}
		ord.push_back(s);return true;
	}

	int bl=0;
	bool zero_attempt(int s){
		const int m=int(w.size());
		if(m<n||n<2)return false;
		int th=max(8,2*(m/n));
		for(auto e:es)++hp[e.first];
		Vi tm(n,-1),rep;
		for(int u=0;u<n;u++)if(hp[u]>=th){tm[u]=bl++;rep.push_back(u);}
		ll vl=0;
		for(int x:rep)vl+=hp[x];
		if(!bl||vl+bl<n)return false;
		for(auto[u,v]:es)if(hp[u]>=th&&hp[v]<th){
			if(tm[v]!=-1&&tm[v]!=tm[u])return false;
			tm[v]=tm[u];
		}
		if(std::find(tm.begin(),tm.end(),-1)!=tm.end())return false;
		struct Arc{int v=-1;ll wt=0;};
		Vec<Arc>nx(n);
		for(int j=0;j<m;j++){
			auto[u,v]=es[j];if(tm[u]!=tm[v]||u==v)continue;auto&a=nx[u];
			if(a.v<0||w[j]<a.wt)a={v,(ll)w[j]};
		}
		Vec<char>bad(bl);int ct=0;
		for(int i=0;i<bl;i++){
			int b=rep[i],u=b;I x=0;
			do{
				if(d[u]!=INF||nx[u].v<0)return false;
				++ct;d[u]=x;x+=nx[u].wt;parent[nx[u].v]=u;u=nx[u].v;
			}while(u!=b);
			if(x>0)return false;
			bad[i]=x<0;
		}
		if(ct!=n)return false;
		Vi deg(bl),fst(bl,-1),ln(m);
		for(int j=0;j<m;++j){
			auto[u,v]=es[j];int a=tm[u],b=tm[v];
			if(a==b){
				if(d[u]+w[j]<d[v])bad[a]=true;
			}else{++deg[b];ln[j]=fst[a];fst[a]=j;}
		}
		Vd dist(bl,INF);Vi en(bl,-1),qu;dist[tm[s]]=-d[s];
		for(int i=0;i<bl;++i)if(!deg[i])qu.push_back(i);
		for(int i=0;i<int(qu.size());++i){
			int a=qu[i];
			if(bad[a]&&dist[a]!=INF)fail();
			for(int j=fst[a];j!=-1;j=ln[j]){
				auto[u,v]=es[j];int b=tm[v];
				if(dist[a]!=INF){
					I x=dist[a]+d[u]+w[j]-d[v];
					if(x<dist[b]){dist[b]=x;en[b]=j;}
				}
				if(!--deg[b])qu.push_back(b);
			}
		}
		if((int)qu.size()!=bl)return false;
		for(int u=0;u<n;u++){
			I x=dist[tm[u]];
			if(x==INF){d[u]=INF;parent[u]=-1;}
			else d[u]+=x;
		}
		for(int e:en)if(e>=0)parent[es[e].second]=es[e].first;
		parent[s]=s;
		return true;
	}
	bool path_try(int s){
		if(n<64||w.size()<std::size_t(n-1))return false;
		if(32LL*((ll)w.size()-n+1)<n){
			Vec<Next>nx(n);
			for(auto[u,v]:es)++hp[v];
			for(int i=0;i<(int)es.size();++i){
				auto[u,v]=es[i];
				if(hp[v]==1||nx[u].v<0)nx[u]={v,(ll)w[i]};
			}
			d[s]=0;int u=s;
			while(true){
				auto[v,c]=nx[u];
				if(v<0)break;
				if(parent[v]!=-1){
					if(d[u]+c<d[v])fail();
					break;
				}
				parent[v]=u;d[v]=d[u]+c;u=v;
			}
		}else{
			int ct=0;
			for(auto[u,v]:es)ct+=u==s;
			if(ct<n/2)return false;
			if(ct>=n-1&&w.size()>=std::size_t(2*n)){
				struct Item{int u,v;ll c;};
				if(rim(s,int(w.size()),[&](int i){return Item{es[i].first,es[i].second,(ll)w[i]};}))return true;
			}
			if(ct>=n-1&&(ll)w.size()>=3LL*n-8&&star_try(s))return true;
			Vec<Next>nx(n);d[s]=0;
			for(int i=0;i<(int)es.size();++i){
				auto[u,v]=es[i];ll c=(ll)w[i];
				if(u==s){
					if(c<d[v]){
						if(v==s)fail();
						d[v]=c;parent[v]=s;
					}
				}else if(nx[u].v<0||c<nx[u].c)nx[u]={v,c};
			}
			for(int i=0;i<2*n;++i){
				int u=i<n?i:2*n-1-i;auto[v,c]=nx[u];
				if(v<0||d[u]==INF)continue;
				I nd=d[u]+c;
				if(nd<d[v]){
					if(v==s||u==v)fail();
					d[v]=nd;parent[v]=u;
				}
			}
		}
		return verify_path(s);
	}

	std::vector<I> run(int s, bool tried=false){
		start(s);
		try{
			parent[s]=s;
			if(path_try(s))return take_dist();
			if(w.size()>=2u*ui(n)){
				if(zero_attempt(s)){return take_dist();}
				fill_all(hp,0);
				if(bl){
					fill_all(parent,-1);parent[s]=s;
					fill_all(d,INF);
				}
			}
			if(!tried&&first_try(s))return take_dist();
			out.build(n,es,false,&hp);
			if(dag_try(s)||light_dag_try(s))return take_dist();
			I low=order_from(s);compact();
			return kernels(s,low);
		}catch(NegativeCycle&){parent.clear();return{};}
	}

	// Integral reduced costs
	struct Triggers{
		using U=u64;Vec<U>top;std::unique_ptr<U[]>bot;std::unique_ptr<int[]>hd;
		Vi ln;
		void init(int sl,int m){
			top.assign((sl+4095)/4096,0);bot.reset(new U[(sl+63)/64]);
			hd.reset(new int[sl]);ln.resize(m);
		}
		void push(int x,int e){
			int g=x>>6,h=g>>6;U a=U(1)<<(g&63),b=U(1)<<(x&63);
			if(!(top[h]&a)){top[h]|=a;bot[g]=0;}
			ln[e]=(bot[g]&b)?hd[x]:-1;hd[x]=e;bot[g]|=b;
		}
		int take(int&x,int end){
			while(x<=end){
				int g=x>>6,h=g>>6;U msk=top[h]&(~U(0)<<(g&63));
				if(!msk){x=(h+1)<<12;continue;}
				int a=(h<<6)+tz(msk);
				if((a<<6)>end)return-1;
				U b=bot[a];
				if(a==g)b&=~U(0)<<(x&63);
				if(!b){x=(a+1)<<6;continue;}
				int y=(a<<6)+tz(b);
				if(y>end)return-1;
				x=y;int fst=hd[y];bot[a]&=~(U(1)<<(y&63));
				if(!bot[a])top[h]&=~(U(1)<<(a&63));
				return fst;
			}
			return-1;
		}
	};
	bool ef=false;
	std::vector<I> run_integer(int s){start(s);ef=true;return base_run(s);}
	bool gain_try(int s){
		if(n>(1<<25))return false;
		const int N=int(ord.size()),m=int(w.size());ll et=0,vol=N+1LL*m;
		const ll bud=vol*(1+lg2(N));const int lb=int(min(1LL<<27,4096LL*bud));
		Vd up(n,INF);Vi wk;wk.reserve(N);wk.push_back(s);up[s]=0;
		for(int i=0;i<N;++i){
			int u=wk[i];
			for(auto[v,e]:out[u])if(up[v]==INF){up[v]=up[u]+w[e];wk.push_back(v);}
		}
		auto red=[&](int e)->I{auto[u,v]=es[e];return w[e]+up[u]-up[v];};
		I g=0;bool poss=false;
		for(int e=0;e<m;++e){
			I x=red(e);
			if(x<0){
				poss=true;
				if(es[e].second==s||es[e].first==es[e].second)fail();
				x=-x;
			}
			if(g!=1)while(x){I r=g%x;g=x;x=r;}
		}
		Vi gn(n);
		auto finish=[&](){
			fill_all(d,INF);
			for(int u:ord)d[u]=up[u]-g*gn[u];
			fill_all(parent,-1);parent[s]=s;
			wk.clear();wk.push_back(s);
			for(std::size_t i=0;i<wk.size();++i){
				int u=wk[i];
				for(auto[v,e]:out[u])if(parent[v]<0&&d[v]==d[u]+w[e]){
					parent[v]=u;wk.push_back(v);
				}
			}
			assert(int(wk.size())==N);
			return true;
		};
		if(!poss)return finish();
		auto costq=[&](int e)->I{I z=red(e);return g==1?z:z/g;};Vi cap(n),st(n);int tot=0;
		{
			Vi ls0(n);
			for(int j=0;j<m;++j){
				int v=es[j].second;I z=-costq(j);
				if(z>ls0[v])ls0[v]=int(min<I>(z,lb+1));
			}
			ll D=0;
			for(int u:ord)D+=ls0[u];
			D=min(D,lb+1LL);
			for(int u:ord)cap[u]=int(D);
			cap[s]=0;Graph back;back.build(n,es,true);Vd ret(n,INF);ret[s]=0;
			wk.clear();wk.push_back(s);
			for(std::size_t i=0;i<wk.size();++i){
				int u=wk[i];I bd=up[u]+ret[u];
				if(bd<0)fail();
				cap[u]=int(min<I>(cap[u],bd/g));
				for(auto[v,e]:back[u])if(ret[v]==INF){ret[v]=ret[u]+w[e];wk.push_back(v);}
			}
			for(int v:ord){
				if(cap[v]>=lb-tot)return false;
				st[v]=tot;tot+=cap[v]+1;
			}
		}
		Triggers ev;ev.init(tot,m);
		auto sched=[&](int e,I c){
			auto[u,v]=es[e];I fst=I(gn[v])+c+1;
			if(fst<=cap[u])ev.push(st[u]+int(max<I>(0,fst)),e);
		};
		for(int j=0;j<m;++j)sched(j,costq(j));
		Vi lst(n,-1);Vec<char>eq(n,false);std::deque<int>q;
		for(int u:ord){q.push_back(u);eq[u]=true;}
		while(!q.empty()){
			int u=q.front();q.pop_front();eq[u]=false;
			int x=st[u]+lst[u]+1,end=st[u]+gn[u];lst[u]=gn[u];
			for(;;){
				int e=ev.take(x,end);
				if(e<0)break;
				while(e>=0){
					if(++et>bud)return false;
					int nx=ev.ln[e],v=es[e].second;I c=costq(e),z=gn[u]-c;
					if(z>gn[v]){
						if(z>cap[v]||v==u||v==s)fail();
						gn[v]=int(z);
						if(!eq[v]){eq[v]=true;q.push_back(v);}
					}
					sched(e,c);e=nx;
				}
				++x;
			}
		}
		return finish();
	}

	I divs=1;
	I normalize(int s,I&low,Vd&rem){
		Vi q;q.reserve(ord.size());q.push_back(s);
		fill_all(parent,-1);d[s]=0;parent[s]=s;I g=0;
		for(std::size_t i=0;i<q.size();i++){
			int u=q[i];
			for(auto[v,e]:out[u]){
				I t=d[u]+w[e];
				if(parent[v]<0){
					parent[v]=u;d[v]=t;q.push_back(v);
				}else{
					I x=t<d[v]?d[v]-t:t-d[v];
					while(x){I r=g%x;g=x;x=r;}
					if(g==1)return 1;
				}
			}
		}
		if(!g)return 0;
		rem.resize(n);
		for(int v:ord){I x=d[v]%g;rem[v]=x<0?x+g:x;}
		low=0;
		for(int i=0;i<int(w.size());i++){
			auto[u,v]=es[i];I x=w[i]+rem[u]-rem[v];assert(x%g==0);
			w[i]=x/g;low=min(low,w[i]);
		}
		return g;
	}
	bool wide_probe(const Graph&all,const Vi&vs,const Vd&wt,
					Vd&pot,I A){
		const int N=int(vs.size());
		for(int v:vs){I z=pot[v];d[v]=z/A-(z%A<0);hp[v]=0;iq[v]=true;}
		ll bud=4LL*(N+(ll)wt.size());std::deque<int>q;int i=N;
		while(i||!q.empty()){
			int u;
			if(i){--i;u=(N==n?i:vs[i]);}
			else{u=q.front();q.pop_front();}
			iq[u]=false;
			if((bud-=1+all[u].size())<0){
				for(int v:vs)iq[v]=false;
				return false;
			}
			for(auto[v,e]:all[u])if(d[u]+wt[e]<d[v]){
				if(u==v)fail();
				improve(u,v,d[u]+wt[e],N-1);
				if(!iq[v]){
					iq[v]=true;
					if(!q.empty()&&d[v]<d[q.front()])q.push_front(v);
					else q.push_back(v);
				}
			}
		}
		for(int v:vs)pot[v]=d[v];
		return true;
	}
	ll fb=LLONG_MAX;
	bool repair(const Graph&all,const Vi&vs,const Vd&wt,
				Vd&pot,I A,int K,bool detect=false){
		std::deque<int>q;
		for(int v:vs){
			I y=pot[v];d[v]=y/A-(y%A<0);hp[v]=0;iq[v]=true;
			if(detect)parent[v]=0;
		}
		std::size_t j=0;
		while(j<vs.size()||!q.empty()){
			int u;
			if(j<vs.size())u=vs[j++];
			else{u=q.front();q.pop_front();}
			iq[u]=false;
			if(detect&&(fb-=1LL+all[u].size())<0){
				for(int y:vs)iq[y]=false;
				return false;
			}
			I du=d[u]+hp[u];
			for(auto[v,e]:all[u]){
				I x=du+wt[e]-d[v];
				if(x>=hp[v])continue;
				if(detect&&(parent[v]=parent[u]+1)>=int(vs.size()))
					fail();
				if(x<-K){
					for(int y:vs)iq[y]=false;
					return false;
				}
				hp[v]=int(x);
				if(!iq[v]){iq[v]=true;q.push_back(v);}
			}
		}
		for(int v:vs){pot[v]=d[v]+hp[v];}
		return true;
	}

	// Scaling
	Vi sh,is,ls;Vec<char>vis;Vi td;
	void shift_solve(){
		ll vl=ord.size();
		for(int u:ord){ins[u]=true;vl+=out[u].size();}
		const int q=int(ord.size());bool ok0=quick(0,q,q-1,-1,4LL*vl);
		for(int u:ord)ins[u]=false;
		if(ok0){
			for(int u:ord)p[u]=d[u];
			return;
		}
		if(sh.empty()){sh.resize(n);is.resize(n);ls.resize(n);vis.resize(n);td.resize(n);}
		Vi tp,ready,fr0;tp.reserve(q);ready.reserve(q);fr0.reserve(q);
		for(int u:ord){
			is[u]=ls[u]=vis[u]=0;sh[u]=int(d[u]);td[u]=rev[u].size();
			for(auto a:rev[u]){if(w[a.id]<=0)++is[u];}
			if(!td[u])fr0.push_back(u);
			else if(!is[u])ready.push_back(u);
		}
		while(!fr0.empty()||!ready.empty()){
			auto&ls1=fr0.empty()?ready:fr0;int u=ls1.back();ls1.pop_back();
			if(vis[u])continue;
			tp.push_back(u);vis[u]=1;
			for(auto[v,e]:out[u])if(!vis[v]){
				--td[v];
				if(w[e]<=0)--is[v];
				if(!td[v])fr0.push_back(v);
				else if(w[e]<=0&&!is[v])ready.push_back(v);
			}
		}
		if(int(tp.size())!=q){
			if(used_scaling)fail();
			for(int u:ord)if(!vis[u])tp.push_back(u);
		}
		for(int i=0;i<q;i++){int u=tp[i];vis[u]=0;td[u]=i;}
		Vi hd;Vec<II>lk;int low=0;
		for(int u:ord)low=min(low,sh[u]);
		const int floor=-2*(q-1);const int rnd=1+lg2(q);bool clean=false;
		for(int rd0=0;rd0<rnd;rd0++){
			bool go=false;
			for(int u:tp){
				for(auto[v,e]:out[u]){
					I val=sh[u]+w[e];
					if(val>=sh[v])continue;
					if(v==u||val<floor)fail();
					if(td[v]<td[u])go=true;
					sh[v]=int(val);low=min(low,sh[v]);
				}
			}
			if(!go){clean=true;break;}
			hd.assign(1-low,-1);lk.clear();
			auto put=[&](int u,int val){
				sh[u]=val;int z=val-low;
				int j=int(lk.size());lk.emplace_back(u,hd[z]);hd[z]=j;
			};
			for(int u:ord)put(u,sh[u]);
			for(int z=low;z<=0;z++)while(hd[z-low]>=0){
				auto[u,nx]=lk[hd[z-low]];hd[z-low]=nx;
				if(sh[u]!=z)continue;
				for(auto[v,e]:out[u])if(z+len[e]<sh[v])put(v,z+len[e]);
			}
			bool viol=false;
			for(int u:tp){
				for(auto[v,e]:out[u])if(w[e]<0&&sh[u]+w[e]<sh[v]){viol=true;break;}
				if(viol)break;
			}
			if(!viol){clean=true;break;}
		}
		if(clean){
			for(int u:ord)p[u]=sh[u];
			return;
		}
		int bd=0;
		for(int u:ord)for(auto[v,e]:out[u]){
			w[e]+=sh[u]-sh[v];
			if(w[e]<0){
				assert(w[e]>=-2);int b=-int(w[e]);
				if(b>ls[v]){bd+=b-ls[v];ls[v]=b;}
			}
		}
		for(int u:ord)p[u]=0;
		if(bd){
			Vi old;old.swap(ord);
			auto filter=[&](Graph&g){
				for(int u:old){
					int pos=g.off[u];
					for(auto[v,e]:g[u])if(w[e]<bd){
						g.arc[pos++]={v,e};len[e]=int(max<I>(0,w[e]));
						if(!vis[u]){vis[u]=1;ord.push_back(u);}
					}
					g.stop[u]=pos;
				}
			};
			filter(out);filter(rev);int ct=int(ord.size());solve(0,ct,ct-1);old.swap(ord);
		}
		for(int u:ord){p[u]+=sh[u];assert(p[u]>=-2LL*(q-1)&&p[u]<=0);}
	}

	Vd base_run(int s){
		try{
			parent[s]=s;out.build(n,es,false,&hp);
			if(dag_try(s))return take_dist();
			I low=order_from(s);compact();int N=(int)ord.size();
			if(ef&&gain_try(s))return take_dist();
			if(low==0)return dijkstra(s);
			const ll vol=N+(ll)w.size();
			if(quick(0,N,N-1,s,8*vol)||sweep(s))return take_dist();
			light_order(-2*low);
			if(quick(0,N,N-1,s,4*vol)||sweep(s))return take_dist();
			p.resize(n);
			if(quick(0,N,N-1,-1,4*vol)){
				p.swap(d);
				for(int u:ord)for(auto[v,e]:out[u])w[e]+=p[u]-p[v];
				auto ans=dijkstra(s);
				for(int v:ord)ans[v]+=p[v]-p[s];
				return ans;
			}
			if(!ef&&gain_try(s))return take_dist();
			Vd rem;divs=normalize(s,low,rem);
			if(!divs)return take_dist();
			auto undo=[&](Vd ans){
				if(divs>1)for(int v:ord)ans[v]=ans[v]*divs+rem[v]-rem[s];
				return ans;
			};
			if(low==0)return undo(dijkstra(s));
			used_scaling=true;const I F=N+1LL;const int m=int(w.size());
			Graph all=std::move(out);Vi rch=std::move(ord);ord.clear();ord.reserve(N);
			Vd pot(n),bs;bs.swap(w);w.resize(m);len.resize(m);const Vd wt=bs;
			for(I&x:bs)x*=F;
			Vi live(m),sel;std::iota(live.begin(),live.end(),0);sel.reserve(m);
			Vi ls0(n,0);
			for(int u:rch)ins[u]=false;
			for(Graph*g:{&out,&rev}){g->off.assign(n+1,0);g->stop.resize(n);g->arc.resize(m);}
			const int bitsN=1+lg2(N);
			const int K=bitsN*(1+lg2(bitsN));
			fb=(4LL+bitsN)*(N+1LL*m);I need=-low*F;
			while(need>1){
				if(need<(K+1)*F&&fb>=N+1LL*m&&(
					((fb-=5LL*(N+1LL*m)),wide_probe(all,rch,wt,pot,F))||
					repair(all,rch,wt,pot,F,K,true))){
					rounded=true;break;
				}
				ull hi=(ull)(need>>64);
				int msb=hi?127-__builtin_clzll(hi):63-__builtin_clzll((ull)need);
				const int bit=max(0,msb-1);const I unit=I(1)<<bit,msk=unit-1;
				int bd=0;
				for(int e:live){
					auto[u,v]=es[e];I x=bs[e]+pot[u]-pot[v];
					w[e]=1+(x>=0?((x+msk)>>bit):-((-x)>>bit));
					if(w[e]<0){
						int b=int(-w[e]);assert(b<=2);
						if(b>ls0[v]){bd+=b-ls0[v];ls0[v]=b;}
					}
				}
				assert(bd>0);sel.clear();ord.clear();
				auto include=[&](int u){
					if(!ins[u]){ins[u]=true;ord.push_back(u);out.off[u]=rev.off[u]=0;}
				};
				for(int e:live)if(w[e]<bd){
					auto[u,v]=es[e];include(u);include(v);++out.off[u];++rev.off[v];
					len[e]=int(max<I>(0,w[e]));sel.push_back(e);
				}
				int no=0,nr=0;
				for(int u:ord){
					ins[u]=false;no+=out.off[u];nr+=rev.off[u];out.stop[u]=out.off[u]=no;
					rev.stop[u]=rev.off[u]=nr;
				}
				for(int j=(int)sel.size()-1;j>=0;--j){
					int e=sel[j];auto[u,v]=es[e];out.arc[--out.off[u]]={v,e};
					rev.arc[--rev.off[v]]={u,e};
				}
				shift_solve();
				for(int u:ord){pot[u]+=unit*p[u];ls0[u]=0;}
				need=0;int keep=0;
				for(int e:live){
					auto[u,v]=es[e];I x=bs[e]+pot[u]-pot[v];assert(x>-2*unit);
					need=max(need,-x);
					if(x>=0&&(x>>bit)>=2*(N-1))continue;
					live[keep++]=e;
				}
				live.resize(keep);
			}
			out=std::move(all);ord=std::move(rch);
			for(int e=0;e<m;++e){
				auto[u,v]=es[e];w[e]=(rounded?wt[e]:bs[e]+1)+pot[u]-pot[v];
				assert(w[e]>=0);
			}
			auto ans=dijkstra(s);
			for(int v:ord){I z=ans[v]-pot[s]+pot[v];ans[v]=rounded?z:z/F-(z%F<0);}
			return undo(std::move(ans));
		}catch(NegativeCycle&){parent.clear();return{};}
	}
};

inline std::string decimal(I x){
	if(x == INF) return "INF";
	std::string s;
	bool neg = x < 0;
	do {
		s += char('0' + std::abs(int(x % 10)));
		x /= 10;
	} while(x);
	if(neg) s += '-';
	std::reverse(s.begin(), s.end());
	return s;
}

}  // namespace negative_sssp_rim

struct NegativeSSSP{
	using I = negative_sssp_rim::I;
	using Solver = negative_sssp_rim::Solver;
	static constexpr I INF = negative_sssp_rim::INF;
	std::vector<I> dist;
	std::vector<int> parent;
	bool has_negative_cycle;

	// graph[u] contains (to, cost) pairs.
	template<class Edge>
	NegativeSSSP(const std::vector<std::vector<Edge>>& graph, int source){
		if(graph.size() > INT_MAX/4 || unsigned(source) >= graph.size())
			throw std::out_of_range("source");
		const int n = int(graph.size());
		Solver solver(n);
		int m = 0;
		for(const auto& row : graph){
			if(row.size() > unsigned(INT_MAX-n-m)) throw std::out_of_range("edge count");
			m += int(row.size());
		}
		solver.reserve_edges(m);
		for(int u = 0; u < n; ++u){
			for(const auto& [to, cost] : graph[u]){
				static_assert(std::is_integral_v<decltype(to)>);
				static_assert(std::is_integral_v<decltype(cost)> &&
					std::is_signed_v<decltype(cost)> && sizeof(cost) <= sizeof(long long));
				if(static_cast<std::size_t>(to) >= graph.size()) throw std::out_of_range("vertex");
				solver.add(u, int(to), cost);
			}
		}
		dist = solver.run(source);
		has_negative_cycle = dist.empty();
		parent = std::move(solver.parent);
	}

	std::vector<int> path_to(int t) const{
		if(has_negative_cycle) return {};
		if(unsigned(t) >= parent.size()) throw std::out_of_range("target");
		return negative_sssp_rim::restore_path(parent, t);
	}

	static std::string decimal(I x){ return negative_sssp_rim::decimal(x); }
};

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_NEGATIVE_SSSP_HPP_INCLUDED
