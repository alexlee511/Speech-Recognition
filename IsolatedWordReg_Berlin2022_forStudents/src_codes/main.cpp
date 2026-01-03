#include "spfun.h"


#define MAX_NAME 50
#define MAX_LEN 8//最多6個model含(initial&final)
#define MAX_STATE 6//最多6個state(第一個和最後一個是空的作為串接用)
#define MAX_WAVE_SIZE 32000*10 // 32000 bytes per sec for 16KHz 
char Directory[300];
struct Model_struct *Model; //HMM model的 struct
char data[MAX_WAVE_SIZE];
int Total_Frame;//frame number為多少，即語音feature vector的數目

///////////////////////////
extern short  Total_HMM;
extern short *speechdata;
extern int Back_End,Front_End;
extern float  B_O[Max_Frame_Num][160][Num_State];
extern float  Cep_Data1[Max_Frame_Num][Vec_Size];

////////////////////////////////////////////
int   Len[MAX_NAME];//存放每個人名的HMM的model數
int   ID_List[MAX_NAME][MAX_LEN];//存放每個人名所用到的HMM的model的編號ID, Donot use
int   HMM_ID_List[MAX_NAME][MAX_LEN];//存放每個人名所用到的HMM的model的編號ID
float Delta[MAX_NAME][MAX_LEN][MAX_STATE];//Viterbi 中的 delta(t)
float Score[MAX_NAME];//每個人的分數
char  namelist[MAX_NAME][20];
char  Name[MAX_NAME][20];
int   Name_No; //實際人名的個數
int   result=0;
///////////////////////////

////////////////////////////

int main()
{
  int waveformlength;
	
	
   //main_OnlineRecording();   // online recognition
  main_BatchTest();   // batch-mode recognition
  //waveformlength=SB_Recording(); // only recording a waveform and playback
  return 0;
}

void main_OnlineRecording()
{
   
   FILE *LIST,*WAVSRC,*filelist,*INF;
   char ModelPath[200],buf[300],buf1[300],buf2[300],testfn[300],Continue_Flag;
   int filesize,i,j,k,Index,frame,name_id,model_len,Top1_Index,Correct_Word_No;
   float val1,val2,max_val;
   
    getcwd(Directory,200);  //取得本程式執行位置
    ///////初始工作 ////////////////
    Allocate_Model_Memory((int)151); //Allocate HMM Model Memory,初設最多有 160 HMM  
    Set_Const();//for feature extraction
   ////////讀入 HMM models///////////////////////
    sprintf(ModelPath,"%s\\HMM_model",Directory);
	printf("%s \n",ModelPath);
    Load_HMM_FILES(ModelPath); 
    printf("Model[total=%3d] Loading OK...\n",Total_HMM);
    ////////讀入 每個人名及其對應之 HMMs /////////////////////
	Read_Name_Information();
	/////////讀入 wave 檔 辨識//////////
    
	do
	{
      filesize=SB_Recording();
      speechdata=(short *)data;
      Front_End=0;
	  Back_End=filesize/2; //因為每一個 sample為2 bytes
      ////////////////////////////////
      Total_Frame=Feature(); //Caculate feature vector 
                          //feature vector存在  Cep_Data1[j][i] 
                          //j是time index, i 是 vector dimension index
      printf("Total Frame Num (Total feature vector Num)=%d\n",Total_Frame);
      /////////////////////////////////
       for (i=0;i<Total_Frame;i+=1) //Caculate model state observation in advance
          for (int j=0;j<Total_HMM;j++)
               for (k=1;k<Model[j].State-1;k++)
                   Get_Fil_B(i,j,k);
       printf("State Observation Calculation OK\n");
       //結果以log(prob) （取log）形式存在存在  B_O[Max_Frame_Num][160][Num_State]; 
       ////////////////Initializatiog for Viterbi Search //////////////////
       for(name_id=0;name_id<Name_No;name_id++)//Names
        for(int model_len=0;model_len<Len[name_id];model_len++)//HMM models for a specific name 
          for(int k=0;k<Model[HMM_ID_List[name_id][model_len]].State;k++)//HMM state
             Delta[name_id][model_len][k]=(float)Min_Delta;

         for(name_id=0;name_id<Name_No;name_id++)
      	     Delta[name_id][0][0]=(float)0.0;
        //////////////////////////////////////////
    
      //Please write your viterbi codes 20070104


      Continue_Flag='n';
	  printf("Will continue the test (y or Y):");
	  Continue_Flag=getchar();

	}while(Continue_Flag=='y'||Continue_Flag=='Y') ;

  
    
}//End of main_OnlineRecording()



