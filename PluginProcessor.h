#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <array>
#include "Params.h"
#include "Dsp.h"
#include "Dsp2.h"

struct TunerPreset{ const char* name; float amt,speed,vib,mix; bool form; };
inline const std::vector<TunerPreset>& tunerPresets(){ static const std::vector<TunerPreset> t={{"Естественный",1,120,.85f,1,true},{"Мягкий поп",1,50,.7f,1,true},{"Быстрый поп",1,20,.5f,1,true},{"R&B с вибрато",1,60,.95f,1,true},{"Хард-тюн (T-Pain)",1,0,0,1,false},{"Трэп / мелодичный",1,8,.25f,1,true},{"Деликатный",.6f,180,1,1,true},{"Рэп-припев",1,15,.4f,1,true}}; return t; }
struct MasterPreset{ const char* name; float target,comp,width,mono,sat,low,mid,high; };
inline const std::vector<MasterPreset>& masterPresets(){ static const std::vector<MasterPreset> m={{"Вокал + бит: баланс (−12)",-12,.35f,1.05f,120,.1f,.5f,.2f,.8f},{"Стриминг (−14)",-14,.3f,1.05f,120,.08f,0,0,.5f},{"Поп / радио (−10)",-10,.4f,1.1f,120,.1f,.5f,.3f,1},{"Трэп / хип-хоп (−8,5)",-8.5f,.45f,1.f,140,.15f,1.5f,0,.5f},{"Клуб / EDM (−7,5)",-7.5f,.5f,1.15f,150,.18f,1,0,1},{"Акустика (−16)",-16,.2f,1.f,100,.05f,0,0,.5f}}; return m; }
struct Analysis{ float bands[8]{}; float f0=0,f0lo=0,f0hi=0,fi=0,cent=0,sib=0,mud=0,dyn=0,noise=-90,rmsMed=-30,rms90=-24; int voiced=0,fiN=0; };
struct Rec{ int preset=9,gender=-1; float conf=0; std::vector<std::pair<int,float>> adj; juce::StringArray verdict,notes; };

struct Ring{
  std::vector<float> b; int w=0;
  void init(int n){ b.assign((size_t)n,0.f); w=0; }
  void push(float x){ b[(size_t)w]=x; if(++w>=(int)b.size()) w=0; }
  float read(float d) const { int n=(int)b.size(); float p=(float)w-d; while(p<0) p+=(float)n; int i0=(int)p; float f=p-(float)i0; int i1=i0+1; if(i0>=n) i0-=n; if(i1>=n) i1-=n; return b[(size_t)i0]*(1.f-f)+b[(size_t)i1]*f; }
};

class VFProcessor: public juce::AudioProcessor{
public:
  VFProcessor();
  void prepareToPlay(double sampleRate,int maxBlock) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout&) const override;
  void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "MUSIC Vocal Forge"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 3.0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int,const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*,int) override;

  juce::AudioProcessorValueTreeState apvts;
  std::atomic<float>* prm[iCount]{};
  float P(int i) const { return prm[i]->load(); }
  void setParam(int i,float v);
  void applyPreset(int idx);
  float currentBpm() const { float h=hostBpm.load(); return (P(iBpmAuto)>.5f&&h>20.f)?h:P(iBpm); }

  std::atomic<float> inDb{-90.f},outDb{-90.f},grDb{0.f},hostBpm{0.f};
  std::atomic<bool> sideActive{false};
  std::atomic<int> curPreset{-1};
  std::array<std::atomic<float>,32> cvBands;

  // вокальный анализ
  void startAnalysis(); void stopAnalysis();
  std::atomic<bool> analyzing{false},resultReady{false},autoMixPending{false};
  std::atomic<float> aProgress{0.f};
  Analysis result;
  static Rec makeRec(const Analysis&,int genderOverride=-1);
  void applyRec(const Rec&);
  void applyAutoMix(const Analysis&,const Rec&);
  std::atomic<int> lastRole{0};

  // автотюн, связь, мастеринг
  std::atomic<float> tDet{0.f},tTgt{0.f},alLag{0.f},alConf{0.f},mLufsM{-70.f},mLufsS{-70.f},mLufsI{-70.f},mGr{0.f},mAutoDb{0.f},mProg{0.f};
  std::atomic<bool> linkOk{false},leadFound{false},mAnalyzing{false},mReady{false};
  float mBands[9]{}; juce::StringArray report;
  int tunerKey(bool& minor){ return vf::Tuner::detectKey(tuner.hist,minor); }
  void applyTunerPreset(int i){ auto& t=tunerPresets()[(size_t)i]; setParam(iTAmt,t.amt); setParam(iTSpeed,t.speed); setParam(iTVib,t.vib); setParam(iTMix,t.mix); setParam(iTForm,t.form?1.f:0.f); }
  void applyMasterPreset(int i){ auto& m=masterPresets()[(size_t)i]; setParam(iMTarget,m.target); setParam(iMComp,m.comp); setParam(iMWidth,m.width); setParam(iMMono,m.mono); setParam(iMSat,m.sat); setParam(iMLow,m.low); setParam(iMMid,m.mid); setParam(iMHigh,m.high); setParam(iMAuto,1.f); }
  void startMasterAnalysis(){ mReady=false; mProg=0; maAcc.fill(0.0); maSec=0; maPos=0; mAnalyzing=true; }
  void applyAutoMaster();

private:
  double sr=44100.0; int curLat=0; long long selfT=0;
  using Filt=juce::dsp::IIR::Filter<float>;
  using Co=juce::dsp::IIR::Coefficients<float>;
  Filt hp[2],bp[2],lowS[2],mudF[2],presF[2],airF[2],revHp[2];
  float cache[10]{};
  float gEnv=0,gGain=1,dEnv=0,dGain=1,cEnv=0,dkEnv=0,lpRev=0,vMS=0,bMS=0,riderLin=1,riderTarget=1,fbLpL=0,fbLpR=0,dSmooth=0,dsL=0,dsR=0;
  Ring preRing,delL,delR; Carve carve; vf::Tuner tuner; vf::Fdn fdn; vf::OnlineAligner oal; vf::AlignDelay ald; vf::MasterChain master; vf::TpLimiter vlim;
  std::vector<float> revIn,revL,revR,monoD;
  juce::dsp::FFT fft{11}; juce::dsp::WindowingFunction<float> window{2048,juce::dsp::WindowingFunction<float>::hann};
  std::array<float,4096> fftBuf{}; std::array<float,2048> anaBuf{}; int anaPos=0; double anaSec=0; double bandAcc[8]{};
  std::array<float,2048> maBuf{}; int maPos=0; double maSec=0; std::array<double,9> maAcc{};
  std::vector<float> f0s,fis,rmsV,rmsAll; double sTot=0,sMud=0,sSib=0,sCent=0;
  std::atomic<bool> anaReset{false},anaStop{false};
  void anaBlock(); void anaFinish();
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VFProcessor)
};
