#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout(){
  juce::AudioProcessorValueTreeState::ParameterLayout L;
  for(auto& d: pdefs()){ juce::NormalisableRange<float> r(d.mn,d.mx,isStepParam(d.id)?1.f:0.f,d.skew);
    L.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{d.id,1},U(d.name),r,d.def)); }
  return L;
}
static inline float dB2l(float d){ return std::pow(10.f,d*.05f); }
static inline float l2dB(float l){ return 20.f*std::log10(std::max(l,1e-6f)); }

VFProcessor::VFProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                   .withOutput("Output",juce::AudioChannelSet::stereo(),true)
                                   .withInput("Sidechain",juce::AudioChannelSet::stereo(),false)),
   apvts(*this,nullptr,"STATE",makeLayout())
{ for(int i=0;i<iCount;++i) prm[i]=apvts.getRawParameterValue(pdefs()[(size_t)i].id); for(auto& b: cvBands) b=0.f; }
bool VFProcessor::isBusesLayoutSupported(const BusesLayout& l) const{
  if(l.getMainInputChannelSet()!=juce::AudioChannelSet::stereo()||l.getMainOutputChannelSet()!=juce::AudioChannelSet::stereo()) return false;
  auto sc=l.getChannelSet(true,1); return sc.isDisabled()||sc==juce::AudioChannelSet::stereo()||sc==juce::AudioChannelSet::mono();
}
void VFProcessor::prepareToPlay(double s,int maxBlock){
  sr=s;
  for(int c=0;c<2;++c){ hp[c].reset();bp[c].reset();lowS[c].reset();mudF[c].reset();presF[c].reset();airF[c].reset();revHp[c].reset(); }
  std::fill(std::begin(cache),std::end(cache),-1000.f);
  preRing.init((int)(.25*s)); delL.init((int)(3.0*s)); delR.init((int)(3.0*s));
  revIn.assign((size_t)maxBlock,0.f); revL=revIn; revR=revIn; monoD=revIn;
  carve.prepare(s); tuner.prepare(s,maxBlock); fdn.prepare(s); oal.prepare(s); ald.prepare(s,.4); master.prepare(s); vlim.prepare(s,-1.f,90.f);
  gEnv=dEnv=cEnv=dkEnv=0; gGain=dGain=1; riderLin=riderTarget=1; vMS=bMS=0; dSmooth=0; fbLpL=fbLpR=lpRev=0; dsL=dsR=0; curLat=-1;
  f0s.reserve(4000); fis.reserve(4000); rmsV.reserve(4000); rmsAll.reserve(4000);
}
void VFProcessor::setParam(int i,float v){
  auto* p=apvts.getParameter(pdefs()[(size_t)i].id); if(!p) return;
  p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(pdefs()[(size_t)i].mn,pdefs()[(size_t)i].mx,v)));
}
void VFProcessor::applyPreset(int idx){
  auto& ps=presets(); if(idx<0||idx>=(int)ps.size()) return;
  auto& d=pdefs(); bool hasDecay=false;
  for(int i=0;i<=iDuck;++i){ if(i==iIn) continue;
    float v=d[(size_t)i].def; for(auto& o: ps[(size_t)idx].o) if(!std::strcmp(o.first,d[(size_t)i].id)) v=o.second; setParam(i,v); }
  for(auto& o: ps[(size_t)idx].o) if(!std::strcmp(o.first,"revDecay")){ setParam(iRevDecay,o.second); hasDecay=true; }
  if(!hasDecay){ float sz=P(iRevSize); setParam(iRevDecay,.4f+3.4f*sz); }
  setParam(iDisDrive,0.f); curPreset=idx;
}

void VFProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer&){
  juce::ScopedNoDenormals nd;
  const int n=buffer.getNumSamples(); if(buffer.getNumChannels()<2||n>(int)revIn.size()) return;
  float* L=buffer.getWritePointer(0); float* R=buffer.getWritePointer(1);
  const float *sL=nullptr,*sR=nullptr;
  if(getBusCount(true)>1 && getBus(true,1)->isEnabled()){ auto sb=getBusBuffer(buffer,true,1);
    if(sb.getNumChannels()>0){ sL=sb.getReadPointer(0); sR=sb.getReadPointer(sb.getNumChannels()>1?1:0); } }
  long long tl=-1;
  if(auto* ph=getPlayHead()) if(auto pos=ph->getPosition()){ if(auto b=pos->getBpm()) hostBpm=(float)*b; if(auto t=pos->getTimeInSamples()) tl=(long long)*t; }
  const long long tb=tl>=0?tl:selfT; selfT+=n;
  const int mode=(int)std::lround(P(iMode)),role=(int)std::lround(P(iRole)),link=(int)std::lround(P(iLink));
  const bool tuneOn=mode==0&&P(iTOn)>.5f,alOn=mode==0&&role==1&&P(iAlOn)>.5f;
  { int want=mode==1?Carve::N:mode==2?master.latency():(vlim.latency()+(tuneOn?tuner.lat:0)+(alOn?ald.lat:0));
    if(want!=curLat){ curLat=want; juce::MessageManager::callAsync([this,want]{ setLatencySamples(want); }); } }
  static const int LD=512; // запас при чтении связанного канала

  // ================= РЕЖИМ «БИТ»: вырез под вокал =================
  if(mode==1){
    carve.amt=P(iCvAmt); carve.mx=P(iCvMax); carve.lo=P(iCvLo); carve.hi=P(iCvHi); carve.sens=P(iCvSens); carve.atkMs=P(iCvAtk); carve.relMs=P(iCvRel); carve.sharp=P(iCvSharp);
    const float outG=dB2l(P(iOut)); float inPk=0,outPk=0; int hit=0,miss=0; bool anyS=sL!=nullptr;
    for(int i=0;i<n;++i){ inPk=std::max(inPk,std::max(std::abs(L[i]),std::abs(R[i]))); float s=0;
      if(sL) s=(sL[i]+sR[i])*.5f; else if(link>0){ float x; if(vf::LinkBus::read(link-1,tb+i-LD,x)){ s=x; ++hit; } else ++miss; anyS=true; }
      float ol,orr; carve.push(L[i],R[i],s,ol,orr); L[i]=ol*outG; R[i]=orr*outG; outPk=std::max(outPk,std::max(std::abs(L[i]),std::abs(R[i]))); }
    for(int b=0;b<32;++b) cvBands[(size_t)b]=carve.cutDb[(size_t)b];
    linkOk=link>0&&hit>miss; sideActive=anyS; inDb=l2dB(inPk); outDb=l2dB(outPk); grDb=0; return; }

  // ================= РЕЖИМ «МАСТЕР» =================
  if(mode==2){
    master.inDb=P(iMIn); master.lowDb=P(iMLow); master.midDb=P(iMMid); master.highDb=P(iMHigh); master.comp=P(iMComp); master.width=P(iMWidth); master.monoHz=P(iMMono);
    master.sat=P(iMSat); master.target=P(iMTarget); master.autoOn=P(iMAuto)>.5f; master.ceilDb=P(iMCeil); master.refresh();
    const bool ma=mAnalyzing.load(); float inPk=0,outPk=0;
    for(int i=0;i<n;++i){ float l=L[i],r=R[i]; inPk=std::max(inPk,std::max(std::abs(l),std::abs(r)));
      if(ma){ maBuf[(size_t)maPos++]=(l+r)*.5f; if(maPos>=2048){ maPos=0; std::copy(maBuf.begin(),maBuf.end(),fftBuf.begin()); std::fill(fftBuf.begin()+2048,fftBuf.end(),0.f); window.multiplyWithWindowingTable(fftBuf.data(),2048); fft.performFrequencyOnlyForwardTransform(fftBuf.data());
          static const double ed[10]={20,90,180,355,710,1400,2800,5600,11200,20000}; for(int k=2;k<1024;++k){ double f=k*sr/2048.0,e=(double)fftBuf[(size_t)k]*fftBuf[(size_t)k]; for(int b=0;b<9;++b) if(f>=ed[b]&&f<ed[b+1]){ maAcc[(size_t)b]+=e; break; } }
          maSec+=2048.0/sr; mProg=(float)std::min(1.0,maSec/15.0); if(maSec>=15.0){ for(int b=0;b<9;++b) mBands[b]=10.f*std::log10((float)(maAcc[(size_t)b]/std::max(1.0,maSec*sr/2048.0))+1e-12f); mAnalyzing=false; mReady=true; } } }
      master.process(l,r); L[i]=l; R[i]=r; outPk=std::max(outPk,std::max(std::abs(l),std::abs(r))); }
    mLufsM=master.out.mom; mLufsS=master.out.st; mLufsI=master.out.integ; mGr=master.gr; mAutoDb=master.autoDb; inDb=l2dB(inPk); outDb=l2dB(outPk); grDb=master.cGainDb; return; }

  // ================= РЕЖИМ «ВОКАЛ» =================
  const bool an=analyzing.load();
  if(anaReset.exchange(false)){ anaPos=0;anaSec=0;f0s.clear();fis.clear();rmsV.clear();rmsAll.clear();sTot=sMud=sSib=sCent=0; for(auto& b: bandAcc) b=0; }
  float inPk=0,outPk=0,grMax=0,vSum=0,bSum=0; bool leadAny=false; float linkBias=0.f;
  // 1) сырой вход: анализ, связь, выравнивание (оценка)
  for(int i=0;i<n;++i){ float l=L[i],r=R[i]; float mono=(l+r)*.5f; monoD[(size_t)i]=mono; inPk=std::max(inPk,std::max(std::abs(l),std::abs(r)));
    if(an){ anaBuf[(size_t)anaPos++]=mono; if(anaPos>=2048){ anaBlock(); anaPos=0; } }
    if(sL) bSum+=sL[i]*sL[i]+sR[i]*sR[i];
    if(link>0&&role==0) vf::LinkBus::write(link-1,tb+i,mono);
    if(alOn){ float ld=0; if(sL){ ld=(sL[i]+sR[i])*.5f; leadAny=true; } else if(link>0){ float x; if(vf::LinkBus::read(link-1,tb+i-LD,x)){ ld=x; leadAny=true; linkBias=1000.f*LD/(float)sr; } } oal.push(mono,ld); } }
  leadFound=alOn&&leadAny; alLag=oal.lagMs; alConf=oal.conf;
  if(alOn){ for(int i=0;i<n;++i){ float l=L[i],r=R[i]; ald.process(l,r,oal.lagMs+linkBias,P(iAlAmt)); L[i]=l; R[i]=r; } }
  // 2) автотюн
  if(tuneOn){ tuner.mask=(int)std::lround(P(iTMask)); tuner.ref=P(iTRef); tuner.amount=P(iTAmt); tuner.speedMs=P(iTSpeed); tuner.vib=P(iTVib); tuner.mix=P(iTMix); tuner.formant=P(iTForm)>.5f; for(int k=0;k<12;++k) tuner.ofs[k]=P(iTO0+k);
    tuner.process(L,R,n); tDet=tuner.detMidi; tTgt=tuner.tgtMidi; }
  // 3) цепочка сведения
  const float roleG=role==1?-4.f:role==2?-7.f:0.f,hpfEff=P(iHpf)*(role==1?1.2f:role==2?1.6f:1.f),presEff=P(iPres)-(role?1.5f:0.f);
  auto upd=[&](int k,float v,auto fn){ if(std::abs(cache[k]-v)>1e-4f){ cache[k]=v; fn(); } };
  upd(0,hpfEff,[&]{ auto c=Co::makeHighPass(sr,hpfEff,.707f); for(auto& f:hp) f.coefficients=c; });
  upd(1,P(iLow),[&]{ auto c=Co::makeLowShelf(sr,120.f,.7f,dB2l(P(iLow))); for(auto& f:lowS) f.coefficients=c; });
  upd(2,P(iMud),[&]{ auto c=Co::makePeakFilter(sr,280.f,1.0f,dB2l(P(iMud))); for(auto& f:mudF) f.coefficients=c; });
  upd(3,presEff,[&]{ auto c=Co::makePeakFilter(sr,3500.f,.9f,dB2l(presEff)); for(auto& f:presF) f.coefficients=c; });
  upd(4,P(iAir),[&]{ auto c=Co::makeHighShelf(sr,11000.f,.7f,dB2l(P(iAir))); for(auto& f:airF) f.coefficients=c; });
  upd(5,1.f,[&]{ auto c=Co::makeBandPass(sr,6500.f,1.2f); for(auto& f:bp) f.coefficients=c; auto h=Co::makeHighPass(sr,250.f,.707f); for(auto& f:revHp) f.coefficients=h; });
  upd(6,P(iRevSize)+10*P(iRevDecay),[&]{ fdn.setParams(P(iRevSize),P(iRevDecay),.45f); });
  vlim.set(-1.f,90.f,sr);
  const float inG=dB2l(P(iIn)),outG=dB2l(P(iOut)+roleG),mk=dB2l(P(iMk));
  const float thr=P(iThr),rat=P(iRat),dsAmt=P(iDeess),satD=P(iSat),gateThr=P(iGate);
  const float disD=P(iDisDrive),disMix=P(iDisMix); const int disT=(int)std::lround(P(iDisType)); const float disA=1.f-std::exp(-6.2831853f*P(iDisTone)/(float)sr);
  const bool gateOn=gateThr>-79.f;
  const float atkC=std::exp(-1.f/(.001f*P(iAtk)*(float)sr)),relC=std::exp(-1.f/(.001f*P(iRel)*(float)sr));
  const float gHold=std::exp(-1.f/(.08f*(float)sr)),dRel=std::exp(-1.f/(.02f*(float)sr)),dkRel=std::exp(-1.f/(.15f*(float)sr));
  const float duck=P(iDuck),delMix=P(iDelMix),delFb=P(iDelFb),revMix=P(iRevMix);
  const float preS=P(iRevPre)*.001f*(float)sr;
  static const float nm[6]={1.f,.5f,.75f,.33333f,.25f,.375f};
  const float bpm=currentBpm(); const float dTarget=juce::jlimit(50.f,2.9f*(float)sr,60.f/bpm*nm[juce::jlimit(0,5,(int)std::round(P(iDelNote)))]*(float)sr);
  const bool rider=P(iRider)>.5f; const float over=P(iOver);
  auto dist=[&](float x,float& lp)->float{ float d=1.f+20.f*disD*disD,y;
    switch(disT){ case 0: y=std::tanh(d*x); break; case 1: y=std::tanh(d*x+.18f*d)-std::tanh(.18f*d); break; case 2: y=juce::jlimit(-1.f,1.f,d*x*1.5f); break; default: y=std::sin(juce::jmin(d,12.f)*x*1.2f); }
    y*=.9f/(.6f+.4f*std::sqrt(d)); lp+=(y-lp)*disA; return x+(lp-x)*disMix; };
  for(int i=0;i<n;++i){
    float l=L[i]*inG,r=R[i]*inG;
    l=hp[0].processSample(l); r=hp[1].processSample(r);
    { float lv=std::max(std::abs(l),std::abs(r)); gEnv=lv>gEnv?lv:gEnv*gHold;
      float tg=(gateOn&&l2dB(gEnv)<gateThr)?0.f:1.f; gGain+=(tg-gGain)*(tg>gGain?.02f:.0008f); l*=gGain; r*=gGain; }
    if(dsAmt>.01f){ float bl=bp[0].processSample(l),br=bp[1].processSample(r);
      float lv=std::max(std::abs(bl),std::abs(br)); dEnv=lv>dEnv?lv:dEnv*dRel;
      float ov=l2dB(dEnv)+30.f; float red=juce::jlimit(0.f,12.f,ov)*dsAmt*1.2f; float tg=dB2l(-red);
      dGain+=(tg-dGain)*.05f; l-=bl*(1.f-dGain); r-=br*(1.f-dGain); }
    { float lv=std::max(std::abs(l),std::abs(r)); cEnv=lv>cEnv?atkC*cEnv+(1.f-atkC)*lv:relC*cEnv+(1.f-relC)*lv;
      float ov=l2dB(cEnv)-thr,kn=6.f,gr; if(ov<=-kn*.5f) gr=0; else if(ov>=kn*.5f) gr=ov*(1.f-1.f/rat); else { float x=ov+kn*.5f; gr=(1.f-1.f/rat)*x*x/(2.f*kn); }
      float g=dB2l(-gr)*mk; l*=g; r*=g; grMax=std::max(grMax,gr); }
    if(satD>.001f){ float d=1.f+satD*3.f; l+=(std::tanh(d*l)/d-l)*satD; r+=(std::tanh(d*r)/d-r)*satD; }
    if(disD>.001f){ l=dist(l,dsL); r=dist(r,dsR); }
    l=airF[0].processSample(presF[0].processSample(mudF[0].processSample(lowS[0].processSample(l))));
    r=airF[1].processSample(presF[1].processSample(mudF[1].processSample(lowS[1].processSample(r))));
    vSum+=l*l+r*r;
    riderLin+=(riderTarget-riderLin)*.0003f; l*=riderLin; r*=riderLin;
    float lv=std::max(std::abs(l),std::abs(r)); dkEnv=lv>dkEnv?lv:dkEnv*dkRel;
    float act=juce::jlimit(0.f,1.f,(l2dB(dkEnv)+45.f)/25.f); float fxG=1.f-duck*.75f*act;
    float mono=(l+r)*.5f;
    preRing.push(mono); float pr=preRing.read(std::max(1.f,preS));
    pr=revHp[0].processSample(pr); lpRev+=(pr-lpRev)*.45f; revIn[(size_t)i]=lpRev*fxG;
    dSmooth+=(dTarget-dSmooth)*.0008f; if(dSmooth<1.f) dSmooth=dTarget;
    float oL=delL.read(dSmooth),oR=delR.read(dSmooth);
    fbLpL+=(oL-fbLpL)*.35f; fbLpR+=(oR-fbLpR)*.35f;
    delL.push(mono+fbLpR*delFb); delR.push(fbLpL*delFb);
    L[i]=l+oL*delMix*fxG; R[i]=r+oR*delMix*fxG;
  }
  { float c=std::exp(-(float)n/(.6f*(float)sr)); float vb=vSum/(2.f*(float)n),bb=bSum/(2.f*(float)n);
    if(vb>1e-5f) vMS=vMS*c+vb*(1.f-c); if(sL&&bb>1e-9f) bMS=bMS*c+bb*(1.f-c);
    float bDb=10.f*std::log10(bMS+1e-12f),vDb=10.f*std::log10(vMS+1e-12f);
    sideActive=(sL!=nullptr)&&bDb>-70.f;
    riderTarget=(rider&&sideActive.load()&&vMS>1e-6f)?dB2l(juce::jlimit(-6.f,6.f,bDb+over-vDb)):1.f; }
  fdn.process(revIn.data(),revL.data(),revR.data(),n);
  for(int i=0;i<n;++i){ L[i]=(L[i]+revL[(size_t)i]*revMix*1.6f)*outG; R[i]=(R[i]+revR[(size_t)i]*revMix*1.6f)*outG; float l=L[i],r=R[i]; vlim.process(l,r); L[i]=l; R[i]=r; outPk=std::max(outPk,std::max(std::abs(l),std::abs(r))); }
  inDb=l2dB(inPk); outDb=l2dB(outPk); grDb=grMax;
}