void main_BatchTest()
{
   FILE *LIST,*WAVSRC,*filelist,*INF;
   char ModelPath[200],buf[300],buf1[300],buf2[300],testfn[300];
   int filesize,i,j,k,Index,frame,name_id,model_len,Top1_Index,Correct_Word_No;
   float val1,val2,max_val;
	char error_name[MAX_NAME*30];

   getcwd(Directory,200);  //取得本程式執行位置
   ///////初始工作 ////////////////
   Allocate_Model_Memory((int)151); //Allocate HMM Model Memory,初設最多有 160 HMM  
   Set_Const();//for feature extraction
   ////////讀入 HMM models///////////////////////
    sprintf(ModelPath,"%s\\HMM_model",Directory);
	printf("%s \n",ModelPath);
    Load_HMM_FILES(ModelPath); 
    printf("Model[total=%3d] Loading OK...\n",Total_HMM);
    ////////讀入 每個人名及其對應之 HMMs /////////////////////
	Read_Name_Information();
	/////////讀入 wave 檔 辨識//////////
    

    //sprintf(buf,"%s\\testwavefilelist.txt",Directory);
    sprintf(buf,"%s\\teststuwavefilelist.txt",Directory);
	if((INF=fopen(buf,"rb"))==NULL)
    {
    printf(" %s file open error\n",buf);
    exit(1);
    }
	Index=0;
	Correct_Word_No=0;
    while (!feof(INF))
	{
      fscanf(INF,"%s ",testfn);
	  sprintf(buf,"%s%s",Directory,testfn);
	  printf("[%3d] %s\n",Index,testfn);
      if ((WAVSRC = fopen(buf,"rb"))==NULL)
       {
             printf("Open WaveFile: %s Error!!\n",buf);
             getchar();
             exit(1);
       }
      filesize=filelength(fileno(WAVSRC));
      speechdata=(short *)data;
      fread(data,filesize,1,WAVSRC);
	  fclose(WAVSRC); 
      Front_End=0;
	  Back_End=filesize/2; //因為每一個 sample為2 bytes
     ////////////////////////////////
      Total_Frame=Feature(); //Caculate feature vector 
                          //feature vector存在  Cep_Data1[j][i] 
                          //j是time index, i 是 vector dimension index
      printf("Total Frame Num (Total feature vector Num)=%d\n",Total_Frame);
      /////////////////////////////////
       for (i=0;i<Total_Frame;i+=1) //Caculate model state observation in advance
          for (int j=0;j<Total_HMM;j++)
               for (k=1;k<Model[j].State-1;k++)
                   Get_Fil_B(i,j,k);
       printf("State Observation Calculation OK\n");
      //結果以log(prob) （取log）形式存在存在  B_O[Max_Frame_Num][160][Num_State]; 
     ////////////////Initializatiog for Viterbi Search //////////////////
     for(name_id=0;name_id<Name_No;name_id++)//Names
        for(int model_len=0;model_len<Len[name_id];model_len++)//HMM models for a specific name
            for(int k=0;k<Model[HMM_ID_List[name_id][model_len]].State;k++) //HMM state
                Delta[name_id][model_len][k]=(float)Min_Delta;

      for(name_id=0;name_id<Name_No;name_id++)
     		Delta[name_id][0][0]=(float)0.0;
     
      //Please write your viterbi codes 2022.11.23
		for(frame=0;frame<Total_Frame;frame++) //輸入語句有多少個feature vectors
		{
	        for(name_id=0;name_id<Name_No;name_id++) //對於所有人名展開HMM平面
	        {
	            for(model_len=Len[name_id]-1;model_len>=0;model_len--) //HMM models for a specific name
	            {
	                for(k=Model[HMM_ID_List[name_id][model_len]].State-2;k>=1;k--)//HMM state
	                {
	                    val1=Delta[name_id][model_len][k-1]+Model[HMM_ID_List[name_id][model_len]].Trans[k-1][k];//來自前一個時間、前一個狀態
	                    val2=Delta[name_id][model_len][k]+Model[HMM_ID_List[name_id][model_len]].Trans[k][k];//來自前一個時間、同一個狀態
	                    if(val1 > val2)
	                        max_val=val1;
	                    else
	                        max_val=val2;
	                    Delta[name_id][model_len][k]=max_val+B_O[frame][HMM_ID_List[name_id][model_len]][k];
	                } //for HMM state
	                Delta[name_id][model_len][0]=Delta[name_id][model_len-1][Model[HMM_ID_List[name_id][model_len-1]].State-2]+Model[HMM_ID_List[name_id][model_len-1]].Trans[Model[HMM_ID_List[name_id][model_len-1]].State-2][Model[HMM_ID_List[name_id][model_len-1]].State-1];
	            } //for Model_len
	            Delta[name_id][0][0]=(float) Min_Delta;
	            Score[name_id]=Delta[name_id][Len[name_id]-1][Model[HMM_ID_List[name_id][Len[name_id]-1]].State-2];
	        } //for name_id
		} //for speech frame
		
		float max_val=(float) Min_Delta;
        Top1_Index=-1;
        for (name_id=0;name_id<Name_No;name_id++)
       {
         if(Score[name_id]>max_val)
	     {
	            max_val=Score[name_id];
	            Top1_Index=name_id;
	        }
	   }
	       printf("Ground Truth: %s |Predict: %s\n",Name[Index], Name[Top1_Index]);
	       if(Top1_Index==Index){
	            Correct_Word_No+=1;
	       }
	       else{
	            strcat(error_name,Name[Index]);
	            strcat(error_name,",");
	       }
 

     Index++; //Test File Index
	}//while test file
	fclose(INF);
	
	printf("----------------------------------------\n");
	printf("Recognition Rate =(%d/%d)",Correct_Word_No,Index);
    printf("\nERROR: %s\n", error_name);
    return;
    
}//End of main


