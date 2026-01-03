#include "spfun.h"
////////////////////////////
#define  Max_Frame  9000
#define  frameSize    320
#define  pOrder       18
#define  nParms       12
#define  numComps     24
#define  samplePeriod 625
#define  PI           3.1415927
#define  TPI          6.2831853
#define  preEmp       0.975
#define  hamSet        1

#define  MFCC           1
#define  MELSPEC      2
#define  MELFLOOR     1.0
#define  usePower     0
#define  withD        1
#define  withE        1
#define  wantMFCC0    1
#define  cepLift      0
#define  Frame_Move   160
#define  Delta_N  3
////////////////////////////
int totalFrames;
int  baseKind=MFCC;
float fres;
int N;
static int   hamWinSize=0;
float hamWin[frameSize];
static float escale=(float)0.1;
float  c[Max_Frame_Num][15];
float  Delta_Cep[Max_Frame_Num][15];
static float  Delta_Delta_Cep[Max_Frame_Num][15];
int kmax;
float pi_factor,mfnorm;
float  *cf;              /* 1..pOrder+1 centre frequencies */
int *lowBin;           /* 1..kmax lower bin map */
float  *lowWt;       /* 1..kmax lower weight */
float  *s;               /* input speech frame */
float  *p;               /* output vector */
float  *x;               /* 1..N fft workspace */
float  *bins;          /* 1..pOrder bins */
float  COSIN[nParms+1][pOrder+1];
////////////////////////////
int Back_End,Front_End;
short *speechdata;
float  B_O[Max_Frame_Num][160][Num_State];
float  Cep_Data[Max_Frame_Num][Vec_Size];  /* speech data */
float  Cep_Data1[Max_Frame_Num][Vec_Size];
short  Total_HMM;
////////////////////////////
int Feature()
{
 
   short *sp;
   int i,j;  
   totalFrames=(Back_End-Front_End)/Frame_Move-1;
   sp=(short *) (speechdata+Front_End);
   MFconvert(sp);
   Delta_Cepstrum(); 
   Delta_Delta_Cepstrum(); 
  
   for( i=0;i<12;i++)
   {
	   float mean=(float)0.0;
	   for(int j=0;j<totalFrames;j++)
	 	   mean=mean+Cep_Data[j][i];
	   mean=mean/(float)totalFrames;
	   for(j=0;j<totalFrames;j++)
	  	    Cep_Data1[j][i]= Cep_Data[j][i]-mean;
   }

   for( i=12;i<39;i++)
   {
	   for( j=0;j<totalFrames;j++)
	  	    Cep_Data1[j][i]= Cep_Data[j][i];
   }
   
  /*
   FILE *OUTFEA;
   OUTFEA=fopen("checkfea","wt");
   fprintf(OUTFEA,"totalFrames:%d\n",totalFrames); 
   
   for( j=0;j<totalFrames;j++)
   {
      fprintf(OUTFEA,"\n<<%d>>\n",j);   
	   for( i=0;i<39;i++)
	  	  fprintf(OUTFEA,"[%d] %5.4f ",i,Cep_Data1[j][i]);
   }
   fclose(OUTFEA);
   
    */

   /*
    for(i=0;i<24;i++)
    printf("%5.3f  ",  Cep_Data[0][i]);
    */
   return(totalFrames);
   
}



void Set_Const()
{
   int k,j,bin; 
   SetFFTConsts();
   kmax = N / 2; pi_factor =(float) PI/(float)pOrder;
   mfnorm = (float)sqrt((double)(2.0/(float)pOrder));
   cf=CreateCentreF();
  /* printf("CF:\n");
   for(i=1;i<=pOrder+1;i++)
    printf("%5.2f  ",cf[i]);
   printf("\n");
  */
   lowBin=CreateLoBin(kmax,cf);
   /* printf("Bins:\n");*/
     bin = -1;
      for (k=1; k<=kmax; k++)
         if(lowBin[k]!=bin) {
            bin = lowBin[k];
           /* printf("%d.= %d ",k,bin);*/
         }
     /*printf("\n");*/
  lowWt = CreateLoWt(kmax,cf,lowBin);
/*   for (k=1; k<=kmax; k++)
         {
            printf("%5.2f",lowWt[k]);
         }
  getch();*/
     
   s = CreateVector(frameSize);
   p = CreateVector(numComps);
   x = CreateVector(N);
   bins = CreateVector(pOrder);

  GenHamWindow();
  for(k=1;k<=nParms;k++)
     for(j=1;j<=pOrder;j++)
      COSIN[k][j]=cos((double)k*pi_factor*((double)j-0.5));
}





