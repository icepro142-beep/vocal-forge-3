#pragma once
// MUSIC Vocal Forge: автотюн, реверберация (FDN), мастеринг, онлайн-выравнивание, связь каналов.
// Сдвиг высоты: Signalsmith Stretch (MIT), см. third_party/signalsmith.
#include <vector>
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <cstring>
#include "third_party/signalsmith/signalsmith-stretch.h"

namespace vf{
constexpr double kPi=3.14159265358979323846;
inline float db2lin(float d){ return std::pow(10.f,d*.05f); }
inline float lin2db(float l){ return 20.f*std::log10(std::max(l,1e-9f)); }
inline int pc(int n){ return ((n%12)+12)%12; }

// ---------- биквад (RBJ) ----------
struct Biquad{
  float b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
  float proc(float x){ float y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return y; }
  void reset(){ z1=z2=0; }
  void set(double B0,double B1,double B2,double A0,double A1,double A2){ b0=(float)(B0/A0); b1=(float)(B1/A0); b2=(float)(B2/A0); a1=(float)(A1/A0); a2=(float)(A2/A0); }
  static Biquad hp(double fs,double f,double q=.7071){ Biquad b; double w=2*kPi*f/fs,c=std::cos(w),a=std::sin(w)/(2*q); b.set((1+c)/2,-(1+c),(1+c)/2,1+a,-2*c,1-a); return b; }
  static Biquad lowShelf(double fs,double f,double g,double q=.7071){ Biquad b; double A=std::pow(10,g/40),w=2*kPi*f/fs,c=std::cos(w),s=std::sin(w),al=s/(2*q),sq=2*std::sqrt(A)*al;
    b.set(A*((A+1)-(A-1)*c+sq),2*A*((A-1)-(A+1)*c),A*((A+1)-(A-1)*c-sq),(A+1)+(A-1)*c+sq,-2*((A-1)+(A+1)*c),(A+1)+(A-1)*c-sq); return b; }
  static Biquad highShelf(double fs,double f,double g,double q=.7071){ Biquad b; double A=std::pow(10,g/40),w=2*kPi*f/fs,c=std::cos(w),s=std::sin(w),al=s/(2*q),sq=2*std::sqrt(A)*al;
    b.set(A*((A+1)+(A-1)*c+sq),-2*A*((A-1)+(A+1)*c),A*((A+1)+(A-1)*c-sq),(A+1)-(A-1)*c+sq,2*((A-1)-(A+1)*c),(A+1)-(A-1)*c-sq); return b; }
  static Biquad peak(double fs,double f,double q,double g){ Biquad b; double A=std::pow(10,g/40),w=2*kPi*f/fs,c=std::cos(w),al=std::sin(w)/(2*q);
    b.set(1+al*A,-2*c,1-al*A,1+al/A,-2*c,1-al/A); return b; }
};

// ---------- детектор высоты (YIN) ----------
struct PitchTracker{
  static constexpr int W=512;
  int dec=4,hop=20,wp=0,accN=0,since=0; double fs=12000; float acc=0,f0=0,conf=0,rms=0; bool voiced=false; float buf[2048]{};
  void prepare(double sr){ dec=std::max(1,(int)std::lround(sr/12000.0)); fs=sr/dec; std::fill(std::begin(buf),std::end(buf),0.f); wp=0; acc=0; accN=0; since=0; f0=0; voiced=false; }
  bool push(float x){ acc+=x; if(++accN<dec) return false; buf[wp&2047]=acc/(float)dec; ++wp; acc=0; accN=0; if(++since>=hop){ since=0; detect(); return true; } return false; }
  void detect(){
    const int tmax=(int)(fs/70.0),tmin=std::max(2,(int)(fs/1000.0)),M=W-tmax; if(M<64||tmax>380){ voiced=false; f0=0; return; }
    float x[W]; double e=0; for(int i=0;i<W;++i){ x[i]=buf[(wp-W+i)&2047]; e+=x[i]*x[i]; } rms=(float)std::sqrt(e/W);
    if(rms<.003f){ voiced=false; f0=0; return; }
    float d[400],dn[400]; d[0]=0; dn[0]=1; for(int t=1;t<=tmax;++t){ float s=0; for(int j=0;j<M;++j){ float df=x[j]-x[j+t]; s+=df*df; } d[t]=s; }
    float run=0; for(int t=1;t<=tmax;++t){ run+=d[t]; dn[t]=d[t]*t/(run+1e-12f); }
    int tau=-1; for(int t=tmin;t<tmax;++t) if(dn[t]<.15f){ while(t+1<tmax&&dn[t+1]<dn[t]) ++t; tau=t; break; }
    if(tau<0){ float mn=1e9f; int bt=-1; for(int t=tmin;t<tmax;++t) if(dn[t]<mn){ mn=dn[t]; bt=t; } if(mn<.3f) tau=bt; }
    if(tau<1||tau>=tmax){ voiced=false; f0=0; return; }
    float a=dn[tau-1],b=dn[tau],c=dn[tau+1],den=a-2*b+c,off=std::abs(den)>1e-9f?.5f*(a-c)/den:0.f; float tt=(float)tau+std::max(-1.f,std::min(1.f,off));
    f0=(float)(fs/tt); conf=1.f-dn[tau]; voiced=true; }
};

// ---------- автотюн / питч-коррекция ----------
struct Tuner{
  PitchTracker pt; signalsmith::stretch::SignalsmithStretch<float> st; double sr=48000; int lat=0,maxB=512;
  int mask=0xFFF; float ref=440.f,amount=1.f,speedMs=20.f,vib=.5f,mix=1.f,ofs[12]{}; bool formant=true;
  float center=0,shift=0,tgt=-1000,detMidi=0,tgtMidi=0,hist[12]{}; bool haveCenter=false; int unv=0;
  std::vector<float> oL,oR,dryL,dryR; int dw=0;
  void prepare(double s,int mb){ sr=s; maxB=mb; pt.prepare(s); st.presetDefault(2,(float)s); st.reset(); lat=st.inputLatency()+st.outputLatency(); oL.assign((size_t)mb,0.f); oR=oL;
    dryL.assign((size_t)(lat+mb+8),0.f); dryR=dryL; dw=0; center=0; shift=0; tgt=-1000; haveCenter=false; unv=0; std::fill(std::begin(hist),std::end(hist),0.f); }
  bool allowed(int n) const{ return (mask>>pc(n))&1; }
  void update(){
    const float stepMs=1000.f*(float)(pt.hop*pt.dec)/(float)sr; float sStar=0; bool v=pt.voiced&&pt.conf>.5f;
    if(v){ unv=0; float m=69.f+12.f*std::log2(pt.f0/ref); detMidi=m; if(!haveCenter||std::abs(m-center)>1.5f){ center=m; haveCenter=true; } else center+=(m-center)*(1.f-std::exp(-stepMs/120.f));
      int r=(int)std::lround(center),best=-1000; float bd=1e9f; for(int k=r-7;k<=r+7;++k) if(allowed(k)&&std::abs(center-k)<bd){ bd=std::abs(center-k); best=k; }
      if(best<-500){ tgtMidi=center; sStar=0; }
      else { if(tgt>-500&&allowed((int)tgt)&&bd+.12f>=std::abs(center-tgt)) best=(int)tgt; tgt=(float)best; tgtMidi=tgt+ofs[pc(best)]*.01f;
        sStar=amount*((tgtMidi-center)-(1.f-vib)*(m-center)); }
      for(auto& h: hist) h*=.9995f; hist[pc((int)std::lround(center))]+=1.f;
    } else { ++unv; if(unv<20) sStar=shift; else sStar=0; }
    float coef=speedMs<1.f?1.f:1.f-std::exp(-stepMs/speedMs); shift+=(sStar-shift)*coef; shift=std::max(-12.f,std::min(12.f,shift)); }
  // обработка на месте; сухой сигнал задержан на задержку сдвигателя
  void process(float* L,float* R,int n){
    int i=0; while(i<n){ int c=std::min(n-i,128);
      for(int k=0;k<c;++k){ if(pt.push((L[i+k]+R[i+k])*.5f)) update(); dryL[(size_t)((dw+k)%(int)dryL.size())]=L[i+k]; dryR[(size_t)((dw+k)%(int)dryR.size())]=R[i+k]; }
      st.setTransposeSemitones(shift); st.setFormantFactor(1.f,formant); float* ip[2]={L+i,R+i}; float* op[2]={oL.data(),oR.data()}; st.process(ip,c,op,c);
      int sz=(int)dryL.size(); for(int k=0;k<c;++k){ int di=((dw+k-lat)%sz+sz)%sz; L[i+k]=dryL[(size_t)di]*(1.f-mix)+oL[(size_t)k]*mix; R[i+k]=dryR[(size_t)di]*(1.f-mix)+oR[(size_t)k]*mix; }
      dw=(dw+c)%sz; i+=c; } }
  static int detectKey(const float* h,bool& minor){ static const float M[12]={6.35f,2.23f,3.48f,2.33f,4.38f,4.09f,2.52f,5.19f,2.39f,3.66f,2.29f,2.88f},m[12]={6.33f,2.68f,3.52f,5.38f,2.60f,3.53f,2.54f,4.75f,3.98f,2.69f,3.34f,3.17f};
    float best=-9, tot=0; for(int i=0;i<12;++i) tot+=h[i]; if(tot<5) { minor=false; return -1; } int br=0; minor=false;
    for(int mi=0;mi<2;++mi) for(int r=0;r<12;++r){ double sx=0,sy=0,sxx=0,syy=0,sxy=0; for(int k=0;k<12;++k){ double x=h[pc(k+r)],y=mi?m[k]:M[k]; sx+=x; sy+=y; sxx+=x*x; syy+=y*y; sxy+=x*y; }
      double cr=(12*sxy-sx*sy)/(std::sqrt(std::max(1e-9,12*sxx-sx*sx))*std::sqrt(std::max(1e-9,12*syy-sy*sy))); if(cr>best){ best=(float)cr; br=r; minor=mi==1; } }
    return br; }
};
inline int scaleMask(int root,int type){ // 0 хроматика,1 мажор,2 минор,3 гарм.минор,4 пент.мажор,5 пент.минор,6 дорийский,7 миксолидийский,8 блюз
  static const int T[9]={0xFFF,0xAB5,0x5AD,0x9AD,0x295,0x4A9,0x6AD,0x6B5,0x4E9}; // биты: 0=тоника
  int t=T[std::max(0,std::min(8,type))]; int m=0; for(int i=0;i<12;++i) if((t>>i)&1) m|=1<<pc(i+root); return m; }

// ---------- FDN-реверберация (8 линий, Householder) ----------
struct Fdn{
  static constexpr int N=8; double sr=48000; std::array<std::vector<float>,N> ln; std::array<int,N> wp{}; std::array<float,N> lp{}; std::array<float,N> g{},base{};
  std::array<std::vector<float>,3> ap; std::array<int,3> apw{},apl{}; float size=.5f,decay=2.f,damp=.5f,ph=0; std::array<float,N> len{};
  void prepare(double s){ sr=s; static const float ms[N]={29.7f,37.1f,41.1f,43.7f,53.3f,59.9f,67.7f,71.9f}; for(int i=0;i<N;++i){ base[(size_t)i]=ms[i]; ln[(size_t)i].assign((size_t)(ms[i]*2.4f*s*.001f)+80,0.f); wp[(size_t)i]=0; lp[(size_t)i]=0; }
    static const int al[3]={142,107,379}; for(int i=0;i<3;++i){ apl[(size_t)i]=(int)(al[i]*s/44100.0)+1; ap[(size_t)i].assign((size_t)apl[(size_t)i],0.f); apw[(size_t)i]=0; } ph=0; setParams(.5f,2.f,.5f); }
  void setParams(float sz,float dec,float dmp){ size=sz; decay=std::max(.1f,dec)*1.19f; damp=dmp; float f=.5f+size*1.3f; for(int i=0;i<N;++i){ len[(size_t)i]=base[(size_t)i]*f*(float)sr*.001f; g[(size_t)i]=std::pow(10.f,-3.f*len[(size_t)i]/((float)sr*decay)); } }
  void process(const float* in,float* oL,float* oR,int n){
    const float dc=.15f+.8f*std::max(0.f,std::min(1.f,damp)); // коэффициент ФНЧ (больше — темнее)
    for(int s=0;s<n;++s){ float x=in[s]; for(int a=0;a<3;++a){ auto& b=ap[(size_t)a]; int& w=apw[(size_t)a]; float d=b[(size_t)w],y=-.6f*x+d; b[(size_t)w]=x+.6f*y; if(++w>=apl[(size_t)a]) w=0; x=y; }
      ph+=.00003f*(float)(48000.0/sr)*6.2831853f; float v[N],sum=0; for(int i=0;i<N;++i){ float mod=.6f*std::sin(ph*(1.f+i*.13f)+i)*(float)sr*.001f; float d=std::max(2.f,len[(size_t)i]+mod); auto& b=ln[(size_t)i]; int sz=(int)b.size(); float p=(float)wp[(size_t)i]-d; while(p<0) p+=(float)sz; int i0=(int)p; float fr=p-(float)i0; int i1=i0+1>=sz?0:i0+1; float r=b[(size_t)i0]*(1.f-fr)+b[(size_t)i1]*fr;
        lp[(size_t)i]+=(r-lp[(size_t)i])*(1.f-dc); v[i]=lp[(size_t)i]*g[(size_t)i]; sum+=v[i]; }
      float hh=sum*(2.f/N); float l=0,r=0; for(int i=0;i<N;++i){ float fb=v[i]-hh; auto& b=ln[(size_t)i]; b[(size_t)wp[(size_t)i]]=fb+x*.35f; if(++wp[(size_t)i]>=(int)b.size()) wp[(size_t)i]=0; if(i&1) r+=v[i]*((i&2)?-1.f:1.f); else l+=v[i]*((i&2)?-1.f:1.f); }
      oL[s]=l*.5f; oR[s]=r*.5f; } }
};

// ---------- громкость по BS.1770 (K-взвешивание) ----------
struct Loudness{
  Biquad sh[2],hpf[2]; double sr=48000; float sumSq=0; int cnt=0,blk=4800; std::vector<float> blocks; std::vector<float> gated; float mom=-70,st=-70,integ=-70;
  void prepare(double s){ sr=s; blk=(int)(s*.1); { double f0=1681.974450955533,G=3.999843853973347,Q=.7071752369554196,K=std::tan(kPi*f0/s),Vh=std::pow(10.0,G/20),Vb=std::pow(Vh,.4996667741545416),a0=1+K/Q+K*K;
      Biquad b; b.set(Vh+Vb*K/Q+K*K,2*(K*K-Vh),Vh-Vb*K/Q+K*K,a0,2*(K*K-1),1-K/Q+K*K); sh[0]=sh[1]=b; }
    { double f0=38.13547087602444,Q=.5003270373238773,K=std::tan(kPi*f0/s),a0=1+K/Q+K*K; Biquad b; b.set(1,-2,1,a0,2*(K*K-1),1-K/Q+K*K); hpf[0]=hpf[1]=b; }
    sumSq=0; cnt=0; blocks.clear(); gated.clear(); mom=st=integ=-70; }
  static float toLufs(double ms){ return (float)(-.691+10.0*std::log10(std::max(ms,1e-12))); }
  void push(float l,float r){ float a=hpf[0].proc(sh[0].proc(l)),b=hpf[1].proc(sh[1].proc(r)); sumSq+=a*a+b*b; if(++cnt>=blk){ blocks.push_back(sumSq/(float)blk); sumSq=0; cnt=0; if(blocks.size()>6000) blocks.erase(blocks.begin(),blocks.begin()+3000);
      auto meanLast=[&](int k){ double s=0; int n=std::min<int>(k,(int)blocks.size()); for(int i=0;i<n;++i) s+=blocks[blocks.size()-1-(size_t)i]; return s/std::max(1,n); };
      mom=toLufs(meanLast(4)); st=toLufs(meanLast(30)); if(blocks.size()>=4){ float m=mom; if(m>-70.f){ gated.push_back(m); } }
      if(!gated.empty()){ double s=0; int n=0; for(float m: gated) if(m>-70.f){ s+=std::pow(10.0,(m+.691)/10); ++n; } if(n){ double ab=toLufs(s/n)-10.f; double s2=0; int n2=0; for(float m: gated) if(m>ab){ s2+=std::pow(10.0,(m+.691)/10); ++n2; } if(n2) integ=toLufs(s2/n2); } if(gated.size()>6000) gated.erase(gated.begin(),gated.begin()+3000); } } }
};

// ---------- лимитер с опережением и оценкой истинного пика ----------
struct TpLimiter{
  int la=240; std::vector<float> dl[2]; int w=0; std::vector<float> rq; int rw=0; std::vector<float> mring; int mw=0; double sum=0; float gprev=1.f,ceil=.891f,relC=.999f; float x1[2]{},x2[2]{},x3[2]{};
  std::vector<std::pair<long long,float>> dq; long long idx=0; float lastGR=0;
  void prepare(double sr,float ceilDb,float relMs){ la=std::max(8,(int)(sr*.005)); for(auto& d: dl) d.assign((size_t)la+2,0.f); w=0; rq.assign((size_t)la+2,1.f); mring.assign((size_t)la+2,1.f); mw=0; sum=(double)(la+1); dq.clear(); idx=0; gprev=1.f; set(ceilDb,relMs,sr); for(int c=0;c<2;++c) x1[c]=x2[c]=x3[c]=0; }
  void set(float ceilDb,float relMs,double sr){ ceil=db2lin(ceilDb-.4f); relC=std::exp(-1.f/(.001f*relMs*(float)sr)); }
  int latency() const{ return la; }
  void process(float& l,float& r){
    float in[2]={l,r}; float pk=0; for(int c=0;c<2;++c){ float a=std::abs(in[c]); pk=std::max(pk,a); float p0=x2[c],p1=x1[c],p2=in[c],pm=x3[c]; for(float t: {.25f,.5f,.75f}){ float t2=t*t,t3=t2*t; float v=.5f*((2*p0)+(-pm+p2)*t+(2*pm-5*p0+4*p1-p2)*t2+(-pm+3*p0-3*p1+p2)*t3); pk=std::max(pk,std::abs(v)); } x3[c]=x2[c]; x2[c]=x1[c]; x1[c]=in[c]; }
    float rg=pk>ceil?ceil/pk:1.f; while(!dq.empty()&&dq.back().second>=rg) dq.pop_back(); dq.push_back({idx,rg}); while(dq.front().first<idx-la) dq.erase(dq.begin()); float mn=dq.front().second; ++idx;
    sum-=mring[(size_t)mw]; mring[(size_t)mw]=mn; sum+=mn; mw=(mw+1)%(int)mring.size(); float ga=(float)(sum/(double)mring.size());
    float g=ga<gprev?ga:gprev+(1.f-gprev)*(1.f-relC); g=std::min(g,ga); gprev=g; lastGR=std::max(lastGR*.9995f,-lin2db(g));
    float o[2]; int sz=(int)dl[0].size(); for(int c=0;c<2;++c){ dl[c][(size_t)w]=in[c]; o[c]=dl[c][(size_t)((w+sz-la)%sz)]*g; o[c]=std::max(-ceil,std::min(ceil,o[c])); } w=(w+1)%sz; l=o[0]; r=o[1]; }
};

// ---------- онлайн-выравнивание дубля по лиду (без записи) ----------
struct OnlineAligner{
  static constexpr int ENV=2048; double sr=48000; int dec=3,hop=80,since=0,accN=0,decN=0,look=70; float lpL=0,lpD=0,sqL=0,sqD=0,pL=0,pD=0,eL[ENV]{},eD[ENV]{},lagMs=0,conf=0; long long en=0;
  void prepare(double s){ sr=s; dec=std::max(1,(int)std::lround(s/16000.0)); lpL=lpD=sqL=sqD=pL=pD=0; accN=decN=since=0; en=0; lagMs=conf=0; std::fill(std::begin(eL),std::end(eL),0.f); std::fill(std::begin(eD),std::end(eD),0.f); }
  void push(float d,float l){ lpD+=(d-lpD)*.35f; lpL+=(l-lpL)*.35f; if(++decN<dec) return; decN=0; sqD+=lpD*lpD; sqL+=lpL*lpL; if(++accN>=hop){ float ml=sqL/hop,md=sqD/hop; eL[en&(ENV-1)]=std::log(1.f+60.f*std::sqrt(.5f*(pL+ml))); eD[en&(ENV-1)]=std::log(1.f+60.f*std::sqrt(.5f*(pD+md))); pL=ml; pD=md; sqL=sqD=0; accN=0; ++en; if(++since>=20){ since=0; estimate(); } } }
  void estimate(){
    const int ML=30,W=200; long long c=en-1-look; if(c<W+ML+5) return; int lo=(int)(c-W-ML),hi=(int)(c+look); int n=hi-lo+1;
    std::vector<float> A((size_t)n),B((size_t)n),Wt((size_t)n); double ma=0,mb=0; for(int i=0;i<n;++i){ A[(size_t)i]=eL[(lo+i)&(ENV-1)]; B[(size_t)i]=eD[(lo+i)&(ENV-1)]; ma+=A[(size_t)i]; mb+=B[(size_t)i]; Wt[(size_t)i]=std::max(.05f,1.f-std::abs((float)(i-(W+ML)))/(float)W); } ma/=n; mb/=n; double sa=0,sb=0; for(int i=0;i<n;++i){ A[(size_t)i]-=(float)ma; B[(size_t)i]-=(float)mb; sa+=A[(size_t)i]*A[(size_t)i]; sb+=B[(size_t)i]*B[(size_t)i]; }
    if(sa/n<.02) return; float sc[2*ML+1]; int bi=0; float bv=-9; int k0=ML,k1=n-1-ML; double wa=0,wb=0,ws=0; for(int k=k0;k<=k1;++k){ wa+=Wt[(size_t)k]*A[(size_t)k]*A[(size_t)k]; ws+=Wt[(size_t)k]; }
    for(int l=-ML;l<=ML;++l){ double s=0; wb=0; for(int k=k0;k<=k1;++k){ s+=Wt[(size_t)k]*A[(size_t)k]*B[(size_t)(k+l)]; wb+=Wt[(size_t)k]*B[(size_t)(k+l)]*B[(size_t)(k+l)]; } sc[l+ML]=(float)(s/(std::sqrt(wa*wb)+1e-9)); if(sc[l+ML]>bv){ bv=sc[l+ML]; bi=l+ML; } }
    float off=0; if(bi>0&&bi<2*ML){ float a=sc[bi-1],b=sc[bi],cc=sc[bi+1],dn=a-2*b+cc; if(std::abs(dn)>1e-9f) off=std::max(-.5f,std::min(.5f,.5f*(a-cc)/dn)); }
    conf=bv; if(bv>.3f){ float est=((float)(bi-ML)+off)*5.f; lagMs+=(est-lagMs)*.35f; } }
};
struct AlignDelay{
  std::vector<float> rl,rr; int w=0,lat=0; float dA=0,dB=0,fade=0; bool fading=false; double sr=48000;
  void prepare(double s,double latSec){ sr=s; lat=(int)(latSec*s); rl.assign((size_t)(latSec*2.2*s)+16,0.f); rr=rl; w=0; dA=(float)lat; fading=false; fade=0; }
  float rd(const std::vector<float>& b,float d) const{ int n=(int)b.size(); float p=(float)w-d; while(p<0) p+=(float)n; int i0=(int)p; float f=p-(float)i0; int i1=i0+1>=n?0:i0+1; return b[(size_t)i0]*(1.f-f)+b[(size_t)i1]*f; }
  void process(float& l,float& r,float lagMs,float amt){ rl[(size_t)w]=l; rr[(size_t)w]=r; w=(w+1)%(int)rl.size();
    float tg=std::max(2.f,std::min((float)rl.size()-4.f,(float)lat-amt*lagMs*.001f*(float)sr)); if(!fading&&std::abs(tg-dA)>.0006f*(float)sr){ dB=tg; fade=0; fading=true; }
    float a=rd(rl,dA),b=rd(rr,dA); if(fading){ float a2=rd(rl,dB),b2=rd(rr,dB); a=a*(1.f-fade)+a2*fade; b=b*(1.f-fade)+b2*fade; fade+=1.f/(.02f*(float)sr); if(fade>=1.f){ dA=dB; fading=false; } } l=a; r=b; }
};

// ---------- связь каналов внутри одного процесса (без маршрутизации) ----------
struct LinkBus{
  static constexpr int CH=8,SZ=1<<16;
  struct Chan{ std::atomic<float> v[SZ]; std::atomic<long long> t[SZ]; Chan(){ for(int i=0;i<SZ;++i){ v[i]=0.f; t[i]=-1; } } };
  static Chan& ch(int i){ static Chan c[CH]; return c[std::max(0,std::min(CH-1,i))]; }
  static void write(int c,long long t,float x){ auto& h=ch(c); size_t i=(size_t)(t&(SZ-1)); h.v[i].store(x,std::memory_order_relaxed); h.t[i].store(t,std::memory_order_release); }
  static bool read(int c,long long t,float& x){ auto& h=ch(c); size_t i=(size_t)(t&(SZ-1)); if(h.t[i].load(std::memory_order_acquire)!=t){ x=0.f; return false; } x=h.v[i].load(std::memory_order_relaxed); return true; }
};

// ---------- мастеринг: тон, клей-компрессор, ширина, насыщение, авто-громкость, лимитер ----------
struct MasterChain{
  double sr=48000; Biquad hp[2],lo[2],mid[2],hi[2],scHp,sideHp; TpLimiter lim; Loudness out; float cEnv=0,cGainDb=0,autoDb=0,gr=0;
  float inDb=0,lowDb=0,midDb=0,highDb=0,comp=.3f,width=1.f,monoHz=120.f,sat=.1f,target=-14.f,ceilDb=-1.f; bool autoOn=true; int cnt=0; float eqCache[6]{-99,-99,-99,-99,-99,-99};
  void prepare(double s){ sr=s; for(int c=0;c<2;++c){ hp[c]=Biquad::hp(s,25.0); lo[c]=mid[c]=hi[c]=Biquad(); } scHp=Biquad::hp(s,90.0); sideHp=Biquad::hp(s,monoHz); lim.prepare(s,ceilDb,120.f); out.prepare(s); cEnv=0; cGainDb=0; autoDb=0; gr=0; cnt=0; for(auto& e: eqCache) e=-99; }
  int latency() const{ return lim.latency(); }
  void refresh(){ if(eqCache[0]!=lowDb||eqCache[1]!=midDb||eqCache[2]!=highDb||eqCache[3]!=monoHz||eqCache[4]!=ceilDb){ eqCache[0]=lowDb; eqCache[1]=midDb; eqCache[2]=highDb; eqCache[3]=monoHz; eqCache[4]=ceilDb;
      for(int c=0;c<2;++c){ auto a=Biquad::lowShelf(sr,100.0,lowDb),b=Biquad::peak(sr,2500.0,.7,midDb),d=Biquad::highShelf(sr,10000.0,highDb); a.z1=lo[c].z1; a.z2=lo[c].z2; b.z1=mid[c].z1; b.z2=mid[c].z2; d.z1=hi[c].z1; d.z2=hi[c].z2; lo[c]=a; mid[c]=b; hi[c]=d; }
      auto sh=Biquad::hp(sr,monoHz); sh.z1=sideHp.z1; sh.z2=sideHp.z2; sideHp=sh; lim.set(ceilDb,120.f,sr); } }
  void process(float& l,float& r){
    float g=db2lin(inDb+(autoOn?autoDb:0.f)); l*=g; r*=g; l=hp[0].proc(l); r=hp[1].proc(r);
    l=hi[0].proc(mid[0].proc(lo[0].proc(l))); r=hi[1].proc(mid[1].proc(lo[1].proc(r)));
    if(comp>.001f){ float sc=scHp.proc((l+r)*.5f); float lv=std::max(std::abs(l),std::abs(r)); (void)sc; float det=std::max(std::abs(sc)*1.6f,lv*.7f); float aC=std::exp(-1.f/(.025f*(float)sr)),rC=std::exp(-1.f/(.16f*(float)sr)); cEnv=det>cEnv?aC*cEnv+(1-aC)*det:rC*cEnv+(1-rC)*det;
      float thr=-8.f-12.f*comp,rat=1.3f+1.7f*comp,ov=lin2db(cEnv)-thr,kn=8.f,gdb; if(ov<=-kn*.5f) gdb=0; else if(ov>=kn*.5f) gdb=ov*(1.f-1.f/rat); else { float x=ov+kn*.5f; gdb=(1.f-1.f/rat)*x*x/(2.f*kn); } cGainDb=gdb; float gg=db2lin(-gdb); l*=gg; r*=gg; gr=std::max(gr*.9998f,gdb); }
    if(sat>.001f){ float d=1.f+2.5f*sat,m=sat*.6f; l+=(std::tanh(d*l)/d-l)*m; r+=(std::tanh(d*r)/d-r)*m; }
    float m=(l+r)*.5f,sd=(l-r)*.5f; sd*=width; sd=sideHp.proc(sd); l=m+sd; r=m-sd;
    lim.process(l,r); out.push(l,r);
    if(++cnt>=(int)(sr*.1)){ cnt=0; if(autoOn&&out.st>-60.f){ float err=target-out.st; autoDb+=std::max(-.5f,std::min(.5f,err*.08f)); autoDb=std::max(-14.f,std::min(20.f,autoDb)); } } }
};
} // namespace vf