void Read_Name_Information()
{
    FILE *INF;
	int i;
	char buf[300];
	
    //sprintf(buf,"%s\\name_num40-200408.txt",Directory);
	//sprintf(buf,"%s\\name_num40-200408-sil.txt",Directory);//包含前後靜音模型
	sprintf(buf,"%s\\stu_name_sil.txt",Directory);//包含前後靜音模型
	if((INF=fopen(buf,"rb"))==NULL)
    {
    printf(" %s file open error\n",buf);
    exit(1);
    }
	Name_No=0;
    while (!feof(INF))
	{
      fscanf(INF,"%s %d ",Name[Name_No],&Len[Name_No]);
	  printf("[%d] %s %d\n",Name_No,Name[Name_No],Len[Name_No]);
      for(i=0;i<Len[Name_No];i++)
          fscanf(INF,"%d ",&HMM_ID_List[Name_No][i]);
	  Name_No++;
	}
	fclose(INF);
}//Read_Name_Information()


void Get_Fil_B(int i, int j, int k)
{  
  double   diff[Max_Mix];
  double  MAX;
  int     m, n;
  double  value,value2;
  double temp;

  MAX = 1.0e30;
  double sum=(double)0.0; 
  
  for (m=0;m<Model[j].Mix[k];m++)
  {
    diff[m] =(double) 0.0;
    for (n=0;n<Vec_Size;n++)
     {
      value=(double)Cep_Data1[i][n]-(double)Model[j].Mean[k][m][n];
      diff[m] += value*value*(double)Model[j].Var[k][m][n];
     }
	 if(_finite(diff[m])==0||_isnan(diff[m])!=0||diff[m]<(double)1.0E-30) 
	      diff[m]=(double)1.0E-30;
	temp=(double)(diff[m]+(double)Model[j].GConst[k][m])*(double)(-0.5);
	value2=exp(temp);
	sum+=value2*(double)Model[j].Mix_Weight[k][m];
  
  }
  
  B_O[i][j][k] = (float)log(sum);
 
}  



