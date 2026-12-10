
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);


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


char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}


void registerFunctions()
{

    registerMulFunction(mul_submit, mul_submit_desc);


    registerMulFunction(mul, mul_desc);
}


int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
