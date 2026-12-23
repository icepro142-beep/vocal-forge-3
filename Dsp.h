#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

// ---- форманты по ЛПК: F[0..2], fs ~ 16 кГц ----
inline bool lpcFormants(const std::vector<float>& s,float fs,float* F){
  const int n=(int)s.size(); if(n<200) return false; const int P=14;
  std::vector<double> x((size_t)n);
  for(int i=0;i<n;++i){ double v=s[(size_t)i]-(i?0.97*s[(size_t)i-1]:0.0); x[(size_t)i]=v*(0.54-0.46*std::cos(6.283185307*i/(n-1))); }
  double r[P+1]; for(int k=0;k<=P;++k){ double a=0; for(int i=k;i<n;++i) a+=x[(size_t)i]*x[(size_t)(i-k)]; r[k]=a; }
  if(r[0]<1e-12) return false; r[0]*=1.0005;
  double a[P+1]; for(int i=0;i<=P;++i) a[i]=0; a[0]=1; double e=r[0];
  for(int i=1;i<=P;++i){ double acc=r[i]; for(int j=1;j<i;++j) acc+=a[j]*r[i-j]; double k=-acc/e; double t[P+1]; for(int j=1;j<i;++j) t[j]=a[j]+k*a[i-j]; for(int j=1;j<i;++j) a[j]=t[j]; a[i]=k; e*=(1-k*k); if(e<=0) return false; }
  const int M=360; std::vector<double> env((size_t)M); const double fmin=150,fmax=5200;
  for(int m=0;m<M;++m){ double f=fmin+(fmax-fmin)*m/(M-1),w=6.283185307*f/fs,re=1,im=0; for(int j=1;j<=P;++j){ re+=a[j]*std::cos(w*j); im-=a[j]*std::sin(w*j); } env[(size_t)m]=1.0/std::sqrt(re*re+im*im+1e-18); }
  double f1=-1,f2=-1,f3=-1;
  for(int m=1;m<M-1;++m){ if(!(env[(size_t)m]>env[(size_t)m-1]&&env[(size_t)m]>=env[(size_t)m+1])) continue; double f=fmin+(fmax-fmin)*m/(M-1);
    if(f1<0){ if(f>=200&&f<=1100) f1=f; } else if(f2<0){ if(f>=f1+350&&f<=3200) f2=f; } else if(f3<0){ if(f>=f2+450&&f<=4300){ f3=f; break; } } }
  if(f3<0) return false; F[0]=(float)f1; F[1]=(float)f2; F[2]=(float)f3; return true;
}

// ---- центроид огибающей ЛПК (250-4000 Гц): устойчивый признак длины голосового тракта ----
inline bool lpcCentroid(const std::vector<float>& s,float fs,int P,float& cent){
  const int n=(int)s.size(); if(n<200||P>24) return false; std::vector<double> x((size_t)n);
  for(int i=0;i<n;++i){ double v=s[(size_t)i]-(i?0.97*s[(size_t)i-1]:0.0); x[(size_t)i]=v*(0.54-0.46*std::cos(6.283185307*i/(n-1))); }
  double r[25]; for(int k=0;k<=P;++k){ double a=0; for(int i=k;i<n;++i) a+=x[(size_t)i]*x[(size_t)(i-k)]; r[k]=a; }
  if(r[0]<1e-12) return false; r[0]*=1.0005; double a[25]; for(int i=0;i<=P;++i) a[i]=0; a[0]=1; double e=r[0];
  for(int i=1;i<=P;++i){ double acc=r[i]; for(int j=1;j<i;++j) acc+=a[j]*r[i-j]; double k=-acc/e; double t[25]; for(int j=1;j<i;++j) t[j]=a[j]+k*a[i-j]; for(int j=1;j<i;++j) a[j]=t[j]; a[i]=k; e*=(1-k*k); if(e<=0) return false; }
  double db[150],fr[150],mx=-1e9; for(int m=0;m<150;++m){ double f=250+(4000.0-250.0)*m/149.0,w=6.283185307*f/fs,re=1,im=0; for(int j=1;j<=P;++j){ re+=a[j]*std::cos(w*j); im-=a[j]*std::sin(w*j); } db[m]=-10.0*std::log10(re*re+im*im+1e-18); fr[m]=f; mx=std::max(mx,db[m]); }
  double sw=0,sp=0; for(int m=0;m<150;++m){ double w=std::max(0.0,db[m]-(mx-28.0)); sw+=fr[m]*w; sp+=w; }
  if(sp<=0) return false; cent=(float)(sw/sp); return true; }

