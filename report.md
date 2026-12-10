# Lab 4 · Cache Lab 实验报告

## 实验目标

本次实验完成四个 part。

1. **Part A**：补全 `csim.c` 中的单次访存模拟，统计访存 trace 上的命中、缺失和替换次数。
2. **Part B**：优化矩阵转置 `trans.c`，让模拟缓存上的 miss 尽量少。
3. **Part C**：优化矩阵乘法 `mul.c`，让模拟缓存上的 miss 尽量少。
4. **Bonus**：给定一个参数未知的缓存，只能通过读写它来推断它的全部参数，写在 `solver.c` 中。

## Part A：缓存模拟器

在 `access_cache()` 里，我先从地址中取出块号、组索引和 tag，再在对应缓存组查找。命中时更新该行的访问时间；缺失时先使用空行，缓存组已满时则替换最久没有访问的行。每次缺失都会增加 misses，替换时再增加 evictions。`M` 操作会由框架调用两次，因此第二次访问会按一次普通命中处理。

![Part A 缓存模拟器与参考结果对照，原始分 27/27](report-images/part-a-csim.png)

本地测试结果通过。

### 代码

```c
typedef struct {
    int valid;
    uint64_t tag;
    uint64_t last_used;
} line_t;

static int s = -1, E = -1, b = -1, verbose = 0;

static line_t *cache = NULL;
static uint64_t tick = 0;
static int hits = 0, misses = 0, evictions = 0;

static void access_cache(uint64_t addr){
	uint64_t block=b==64?0:addr>>b;
	size_t idx=block&(((size_t)1<<s)-1);
	uint64_t tag=block>>s;
	line_t *set=cache+idx*E;
	int empty=-1,lru=-1;
	tick++;
	for(int i=0;i<E;i++){
		if(!set[i].valid){
			if(empty<0) empty=i;
			continue;
		}
		if(set[i].tag==tag){
			hits++;
			set[i].last_used=tick;
			if(verbose) printf(" hit");
			return;
		}
		if(lru<0||set[i].last_used<set[lru].last_used) lru=i;
	}
	misses++;
	if(verbose) printf(" miss");
	if(empty<0){
		evictions++;
		if(verbose) printf(" eviction");
		empty=lru;
	}
	set[empty]=(line_t){.valid=1,.tag=tag,.last_used=tick};
}
```

## Part B：矩阵转置

评测缓存有 32 组，采用直接映射，每个缓存块有 32 字节。32×32 矩阵使用 8×8 分块，每次处理一行的 8 个元素。64×64 矩阵更容易发生组冲突，所以我把每个 8×8 分块拆成四个 4×4 区域，先暂存右上区域，再交换和转置各区域。其他尺寸使用 16×16 分块，并在矩阵边缘处理不完整的小块。

![Part B 64×64 转置通过正确性检查，1,180 次 miss](report-images/part-b-transpose.png)

| 矩阵尺寸 | miss 数 | 正确性 |
| --- | ---: | --- |
| 32×32 | 288 | 通过 |
| 64×64 | 1,180 | 通过 |
| 61×67 | 1,993 | 通过 |

本地测试结果通过。

### 代码

```c
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M,int N,int A[N][M],int B[M][N]){
	int a0,a1,a2,a3,a4,a5,a6,a7;
	if(M==64&&N==64){
		for(int i=0;i<N;i+=8) for(int j=0;j<M;j+=8){

			for(int r=i;r<i+4;r++){
				a0=A[r][j]; a1=A[r][j+1]; a2=A[r][j+2]; a3=A[r][j+3];
				a4=A[r][j+4]; a5=A[r][j+5]; a6=A[r][j+6]; a7=A[r][j+7];
				B[j][r]=a0; B[j+1][r]=a1; B[j+2][r]=a2; B[j+3][r]=a3;
				B[j][r+4]=a4; B[j+1][r+4]=a5; B[j+2][r+4]=a6; B[j+3][r+4]=a7;
			}

			for(int c=j;c<j+4;c++){
				a0=A[i+4][c]; a1=A[i+5][c]; a2=A[i+6][c]; a3=A[i+7][c];
				a4=B[c][i+4]; a5=B[c][i+5]; a6=B[c][i+6]; a7=B[c][i+7];
				B[c][i+4]=a0; B[c][i+5]=a1; B[c][i+6]=a2; B[c][i+7]=a3;
				B[c+4][i]=a4; B[c+4][i+1]=a5; B[c+4][i+2]=a6; B[c+4][i+3]=a7;
			}
			for(int r=i+4;r<i+8;r++){
				a0=A[r][j+4]; a1=A[r][j+5]; a2=A[r][j+6]; a3=A[r][j+7];
				B[j+4][r]=a0; B[j+5][r]=a1; B[j+6][r]=a2; B[j+7][r]=a3;
			}
		}
		return;
	}
	if(M==32&&N==32){
		for(int i=0;i<N;i+=8) for(int j=0;j<M;j+=8){
			for(int r=i;r<i+8;r++){
				a0=A[r][j]; a1=A[r][j+1]; a2=A[r][j+2]; a3=A[r][j+3];
				a4=A[r][j+4]; a5=A[r][j+5]; a6=A[r][j+6]; a7=A[r][j+7];
				B[j][r]=a0; B[j+1][r]=a1; B[j+2][r]=a2; B[j+3][r]=a3;
				B[j+4][r]=a4; B[j+5][r]=a5; B[j+6][r]=a6; B[j+7][r]=a7;
			}
		}
		return;
	}
	for(int i=0;i<N;i+=16) for(int j=0;j<M;j+=16){
		for(int r=i;r<N&&r<i+16;r++){
			for(int c=j;c<M&&c<j+16;c++) B[c][r]=A[r][c];
		}
	}
}
```

