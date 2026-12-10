
#include "solver.h"

static int fits(uint32_t step,int cnt){
	cache_flush();
	for(int i=0;i<cnt;i++) cache_load(i*step);
	for(int i=0;i<cnt;i++) if(!cache_load(i*step)) return 0;
	return 1;
}

static int find_policy(uint32_t step,int E){
	if(E==1) return POLICY_LRU;
	int first=-1;
	for(int rep=0;rep<32;rep++){
		cache_flush();
		for(int i=0;i<E;i++) cache_load(i*step);
		cache_load(0);
		cache_load(E*step);

		int victim=0;
		while(victim<E&&cache_load(victim*step)) victim++;
		if(victim>1||(first>=0&&victim!=first)) return POLICY_RANDOM;
		first=victim;
	}
	return first==0?POLICY_FIFO:POLICY_LRU;
}

void solve(void){
	int b=0,s=1,E=1;
	cache_flush();
	cache_load(0);
	while(b<7&&cache_load(1u<<b)) b++;


	while(E<16&&fits(1u<<(b+9),E+1)) E++;
	while(s<9&&fits(1u<<(b+s),E+1)) s++;
	int policy=find_policy(1u<<(b+s),E);

	cache_flush();
	cache_store(0);
	int wa=cache_load(0);
	report(b,s,E,policy,wa);
}