// ---- форманты по гармоникам (устойчивы на высоких f0): mag — амплитудный спектр кадра 2048 ----
inline bool harmFormants(const float* mag,double sr,float f0,float* F){
  if(f0<80.f||f0>480.f) return false; const double df=sr/2048.0; int H=std::min(40,(int)(4300.0/f0)); if(H<7) return false;
  std::vector<double> a((size_t)H+2,-200.0);
  for(int k=1;k<=H;++k){ int lo=(int)std::floor((k*f0-.33*f0)/df),hi=(int)std::ceil((k*f0+.33*f0)/df); lo=std::max(lo,1); hi=std::min(hi,1023); double m=0; for(int b=lo;b<=hi;++b) m=std::max(m,(double)mag[b]); a[(size_t)k]=20.0*std::log10(m+1e-9); }
  std::vector<double> pk;
  for(int k=1;k<=H;++k){ double c=a[(size_t)k],l=k>1?a[(size_t)k-1]:c-3,r=k<H?a[(size_t)k+1]:c-3; if(c>=l&&c>r&&(c-std::min(l,r))>1.0){ double den=l-2*c+r,off=std::abs(den)>1e-9?.5*(l-r)/den:0.0; pk.push_back((k+std::max(-.5,std::min(.5,off)))*f0); } }
  double f1=-1,f2=-1,f3=-1; for(double f: pk){ if(f1<0){ if(f>=200&&f<=1100) f1=f; } else if(f2<0){ if(f>=f1+350&&f<=3200) f2=f; } else if(f3<0){ if(f>=f2+450&&f<=4300){ f3=f; break; } } }
  if(f3<0) return false; F[0]=(float)f1; F[1]=(float)f2; F[2]=(float)f3; return true; }