## Part C：矩阵乘法

`mul_submit()` 每次处理输出矩阵的 8 列，并把归约维度也分成每块 8 个元素。固定一行 A 后，连续读取这行的一小段，同时读取 B 中对应的 8 列，把乘积累加到 8 个局部和中。每处理完一个归约块，就把部分和写入 C，供下一个块继续累加。这样可以复用刚读入的 B 数据，减少反复从缓存加载的次数。

![Part C 32×32 矩阵乘法通过正确性检查，2,551 次 miss](report-images/part-c-multiply.png)

本地测试结果通过。

### 代码

```c
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M,int N,int A[N][M],int B[M][N],int C[N][N]){
	int s0,s1,s2,s3,s4,s5,s6,s7,a;
	for(int j=0;j+7<N;j+=8){

		for(int l=0;l<M;l+=8) for(int i=0;i<N;i++){
			if(l==0){
				s0=s1=s2=s3=s4=s5=s6=s7=0;
			}else{
				s0=C[i][j]; s1=C[i][j+1]; s2=C[i][j+2]; s3=C[i][j+3];
				s4=C[i][j+4]; s5=C[i][j+5]; s6=C[i][j+6]; s7=C[i][j+7];
			}
			for(int k=l;k<M&&k<l+8;k++){
				a=A[i][k];
				s0+=a*B[k][j]; s1+=a*B[k][j+1]; s2+=a*B[k][j+2]; s3+=a*B[k][j+3];
				s4+=a*B[k][j+4]; s5+=a*B[k][j+5]; s6+=a*B[k][j+6]; s7+=a*B[k][j+7];
			}
			C[i][j]=s0; C[i][j+1]=s1; C[i][j+2]=s2; C[i][j+3]=s3;
			C[i][j+4]=s4; C[i][j+5]=s5; C[i][j+6]=s6; C[i][j+7]=s7;
		}
	}
	for(int i=0;i<N;i++){
		for(int j=N-N%8;j<N;j++){
			s0=0;
			for(int k=0;k<M;k++) s0+=A[i][k]*B[k][j];
			C[i][j]=s0;
		}
	}
}
```

## Bonus：缓存逆向

**块偏移位数 `b`**。先清空缓存并读取地址 0，再依次读取偏移 2<sup><i>k</i></sup> 处的地址。`k < b` 时，这些地址都在首块内，读回都会命中。`k = b` 时，地址正好落到下一块，第一次缺失就给出了 `b`。若偏移 64 字节仍命中，根据题目给出的上界可直接确定 `b = 7`。

**相联度 `E`**。探测地址的间隔取 2<sup><i>b</i> + 9</sup> 字节，也就是 2<sup>9</sup> 个块。由于组索引最多占 9 位，所有探测块都落在同一组。每轮清空缓存后，先读入一批不同的块，再按原顺序回读。块数不超过 `E` 时可以全部放下，回读全部命中。块数超过 `E` 时，至少有一块在回读开始时已被换出，回读到第一块被换出的块时就会缺失。逐步增加块数，找到仍能全部命中的最大值，上限为 16。

**组索引位数 `s`**。测出 `E` 后，从 `k = 1` 开始，用 2<sup><i>b</i> + <i>k</i></sup> 字节的间隔读入并回读 `E+1` 个块。`k < s` 时，组索引至少交替经过两个不同的组，每组最多分到 ⌈(<i>E</i> + 1)/2⌉ 个块，不超过 `E`，所以回读全部命中。`k = s` 时，所有块都落在同一组，必有一次回读缺失。如果 `k = 1` 到 `8` 都能全部命中，就取上界 `s = 9`。

**写分配 `write_allocate`**。清空缓存后写地址 0，这次写一定缺失。随后读同一地址，命中说明写缺失调入了该块，取值为 1。读缺失时取值为 0。

**替换策略 `policy`**。清空缓存后，按顺序读入同组的 `E` 个块，重新访问第一个块，再读入一个新块。FIFO 会换出第一个块，LRU 会换出第二个块。随后按原顺序回读旧块，在第一次缺失时立即停止，因此这个缺失直接指出了刚才被换出的块。每轮都从空缓存开始，最多重复 32 轮。如果某轮换出了第三个或更靠后的块，或两轮换出的位置不同，就判为 RANDOM。对于均匀独立的随机替换，连续 32 轮都恰好换出第一个块或都恰好换出第二个块的概率为 2/<i>E</i><sup>32</sup>。`E = 1` 时每组只有一行，换出位置固定，程序直接填 LRU。

以 `E = 4` 为例，取映射到同一组的五个块 `A、B、C、D、X`。从空缓存开始，访问顺序为 A → B → C → D → A → X → A。

| 步骤 | 读取 | LRU | FIFO |
| --- | --- | --- | --- |
| 1–4 | `A、B、C、D` | 四次缺失，填满该组 | 四次缺失，填满该组 |
| 5 | `A` | 命中，`A` 成为最近访问的块 | 命中，`A` 仍是最早调入的块 |
| 6 | `X` | 缺失，换出 `B` | 缺失，换出 `A` |
| 7 | `A` | 命中 | 缺失 |

第 6 步选中的换出块首次不同，第 7 步首次能从命中和缺失的返回结果中看出差异。

![Bonus 缓存探测结果，几何参数 8/8、写分配 8/8、替换策略 6/6](report-images/bonus-solver.png)

本地测试结果通过。

### 代码

```c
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
```

## 总评测结果

在 x86_64 Linux 环境下执行 `make clean && make` 以及 `python3 driver.py -A -i 25803050053` 运行完整评测，自动评测得分为 **110/110**。

![完整评测汇总，110/110](report-images/driver-results.png)
