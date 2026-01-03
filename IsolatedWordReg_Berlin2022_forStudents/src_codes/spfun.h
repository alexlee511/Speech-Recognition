#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include <string.h>
#include <dos.h>
#include <malloc.h>
#include <math.h>
#include <direct.h>
#include <io.h>
#include <float.h>

#include <iostream>
#include  <fstream>
#include <iomanip>
#include <cstring>
using namespace std;

     
#define Max_Frame_Num 2000
#define Max_Model_Seq 100
#define   Num_State            6
#define   Vec_Size             39
#define   Min_Delta            -1.0e30
#define   Max_Mix              32
#define   Max_Stage            2    // maximum number of stage 
#define   SYL_LEN              4    // Max No. of models in a syllable

struct Model_struct{
                    char   Name[20];
	                short  State;
                    short  Phone_ID;
					float  Mean[Num_State][Max_Mix][Vec_Size];
                    float  Var[Num_State][Max_Mix][Vec_Size];
                    float  Trans[Num_State][Num_State];
                    float  GConst[Num_State][Max_Mix];
                    float  Mix_Weight[Num_State][Max_Mix];
                    short  Mix[Num_State];

                    } ;


void getname(void);//讀進中文名字
//////////////////////////////////////////////////////////////////////
void Allocate_Model_Memory(int HMMNO);
void Load_HMM_FILES(char *ModelDir);
void Get_Fil_B(int i, int j, int k);
//////////function definitions for feature extraction ////////////////
void MyDeltaMFCC(int type);
int  Feature_OLD();
void SetFFTConsts(void);
float *CreateVector(int size);
float Mel(int k);
float *CreateCentreF();
int  *CreateLoBin(int max, float *cf);
float *CreateLoWt(int max, float *cf, int *loBin);
void Ham (float *s);
void GenHamWindow(void);
void PreEmphasise (float *s, float k);
void Realft (float *s);
void FFT(float *s, int invert);
void ZeroVector(float *v,int porder);
void Delta_Cepstrum(void);
void Delta_Delta_Cepstrum(void);
void Set_Const();
int  Feature();
void MFconvert(short *sp);
void MyDeltaMFCC(int type);
void MyDelta_Delta_MFCC(int type);
void MFCC_SYN(int block_pos);
///////////////////////////////////
void Read_Name_Information();//讀入人名以及對應之HMMs
int SB_Recording();//main of SoundBlaster Card Recording 20040808
void main_BatchTest();//20040808
void main_OnlineRecording();//20040808