void MFconvert(short *sp)
{
   int k,bin,i,j,thisFrame;
   int klo,khi;             /* lopass cut-off to hipass cut-off */
   float te=0.;            /* total energy */
   float ek;                /* energy of k'th fft channel */
   float t1,t2;
    
 for (thisFrame=0;thisFrame<totalFrames; thisFrame++)
  {

       /* GetFrame(src,sampIdx,sampIdx+frameSize-1,s);
       if (withE && ! wantMFCC0)
        {
         te = 0.0;
         for (i=1; i<=frameSize; i++)
            te += (s[i]*s[i]);
         te = (te<MINLARG) ? LZERO : log(te);
       }
        */
       
      for(j=1;j<=frameSize;j++)
         s[j]=(float)sp[j+thisFrame*Frame_Move-1];


      /* if (preEmp>0.0)*/
      PreEmphasise(s,(float)preEmp);

      /* if (hamSet)*/
      Ham(s);



      

      for (k=1; k<=frameSize; k++) x[k] = s[k];
      for (k=frameSize+1; k<=N; k++) x[k] = 0.0;

      Realft(x);

      ZeroVector(bins,pOrder);


      klo = 2; khi = kmax;

     /* if (lopass>=0.0)
        {
          klo = (lopass * src->sampPeriod * 1.0e-7 * kmax) + 0.5;
          if (klo<2) klo = 2;
        }
       if (hipass>=0.0)
        {
          khi = (hipass * src->sampPeriod * 1.0e-7 * kmax) + 0.5;
          if (khi>kmax) khi = kmax;
        }
     */

     /* if (trace ==3)
         printf("FFT passband %d to %d out of 1 to %d\n",klo,khi,kmax);
     */
  /*
     printf("FFT passband %d to %d out of 1 to %d\n",klo,khi,kmax);
  */
     for (k = klo; k <= khi; k++)
     {
         t1 = x[2*k-1]; t2 = x[2*k];
       /* if (usePower)
            ek = t1*t1 + t2*t2;
         else */
            ek = (float)sqrt((double)(t1*t1 + t2*t2));
         bin = lowBin[k];
         t1 = lowWt[k]*ek;
         if (bin>0) bins[bin] += t1;
         if (bin<pOrder) bins[bin+1] += ek - t1;
      }

      if (baseKind != MELSPEC)
         for (bin=1; bin<=pOrder; bin++)
         {
            t1 = bins[bin];
            if (t1<MELFLOOR) t1 = MELFLOOR;
            bins[bin] = log((double)t1);
         }

    if (baseKind == MFCC)
      { 
         for (i=1; i<=nParms; i++)
         {
            p[i] = 0.0; /*t1 = (float)i * pi_factor;*/
            for (j=1; j<=pOrder; j++)
                p[i] += bins[j] * COSIN[i][j];
              /* p[i] += bins[j] * cos((double)(t1*(j-0.5)));*/
            p[i] *= mfnorm;
         }
         /*if (cepLift > 0)
            WeightCepstrum(p,1,nParms,cepLift);*/
        
         if (withE && wantMFCC0)
         {
            te = 0.0;
            for (j=1; j<=pOrder; j++)
               te += bins[j];
            te *= (mfnorm * escale);
         }
        
      }
     else
         for (i=1; i<=nParms; i++)
             p[i] = bins[i];
      i = nParms;
      if (withE) {
      
        p[++i] = te;
      }
   /*   printf("MFCC Frame %d\n",thisFrame);
      
      for(j=1,k=0;j<=nParms;j++)
         {
           printf("%4d. %10e  ",j,p[j]);
           if(++k==3)
            {
             printf("\n"); k=0;   
            }
                
         }
      printf("\n");   
      getch();
     */   
       for(j=1;j<=nParms;j++)
           c[thisFrame][j]=p[j];
       c[thisFrame][nParms+1]=p[nParms+1];  
       
    
   }
  
}



