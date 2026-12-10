
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);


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




char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}


void registerFunctions()
{

    registerTransFunction(transpose_submit, transpose_submit_desc);


    registerTransFunction(trans, trans_desc);

}


int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}