// ---------------- Анализ голоса ----------------
void VFProcessor::startAnalysis(){ resultReady=false; aProgress=0; anaStop=false; anaReset=true; analyzing=true; }
void VFProcessor::stopAnalysis(){ anaStop=true; }
void VFProcessor::anaBlock(){
  anaSec+=2048.0/sr; aProgress=(float)std::min(1.0,anaSec/12.0);
  double ms=0; for(int i=0;i<2048;++i) ms+=anaBuf[(size_t)i]*anaBuf[(size_t)i]; ms/=2048.0;
  float rdb=10.f*std::log10((float)ms+1e-12f);
  if(rmsAll.size()<4000) rmsAll.push_back(rdb);
  if(rdb>-45.f && rmsV.size()<4000){
    rmsV.push_back(rdb);
    std::copy(anaBuf.begin(),anaBuf.end(),fftBuf.begin()); std::fill(fftBuf.begin()+2048,fftBuf.end(),0.f);
    window.multiplyWithWindowingTable(fftBuf.data(),2048); fft.performFrequencyOnlyForwardTransform(fftBuf.data());
    double tot=0,mud=0,sib=0,cen=0; static const double ed[9]={90,180,355,710,1400,2800,5600,11200,20000};
    for(int k=2;k<1024;++k){ double f=k*sr/2048.0,e=(double)fftBuf[(size_t)k]*fftBuf[(size_t)k];
      if(f>=100&&f<=10000){ tot+=e; cen+=e*f; if(f>=200&&f<=500) mud+=e; if(f>=5000&&f<=9000) sib+=e; }
      for(int b=0;b<8;++b) if(f>=ed[b]&&f<ed[b+1]){ bandAcc[b]+=e; break; } }
    sTot+=tot; sMud+=mud; sSib+=sib; sCent+=cen;
    float mean=0; for(int i=0;i<2048;++i) mean+=anaBuf[(size_t)i]; mean/=2048.f;
    int lo=(int)(sr/800.0),hi=(int)(sr/70.0); double r0=0; for(int i=0;i<2048;++i){ float v=anaBuf[(size_t)i]-mean; r0+=v*v; }
    std::vector<float> ac((size_t)hi+2,0.f); float best=0; int bl=0;
    for(int lag=lo;lag<=hi;++lag){ double s=0; for(int i=0;i+lag<2048;++i) s+=(double)(anaBuf[(size_t)i]-mean)*(anaBuf[(size_t)(i+lag)]-mean);
      ac[(size_t)lag]=(float)(s/(r0+1e-9)); if(ac[(size_t)lag]>best){ best=ac[(size_t)lag]; bl=lag; } }
    if(best>.5f && f0s.size()<4000){ int pick=bl; for(int lag=lo+1;lag<bl;++lag) if(ac[(size_t)lag]>=.85f*best && ac[(size_t)lag]>=ac[(size_t)lag-1] && ac[(size_t)lag]>=ac[(size_t)lag+1]){ pick=lag; break; }
      f0s.push_back((float)(sr/pick));
      float F[3]; if(harmFormants(fftBuf.data(),sr,f0s.back(),F)) fis.push_back((F[0]+F[1]+F[2])/3.f); }
  }
  if(anaSec>=12.0||anaStop.load()) anaFinish();
}
void VFProcessor::anaFinish(){
  analyzing=false;
  Analysis a; a.voiced=(int)rmsV.size(); a.fiN=(int)fis.size();
  if(!f0s.empty()){ std::sort(f0s.begin(),f0s.end()); a.f0=f0s[f0s.size()/2]; a.f0lo=f0s[f0s.size()/10]; a.f0hi=f0s[f0s.size()*9/10]; }
  if(fis.size()>=5){ std::nth_element(fis.begin(),fis.begin()+(long)fis.size()/2,fis.end()); a.fi=fis[fis.size()/2]; }
  if(sTot>0){ a.cent=(float)(sCent/sTot); a.sib=(float)(sSib/sTot); a.mud=(float)(sMud/sTot); }
  double bt=0; for(auto b: bandAcc) bt+=b; for(int b=0;b<8;++b) a.bands[b]=10.f*std::log10((float)(bandAcc[b]/std::max(bt,1e-12))+1e-9f);
  if(rmsV.size()>4){ auto v=rmsV; std::sort(v.begin(),v.end()); a.dyn=v[v.size()*9/10]-v[v.size()/10]; a.rmsMed=v[v.size()/2]; a.rms90=v[v.size()*9/10]; }
  if(!rmsAll.empty()){ auto v=rmsAll; std::sort(v.begin(),v.end()); a.noise=v[v.size()/10]; }
  result=a; resultReady=true;
}
Rec VFProcessor::makeRec(const Analysis& a,int ovr){
  Rec r; auto add=[&](int i,float d){ r.adj.push_back({i,d}); };
  const float f0=a.f0;
  if(f0<=0){ r.verdict.add(U("голос не распознан")); }
  else {
    int g=-1; r.conf=0.f;
    if(f0<150.f){ g=0; r.conf=.9f; }
    else if(f0>440.f){ g=1; r.conf=.7f; }
    else if(f0<200.f&&a.fiN>=100&&a.fi>0&&a.fi<1560.f){ g=0; r.conf=.8f; }
    if(ovr==0||ovr==1){ g=ovr; r.conf=1.f; }
    r.gender=g; juce::String reg;
    if(g==0){ reg=f0<130?U("низкий (бас / баритон)"):f0<220?U("средний (баритон / тенор)"):U("высокий (тенор / фальцет)"); r.preset=f0<135?8:9; r.verdict.add(U("мужской · ")+reg); }
    else if(g==1){ reg=f0<220?U("низкий (альт)"):f0<330?U("средний (меццо)"):U("высокий (сопрано)"); r.preset=f0<260?10:11; r.verdict.add(U("женский · ")+reg); }
    else { r.preset=f0<190?9:f0<260?10:11; r.verdict.add(U("неоднозначно: выберите пол справа")); r.notes.add(U("Высота голоса в зоне, где мужской (тенор, фальцет) и женский голос пересекаются. Выберите пол вручную, рекомендация пересчитается.")); }
  }
  if(a.cent<350){ r.verdict.add(U("тёмный")); add(iAir,2.f); add(iPres,1.5f); r.notes.add(U("Тембр тёмный: добавил воздух и присутствие")); }
  else if(a.cent>1600){ r.verdict.add(U("яркий")); add(iAir,-1.5f); add(iDeess,.1f); r.notes.add(U("Тембр яркий: чуть убрал воздух, усилил де-эссер")); }
  else r.verdict.add(U("сбалансированный"));
  if(a.sib>.03f){ r.verdict.add(U("сильное")); add(iDeess,.25f); r.notes.add(U("Много шипящих: усилил де-эссер")); }
  else if(a.sib<.002f){ r.verdict.add(U("слабое")); add(iDeess,-.15f); }
  else r.verdict.add(U("нормальное"));
  if(a.dyn>16.f){ r.verdict.add(U("широкая")); add(iThr,-4.f); add(iRat,1.f); r.notes.add(U("Громкость скачет: усилил компрессию")); }
  else if(a.dyn<6.f){ r.verdict.add(U("ровная")); add(iThr,3.f); }
  else r.verdict.add(U("средняя"));
  if(a.mud>.6f){ r.verdict.add(U("есть")); add(iMud,-2.f); r.notes.add(U("Есть муть 200–500 Гц: углубил вырез")); }
  else r.verdict.add(U("в норме"));
  if(a.noise>-50.f){ r.verdict.add(U("заметный")); r.adj.push_back({iGate,std::max(-80.f,std::min(-35.f,a.noise+8.f))+9999.f}); r.notes.add(U("Шум в паузах: включил шумодав")); }
  else r.verdict.add(U("чисто"));
  return r;
}
void VFProcessor::applyRec(const Rec& r){
  applyPreset(r.preset);
  for(auto& a: r.adj){ if(a.second>5000.f) setParam(a.first,a.second-9999.f); else setParam(a.first,P(a.first)+a.second); }
}
// Авто-сведение «как в студии»: пресет по голосу + спектральная подгонка + уровни + динамика + эффекты под темп и роль
void VFProcessor::applyAutoMix(const Analysis& a,const Rec& r){
  applyRec(r); report.clear(); const int role=(int)std::lround(P(iRole));
  const char* rn[]={"лид-вокал","дабл","бэк-вокал"}; report.add(U("Роль дорожки: ")+U(rn[role])+U(". Базовый пресет: ")+U(presets()[(size_t)r.preset].name));
  if(a.f0lo>0){ float hz=juce::jlimit(60.f,160.f,.6f*a.f0lo); setParam(iHpf,hz); report.add(U("Срез низа (HPF): ")+juce::String((int)std::lround(hz))+U(" Гц, ниже самой низкой ноты вокала")); }
  // спектральный баланс относительно эталона (октавы 125…16к, ориентир — по 500 Гц), коррекция вполсилы
  static const float ref[8]={-5,0,0,-6,-10,-15,-24,-35}; float rel[8],dv[8]; bool okB=a.voiced>10; for(int b=0;b<8;++b){ rel[b]=a.bands[b]-a.bands[2]; dv[b]=rel[b]-ref[b]; }
  if(okB){ auto clampd=[](float v,float lo,float hi){ return std::max(lo,std::min(hi,v)); };
    float d0=clampd(-.5f*dv[0],-3,3),d1=clampd(-.5f*dv[1],-3,1.5f),d5=clampd(-.5f*dv[5],-3,3),d6=clampd(-.4f*dv[6],-3,3);
    setParam(iLow,P(iLow)+d0); setParam(iMud,P(iMud)+d1); setParam(iPres,P(iPres)+d5); setParam(iAir,P(iAir)+d6);
    report.add(U("Спектр: тепло ")+juce::String(d0,1)+U(" дБ, муть ")+juce::String(d1,1)+U(" дБ, присутствие ")+juce::String(d5,1)+U(" дБ, воздух ")+juce::String(d6,1)+U(" дБ (вполсилы от отклонения от эталона)")); }
  // громкость и компрессия
  float g=juce::jlimit(-12.f,12.f,-20.f-a.rmsMed); setParam(iIn,g); report.add(U("Входной уровень: ")+juce::String(g,1)+U(" дБ (голос ≈ −20 дБ RMS)"));
  float rat=juce::jlimit(2.f,6.f,2.f+(a.dyn-8.f)*.25f); setParam(iRat,rat); float p90=a.rms90+g,thr=juce::jlimit(-35.f,-6.f,p90+1.5f); setParam(iThr,thr);
  float gr=std::max(0.f,(p90+9.f-thr)*(1.f-1.f/rat)); setParam(iMk,juce::jlimit(0.f,8.f,.45f*gr+1.f)); setParam(iAtk,a.dyn>14?6.f:12.f); setParam(iRel,a.dyn>14?90.f:130.f);
  report.add(U("Компрессор: порог ")+juce::String(thr,1)+U(" дБ, степень ")+juce::String(rat,1)+U(":1, сжатие ≈ ")+juce::String(gr,1)+U(" дБ"));
  // де-эссер
  if(a.sib>.03f) report.add(U("Де-эссер усилен: много шипящих")); else if(a.sib<.002f) report.add(U("Де-эссер ослаблен: шипящих мало"));
  // эффекты под темп
  float bpm=currentBpm(),beat=60000.f/bpm; setParam(iRevPre,juce::jlimit(8.f,60.f,beat/16.f)); setParam(iRevDecay,juce::jlimit(.8f,2.8f,beat*2.f/1000.f)); setParam(iDelNote,bpm<100?1.f:bpm<140?2.f:0.f);
  report.add(U("Эффекты под темп ")+juce::String(bpm,1)+U(": предзадержка ")+juce::String(P(iRevPre),1)+U(" мс, затухание ")+juce::String(P(iRevDecay),2)+U(" с"));
  // роль: дабл и бэк тише, уже, больше эффекта
  if(role==1){ setParam(iRevMix,P(iRevMix)+.04f); setParam(iDelMix,std::max(0.f,P(iDelMix)-.04f)); report.add(U("Дабл: тише на 4 дБ, срез низа выше, меньше присутствия")); }
  if(role==2){ setParam(iRevMix,P(iRevMix)+.08f); setParam(iDuck,std::min(1.f,P(iDuck)+.2f)); report.add(U("Бэк: тише на 7 дБ, больше реверберации с прижимом")); }
  lastRole=role;
}
void VFProcessor::applyAutoMaster(){
  if(!mReady.load()) return; static const float ref[9]={-4,1,2,0,-3,-7,-11,-16,-24}; float rel[9],dv[9]; for(int b=0;b<9;++b){ rel[b]=mBands[b]-mBands[3]; dv[b]=rel[b]-ref[b]; }
  auto cl=[](float v,float lo,float hi){ return std::max(lo,std::min(hi,v)); };
  float lo=cl(-.5f*(dv[0]+dv[1]+dv[2])/3.f,-3,3),mid=cl(-.5f*(dv[4]+dv[5])/2.f,-2,2),hi=cl(-.5f*(dv[7]+dv[8])/2.f,-3,3);
  setParam(iMLow,lo); setParam(iMMid,mid); setParam(iMHigh,hi); }

void VFProcessor::getStateInformation(juce::MemoryBlock& d){ if(auto xml=apvts.copyState().createXml()) copyXmlToBinary(*xml,d); }
void VFProcessor::setStateInformation(const void* data,int size){ if(auto xml=getXmlFromBinary(data,size)) if(xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml)); }
juce::AudioProcessorEditor* VFProcessor::createEditor(){ return new VFEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new VFProcessor(); }