// ---- Спектральный вырез бита под вокал (STFT, 32 полосы) ----
struct Carve{
  static constexpr int N=2048,H=512,NB=32;
  juce::dsp::FFT fft{11};
  std::array<float,N> win{}; std::array<float,N> inR[3]; std::array<float,2*N> buf{}; std::array<float,N> acc[2]; std::array<float,8192> q[2];
  int ip=0,cnt=0,qr=0,qw=0; double sr=48000;
  std::array<float,NB> env{},cutDb{},sm{}; std::array<float,N/2+1> gain{};
  float amt=.6f,mx=9,lo=120,hi=9000,sens=-48,atkMs=12,relMs=140,sharp=.5f;
  void prepare(double s){ sr=s; for(int i=0;i<N;++i) win[(size_t)i]=.5f-.5f*std::cos(6.2831853f*i/N);
    for(auto& a: inR) a.fill(0.f); for(auto& a: acc) a.fill(0.f); for(auto& a: q) a.fill(0.f); env.fill(0.f); cutDb.fill(0.f); gain.fill(1.f); ip=cnt=qr=0; qw=H; }
  static float fc(int b){ return 40.f*std::pow(18000.f/40.f,(b+.5f)/NB); }
  void push(float l,float r,float s,float& ol,float& orr){
    inR[0][(size_t)ip]=l; inR[1][(size_t)ip]=r; inR[2][(size_t)ip]=s; ip=(ip+1)%N; if(++cnt>=H){ cnt=0; frame(); }
    ol=q[0][(size_t)(qr&8191)]; orr=q[1][(size_t)(qr&8191)]; ++qr; }
  void frame(){
    // анализ вокала (сайдчейн)
    for(int i=0;i<N;++i){ buf[(size_t)i]=inR[2][(size_t)((ip+i)%N)]*win[(size_t)i]; buf[(size_t)(N+i)]=0.f; }
    fft.performRealOnlyForwardTransform(buf.data(),false);
    std::array<float,NB> pw{},ct{};
    for(int k=1;k<=N/2;++k){ float f=(float)(k*sr/N); int b=(int)std::floor(NB*std::log(std::max(f,40.f)/40.f)/std::log(450.f)); b=std::max(0,std::min(NB-1,b));
      float re=buf[(size_t)(2*k)],im=buf[(size_t)(2*k+1)],m=std::sqrt(re*re+im*im)/(N/4.f); pw[(size_t)b]+=m*m; ct[(size_t)b]+=1.f; }
    const float ca=std::exp(-(float)H/(float)(sr*.001*atkMs)),cr=std::exp(-(float)H/(float)(sr*.001*relMs));
    for(int b=0;b<NB;++b){ float lvl=10.f*std::log10(pw[(size_t)b]/std::max(ct[(size_t)b],1.f)+1e-12f); float act=std::max(0.f,std::min(1.f,(lvl-sens)/24.f));
      float c=act>env[(size_t)b]?ca:cr; env[(size_t)b]=env[(size_t)b]*c+act*(1.f-c); }
    float w=(1.f-sharp)*.8f;
    for(int b=0;b<NB;++b){ float a=env[(size_t)b],l=env[(size_t)std::max(0,b-1)],r=env[(size_t)std::min(NB-1,b+1)]; sm[(size_t)b]=a*(1.f-w)+.5f*(l+r)*w; }
    for(int b=0;b<NB;++b){ float f=fc(b),rw=1.f; if(f<lo) rw=std::max(0.f,1.f-std::log2(lo/f)*1.5f); else if(f>hi) rw=std::max(0.f,1.f-std::log2(f/hi)*1.5f);
      cutDb[(size_t)b]=amt*mx*sm[(size_t)b]*rw; }
    for(int k=0;k<=N/2;++k){ float f=std::max(40.f,(float)(k*sr/N)); float pos=NB*std::log(f/40.f)/std::log(450.f)-.5f; int i0=(int)std::floor(pos); float t=pos-i0;
      int a=std::max(0,std::min(NB-1,i0)),bb=std::max(0,std::min(NB-1,i0+1)); float cut=cutDb[(size_t)a]*(1.f-t)+cutDb[(size_t)bb]*t; gain[(size_t)k]=std::pow(10.f,-cut/20.f); }
    for(int c=0;c<2;++c){
      for(int i=0;i<N;++i){ buf[(size_t)i]=inR[c][(size_t)((ip+i)%N)]*win[(size_t)i]; buf[(size_t)(N+i)]=0.f; }
      fft.performRealOnlyForwardTransform(buf.data(),false);
      for(int k=0;k<N;++k){ int kk=k<=N/2?k:N-k; buf[(size_t)(2*k)]*=gain[(size_t)kk]; buf[(size_t)(2*k+1)]*=gain[(size_t)kk]; }
      fft.performRealOnlyInverseTransform(buf.data());
      for(int i=0;i<N;++i) acc[c][(size_t)i]+=buf[(size_t)i]*win[(size_t)i]*(1.f/1.5f);
      for(int i=0;i<H;++i) q[c][(size_t)((qw+i)&8191)]=acc[c][(size_t)i];
      std::copy(acc[c].begin()+H,acc[c].end(),acc[c].begin()); std::fill(acc[c].end()-H,acc[c].end(),0.f); }
    qw+=H; }
};