void Delta_Delta_Cepstrum(void)
{
  int Frame_Num; 
  int    i, Ro;
  float  Temp;

   Frame_Num = 0;
  
  while (Frame_Num<totalFrames)
  {
     if (Frame_Num==0)
     {
        for (i=1;i<=nParms+1;i++)       
         Delta_Delta_Cep[Frame_Num][i] = Delta_Cep[Frame_Num+1][i]-Delta_Cep[Frame_Num][i];            
     }
     else if (Frame_Num==totalFrames-1)
     {
           for (i=1;i<=nParms+1;i++)
                Delta_Delta_Cep[Frame_Num][i] =Delta_Cep[Frame_Num][i]-Delta_Cep[Frame_Num-1][i];
     }
    else
    {
      Temp =(float) 0.0;
      for (Ro=1;Ro<=1;Ro++)
        Temp += Ro*Ro;
      Temp = Temp*2;
      for (i=1;i<=nParms+1;i++)
      {
        Delta_Delta_Cep[Frame_Num][i] = (float) 0.0;
        for (Ro=1;Ro<=1;Ro++)
            Delta_Delta_Cep[Frame_Num][i] += Ro*(Delta_Cep[Frame_Num+Ro][i]-Delta_Cep[Frame_Num-Ro][i]);
        Delta_Delta_Cep[Frame_Num][i] =Delta_Delta_Cep[Frame_Num][i]/Temp;         
      }
    }
    
    for (i=1;i<=nParms+1;i++)
    {
      Cep_Data[Frame_Num][i-1] = c[Frame_Num][i];
      Cep_Data[Frame_Num][i+12] = Delta_Cep[Frame_Num][i];
      Cep_Data[Frame_Num][i+25] = Delta_Delta_Cep[Frame_Num][i];
    }
    
    
    
    Frame_Num++;
  
  
        
  }    /* End of while */
   



}// Delta_Delta_Cep

void Delta_Cepstrum(void)
{
  int Frame_Num; 
  int     i, Ro;
  float   Temp;

  Frame_Num = 0;
  
  while (Frame_Num<totalFrames)
  {
    /* printf("Delta_Frame  %d\n",Frame_Num);*/
	 if (Frame_Num==0)
     {
        for (i=1;i<=nParms+1;i++)       
             Delta_Cep[Frame_Num][i] = c[Frame_Num+1][i]-c[Frame_Num][i];                  
     }
    else if(Frame_Num==1 ||Frame_Num==totalFrames-2)  
     {
      
      Temp =(float) 0.0;
      for (Ro=1;Ro<=1;Ro++)
         Temp += Ro*Ro;
      Temp = Temp*2;
      for (i=1;i<=nParms+1;i++)
      {
         Delta_Cep[Frame_Num][i] = (float) 0.0;
        for (Ro=1;Ro<=1;Ro++)
             Delta_Cep[Frame_Num][i] += Ro*(c[Frame_Num+Ro][i]-c[Frame_Num-Ro][i]);
         Delta_Cep[Frame_Num][i] = Delta_Cep[Frame_Num][i]/Temp;                         
      }//for
     }
     else if(Frame_Num==2 ||Frame_Num==totalFrames-3)  
     {
      
      Temp =(float) 0.0;
      for (Ro=1;Ro<=2;Ro++)
         Temp += Ro*Ro;
      Temp = Temp*2;
      for (i=1;i<=nParms+1;i++)
      {
         Delta_Cep[Frame_Num][i] = (float) 0.0;
        for (Ro=1;Ro<=2;Ro++)
             Delta_Cep[Frame_Num][i] += Ro*(c[Frame_Num+Ro][i]-c[Frame_Num-Ro][i]);
        Delta_Cep[Frame_Num][i] = Delta_Cep[Frame_Num][i]/Temp;                         
      }//for

     }
     else if (Frame_Num==totalFrames-1)
     {
           for (i=1;i<=nParms+1;i++)
              Delta_Cep[Frame_Num][i] = c[Frame_Num][i]-c[Frame_Num-1][i];
     }
    else
    {
      Temp =(float) 0.0;
      for (Ro=1;Ro<=Delta_N;Ro++)
        Temp += Ro*Ro;
      Temp = Temp*2;
      for (i=1;i<=nParms+1;i++)
      {
         Delta_Cep[Frame_Num][i] = (float) 0.0;
        for (Ro=1;Ro<=Delta_N;Ro++)
             Delta_Cep[Frame_Num][i] += Ro*(c[Frame_Num+Ro][i]-c[Frame_Num-Ro][i]);
         Delta_Cep[Frame_Num][i] =  Delta_Cep[Frame_Num][i]/Temp;       
      
      }
    }


    ////////////////////////////////////////// 
	/*
     if (Frame_Num<Delta_N)
     {
        for (i=0;i<=nParms;i++)       
          Delta_Cep[Frame_Num][i] = c[Frame_Num+1][i]-c[Frame_Num][i];

      
     
       
    }
    else if (Frame_Num>=totalFrames-Delta_N)
    {
           for (i=0;i<=nParms;i++)
             Delta_Cep[Frame_Num][i] = c[Frame_Num][i]-c[Frame_Num-1][i];
    }
    else
    {
      Temp =(float) 0.0;
      for (Ro=1;Ro<=Delta_N;Ro++)
        Temp += Ro*Ro;
      Temp = Temp*2;
      for (i=1;i<=nParms+1;i++)
      {
        Delta_Cep[Frame_Num][i] = (float) 0.0;
        for (Ro=1;Ro<=Delta_N;Ro++)
            Delta_Cep[Frame_Num][i] += Ro*(c[Frame_Num+Ro][i]-c[Frame_Num-Ro][i]);
        Delta_Cep[Frame_Num][i] = Delta_Cep[Frame_Num][i]/Temp;      
      
      }
    }
    */
	/////////////////////////////////////////////////////////////
 
    Frame_Num++;
  
   /*
      printf("\n");   
      getch();
     */
        
  }    /* End of while */
}    /* End of Delta_Cepstrum */












