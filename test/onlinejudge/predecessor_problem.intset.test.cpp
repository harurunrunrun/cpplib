// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/predecessor_problem

#include <algorithm>
#include <memory>
#include <vector>
#include <utility>
#include <string>
#include <string_view>

#include "../../src/structure/io/fastio.hpp"
#include "../../src/structure/ordered_set/set/integer_set.hpp"

using namespace std;

int main(){
    fastio io;
    int N, Q;
    io.readint(N);
    io.readint(Q);
    constexpr unsigned capacity = 10000000;
    auto IS = [&](){
        auto bits = make_unique_for_overwrite<char[]>(capacity + 1);
        io.readstr(bits.get());
        return Int_Set<unsigned int, capacity>(string_view(bits.get()));
    }();
    for(int i=0;i<Q;i++){
        int c,k;
        io.readint(c);
        io.readint(k);
        if(c==0){
            IS.insert(k);
        }else if(c==1){
            IS.erase(k);
        }else if(c==2){
            if(IS.contain(k)){
                io.write('1');
            }else{
                io.write('0');
            }
            io.write('\n');
        }else if(c==3){
            auto val=IS.least(k);
            if(val.has_value()){
                io.writeint(*val);
            }else{
                io.writeint(-1);
            }
            io.write('\n');
        }else{
            auto val=IS.most(k);
            if(val.has_value()){
                io.writeint(*val);
            }else{
                io.writeint(-1);
            }
            io.write('\n');
        }
    }
}