void Read_Hmm(char *Name ,char *ModelPathName,struct Model_struct *Model)
{
  char   Tmp[1000], Hmm_Name[1000];
  FILE   *F_Hmm;
  int    s, dim, i, j, state, Mix_2, Now_Mix;
  float  gg;
  strcpy(Hmm_Name,Directory);

  //printf("%s\n",ModelPathName);
  if ((F_Hmm = fopen (ModelPathName,"rt"))==NULL)
  {
    char bbf[180];
	printf("Open HMM %s error!\n",Hmm_Name);
    exit(1);
  }

  Now_Mix = 1;
  for (i=0;i<Num_State;i++)
    Model->Mix[i] = 1;       // If mix=1, then it will be useful

  //Model->Phone_ID = Match_ID(Name); // Give the Model a ID define in "phone2.h"
  strcpy(Model->Name,Name);
  fscanf(F_Hmm, "%s",Tmp);
  while (!feof(F_Hmm))
  {
    if (strcmp(strupr(Tmp),"<BEGINHMM>")==0) ;
	else if (strcmp(strupr(Tmp), "~O")==0) ; //for HTK V2.1 above
    else if (strcmp(strupr(Tmp), "~H")==0) //for HTK V2.1 above
		  fscanf(F_Hmm, "%s ",Tmp);
    else if (strcmp(strupr(Tmp), "<MFCC_D>")==0) ;
	else if (strcmp(strupr(Tmp), "<MFCC>")==0) ;
    //else if (strcmp(Tmp, "<LPCEPSTRA_D>")==0) ;
    else if (strcmp(strupr(Tmp), "<NULLD>")==0) ;
    else if (strcmp(strupr(Tmp), "<DIAGC>")==0) ;
    else if (strcmp(strupr(Tmp), "<ENDHMM>")==0) break;
    else if (strcmp(strupr(Tmp), "<NUMSTATES>")==0)
         {
           fscanf(F_Hmm, "%d ", &state);
           Model->State = state;
         }
    else if (strcmp(strupr(Tmp), "<GCONST>")==0)
         {
           fscanf(F_Hmm, "%f ",&gg);
           Model->GConst[s-1][Now_Mix-1] = gg;
         }
    else if (strcmp(strupr(Tmp), "<VECSIZE>")==0)
           fscanf(F_Hmm, "%s ",Tmp);
    else if (strcmp(strupr(Tmp), "<STREAMINFO>")==0)
         {
           fscanf(F_Hmm, "%s ",Tmp);
           fscanf(F_Hmm, "%s ",Tmp);
         }
    else if (strcmp(strupr(Tmp), "<STATE>")==0)
           fscanf(F_Hmm, "%d ", &s);
    else if (strcmp(strupr(Tmp), "<MEAN>")==0)
         {
           fscanf(F_Hmm, "%d ", &dim);
           for (i=0;i<Vec_Size;i++)
           {
             fscanf(F_Hmm, "%f ", &gg);
             Model->Mean[s-1][Now_Mix-1][i] = gg;
           }
         }
    else if (strcmp(strupr(Tmp), "<VARIANCE>")==0)
         {
           fscanf(F_Hmm, "%d ", &dim);
           for (i=0;i<Vec_Size;i++)
           {
             fscanf(F_Hmm, "%f ", &gg);
             Model->Var[s-1][Now_Mix-1][i] = (float)1.0/gg;
           }
         }
    else if (strcmp(strupr(Tmp), "<TRANSP>")==0)
         {
           fscanf(F_Hmm, "%s ", Tmp);
           for (i=0;i<state;i++)
             for (j=0;j<state;j++)
             {
               fscanf(F_Hmm, "%e ", &gg);
               if (gg <=0.0)
                 gg= (float)1.0e-30;
                Model->Trans[i][j] =(float) log(gg);
             }
         }
    else if (strcmp(strupr(Tmp), "<NUMMIXES>")==0)
         {
           fscanf(F_Hmm, "%d ",&Mix_2);
           Model->Mix[s-1] = Mix_2;
         }
    else if (strcmp(strupr(Tmp), "<MIXTURE>")==0)
         {
           fscanf(F_Hmm, "%d ",&Now_Mix);
           fscanf(F_Hmm, "%f ",&gg);
           Model->Mix_Weight[s-1][Now_Mix-1] = gg;
         }
    else 
	{
		char errx[200]; 
		printf("Model:%s Idiot %s \n",Model->Name,Tmp);
		getchar();
	}
    fscanf(F_Hmm ,"%s",Tmp);
  }    /* End of while */
  fclose (F_Hmm);
}   /* End of Read_Hmm */



void Load_HMM_FILES(char *ModelDir)
{
	FILE *MLIST; 
	char l_buf1[1000],Pho_Model[1000];
	char ModelPathName[1000];
    int i;
	strcpy(l_buf1,Directory);
    strcat(l_buf1,"\\rcdmodel"); //HMM model list
    if ((MLIST =fopen(l_buf1,"rt"))==NULL)
	{
     printf("Open file models:%s error!\n",l_buf1);
     exit(1);
	}
    fscanf(MLIST,"%ld ",&Total_HMM);   

      
    for (i=0;i<Total_HMM;i++)
	{ 	 
     fscanf(MLIST,"%s ",Pho_Model);   
	 sprintf(ModelPathName,"%s\\%s",ModelDir,Pho_Model);
     Read_Hmm(Pho_Model,ModelPathName,(Model+i));
	 (Model+i)->Phone_ID=i;
	}//for	
    fclose(MLIST);
    //printf("Model[total=%3d] Loading OK...\n",Total_HMM);
}





void Allocate_Model_Memory(int HMMNO)  //Allocate HMM Model Memory 
{
	if ((Model=( struct Model_struct *)malloc( HMMNO*sizeof( struct Model_struct)))==NULL)
	{
     printf("HMM Memory allocation error !\n");
     exit(1);		
	}
}