/* EXPORT->ZeroVector: Zero the elements of v */
void ZeroVector(float *v, int n)
{   int i;
     /*n=pOrder;*/
     for (i=1;i<=n;i++)
     v[i]=0.0;
}









/* EXPORT-> FFT: apply fft/invfft to complex s */
void FFT(float *s, int invert)
{
   int ii,jj,n,nn,mmax,m,j,istep,i;
   double wtemp,wr,wpr,wpi,wi,theta;
   double tempr,tempi,x;

   /*n=VectorSize(s);*/
   n=N;
   nn=n / 2; j = 1;
   for (ii=1;ii<=nn;ii++) {
      i = 2 * ii - 1;
      if (j>i) {
         tempr = s[j]; tempi = s[j + 1];
         s[j] = s[i];  s[j + 1] = s[i + 1];
         s[i] = tempr; s[i + 1] = tempi;
      }
      m = n / 2;
      while (m >= 2  && j > m) {
         j -= m; m /= 2;
      }
      j += m;
   };
   mmax = 2;
   while (n > mmax) {
      istep = 2 * mmax; theta = 6.28318530717959 / mmax;
      if (invert) theta = -theta;
      x = sin((double)(0.5 * theta));
      wpr = -2.0 * x * x;
      wpi = sin((double)theta); wr = 1.0; wi = 0.0;
      for (ii=1; ii<=mmax/2; ii++) {
         m = 2 * ii - 1;
         for (jj = 0; jj<=(n - m) / istep;jj++) {
            i = m + jj * istep;
            j = i + mmax;
            tempr = wr * s[j] - wi * s[j + 1];
            tempi = wr * s[j + 1] + wi * s[j];
            s[j] = s[i] - tempr;
            s[j + 1] = s[i + 1] - tempi;
            s[i] = s[i] + tempr;
            s[i + 1] = s[i + 1] + tempi;
         }
         wtemp = wr;
         wr = wr * wpr - wi * wpi + wr;
         wi = wi * wpr + wtemp * wpi + wi;
      }
      mmax = istep;
   }
   if (invert)
      for (i = 1;i<=n;i++) 
         s[i] = s[i] / nn;

}