// ---- Выравнивание дубля по лиду (по времени) ----
struct Aligner{
  double sr=48000; int dec=3; std::vector<float> cl,cd; long long tl0=0; bool haveStart=false; float lpL=0,lpD=0; int maxIdx=0;
  std::vector<float> curve; float meanAbs=0;
  void prepare(double s){ sr=s; dec=std::max(1,(int)std::lround(s/16000.0)); }
  void startCapture(){ cl.assign((size_t)(180.0*sr/dec),0.f); cd=cl; haveStart=false; curve.clear(); maxIdx=0; meanAbs=0; }
  void capture(long long tl,int n,const float* d,const float* ld){
    if(cl.empty()) return; if(!haveStart){ tl0=tl; haveStart=true; }
    for(int i=0;i<n;++i){ lpD+=(d[i]-lpD)*.35f; lpL+=(ld[i]-lpL)*.35f; long long t=tl+i; if(t%dec==0){ long long idx=(t-tl0)/dec; if(idx>=0&&idx<(long long)cl.size()){ cl[(size_t)idx]=lpL; cd[(size_t)idx]=lpD; maxIdx=std::max(maxIdx,(int)idx); } } } }
  static std::vector<float> envelope(const std::vector<float>& x,int len,int hop){
    std::vector<float> e; for(int k=0;(k+2)*hop<=len;++k){ double s=0; for(int i=0;i<2*hop;++i){ double v=x[(size_t)(k*hop+i)]; s+=v*v; } e.push_back((float)std::log(1.0+60.0*std::sqrt(s/(2.0*hop)))); }
    double m=0; for(float v: e) m+=v; m/=std::max<size_t>(1,e.size()); double sd=0; for(float& v: e){ v-=(float)m; sd+=v*v; } sd=std::sqrt(sd/std::max<size_t>(1,e.size()))+1e-6; for(float& v: e) v/=(float)sd; return e; }
  bool analyze(float maxLagMs){
    const double fs=sr/dec; const int hop=(int)(fs*.005); if(maxIdx<(int)(fs*3)) return false;
    auto L=envelope(cl,maxIdx,hop),D=envelope(cd,maxIdx,hop); const int n=(int)std::min(L.size(),D.size()); const int ML=(int)std::lround(maxLagMs/5.f),W=100,step=20;
    const int F=std::max(1,n/step); std::vector<std::vector<float>> sc((size_t)F,std::vector<float>((size_t)(2*ML+1),0.f));
    for(int f=0;f<F;++f){ int c=f*step+step/2; for(int l=0;l<=2*ML;++l){ int lg=l-ML; double s=0; int cnt=0; for(int k=c-W;k<=c+W;++k){ int j=k+lg; if(k<0||k>=n||j<0||j>=n) continue; s+=(double)L[(size_t)k]*D[(size_t)j]; ++cnt; } sc[(size_t)f][(size_t)l]=cnt>W?(float)(s/cnt):0.f; } }
    std::vector<std::vector<float>> cost((size_t)F,std::vector<float>((size_t)(2*ML+1),0.f)); std::vector<std::vector<int>> from((size_t)F,std::vector<int>((size_t)(2*ML+1),0));
    for(int l=0;l<=2*ML;++l) cost[0][(size_t)l]=-sc[0][(size_t)l];
    for(int f=1;f<F;++f) for(int l=0;l<=2*ML;++l){ float best=1e9f; int bi=l; for(int m=0;m<=2*ML;++m){ float v=cost[(size_t)f-1][(size_t)m]+.03f*std::abs(l-m); if(v<best){ best=v; bi=m; } } cost[(size_t)f][(size_t)l]=best-sc[(size_t)f][(size_t)l]; from[(size_t)f][(size_t)l]=bi; }
    int bl=0; float bv=1e9f; for(int l=0;l<=2*ML;++l) if(cost[(size_t)F-1][(size_t)l]<bv){ bv=cost[(size_t)F-1][(size_t)l]; bl=l; }
    curve.assign((size_t)F,0.f); for(int f=F-1;f>=0;--f){ curve[(size_t)f]=(bl-ML)*5.f; bl=from[(size_t)f][(size_t)bl]; }
    // сглаживание
    for(int it=0;it<2;++it) for(int f=1;f+1<F;++f) curve[(size_t)f]=.25f*curve[(size_t)f-1]+.5f*curve[(size_t)f]+.25f*curve[(size_t)f+1];
    meanAbs=0; for(float v: curve) meanAbs+=std::abs(v); meanAbs/=(float)F; return true; }
  // лаг двойника относительно лида, мс (+ = дубль позже), t — секунды от начала записи
  float lagMsAt(double t) const{ if(curve.empty()||t<0) return 0.f; double p=t/.1-.5; int i0=(int)std::floor(p); double f=p-i0; int n=(int)curve.size(); if(i0>=n) return 0.f;
    float a=curve[(size_t)std::max(0,std::min(n-1,i0))],b=curve[(size_t)std::max(0,std::min(n-1,i0+1))]; return (float)(a*(1-f)+b*f); }
};