/* EXPORT-> Realft: apply fft to real s */
void Realft (float *s)
{
   double wr, wi, wpr, wpi, wtemp, theta, x;
   int n,i, i1, i2, i3, i4;
   double c1, c2, h1r, h1i, h2r, h2i, wrs, wis;

   /*n=VectorSize(s) / 2;*/
   n= N / 2;
   theta = 6.28318530717959 / (2.0 * n);
   c1 = 0.5; c2 = -0.5;
   FFT(s, 0);
   x = sin((double)(0.5 * theta));
   wpr = -2.0 * x * x;
   wpi = sin((double)theta); wr = 1.0 + wpr; wi = wpi;
   for (i=2; i<n/2; i++) {
      i1 = i + i - 1;      i2 = i1 + 1;
      i3 = n + n + 3 - i2; i4 = i3 + 1;
      wrs = wr; wis = wi;
      h1r = c1 * (s[i1] + s[i3]);
      h1i = c1 * (s[i2] - s[i4]);
      h2r = -c2 * (s[i2] + s[i4]);
      h2i = c2 * (s[i1] - s[i3]);
      s[i1] = h1r + wrs * h2r - wis * h2i;
      s[i2] = h1i + wrs * h2i + wis * h2r;
      s[i3] = h1r - wrs * h2r + wis * h2i;
      s[i4] = -h1i + wrs * h2i + wis * h2r;
      wtemp = wr;
      wr = wr * wpr - wi * wpi + wr;
      wi = wi * wpr + wtemp * wpi + wi;
   }
   h1r = s[1];
   s[1] = h1r + s[2];
   s[2] = 0.0;
}


void GenHamWindow(void){
      int i;
      float a;
      a =(float)TPI / (frameSize - 1);
      for (i=0;i<frameSize;i++)
      hamWin[i] = 0.54 - 0.46 *(float) cos((double)(a*i));
      hamWinSize = frameSize;}

/* EXPORT->Ham: Apply Hamming Window to Speech frame s */
void Ham (float *s){   int i;
   /* 
   frameSize=VectorSize(s);
   if (hamWinSize != frameSize)      GenHamWindow(frameSize);   */

   /*GenHamWindow();*/
     for (i=0;i<frameSize;i++)      s[i+1] *= hamWin[i];
}
/* EXPORT->PreEmphasise: pre-emphasis signal in s */
void PreEmphasise (float *s, float k)
{   int i;   
    float preE;   
	preE = k;   
   for (i=frameSize;i>=2;i--)      
	  s[i] -= s[i-1]*preE;   
   s[1] *= 1.0-preE;
}

float *CreateVector(int size)
{
   float *v;
   int *i;

   v = (float *)malloc((unsigned)(size+1)*sizeof(float));
   if (v==NULL)
       printf("CreateVector: Cannot create vector with %d elements",size);
   i = (int *) v; *i = size;
   return v;
}

/* SetFFTConsts: set appropriate FFT size and fres */

void SetFFTConsts()
{
   int n;
   n=2;
   while (frameSize>n && n<=2048) n *= 2;
   if (frameSize>n)
      printf("SetFFTConsts: Input frame size is too large for MF analysis\n");
   N = n;

   /*fres = 1.0E7/(src->sampPeriod * n * 700.0);*/
   fres=1.0E7/((float)samplePeriod * (float)n * 700.0);
 }
/* Mel: return mel-frequency corresponding to given FFT index */
float Mel(int k)
{
   return (float)(1127 * log((double)(1 + (k-1)*fres)));
}

/* CreateCentreF: return a vector 1..pOrder+1 of centre freqs */
float *CreateCentreF()
{
   float *cf;
   float ms;
   int m,M;

   M = pOrder+1;
   cf= CreateVector(M);
   ms = Mel(N/2+1);
   for (m=1;m<=M;m++)
      cf[m] = ((float)m/(float)M)*ms;
  return cf;
}

int *CreateLoBin(int max, float *cf)
{
   int *l;
   int k,bin;
   float melk;

   if ((l = (int *)malloc(max*sizeof(int)))==NULL)
      printf("CreateLoBin: Cannot create lowBin array");

   --l;  /* index is 1 .. max */
   for (k=1,bin=1; k<=max; k++){
      melk = Mel(k);
      while (cf[bin] < melk) ++bin;
      l[k] = bin-1;
   }
  return l;
}
/* CreateLoWt: create vector of lower bin weights */
float *CreateLoWt(int max, float *cf, int *loBin)
{
   float *w;
   int k,b;

   w=CreateVector(max);
   for (k=1; k<=max; k++) {
      b = loBin[k];
      if (b>0)
         w[k] = (cf[b+1]-Mel(k))/(cf[b+1]-cf[b]);
      else
         w[k] = (cf[1]-Mel(k))/(cf[1]);
   }
   return w;
}