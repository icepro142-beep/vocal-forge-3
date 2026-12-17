#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <array>
#include "Params.h"
#include "Dsp.h"

struct Analysis{ float f0=0,f0lo=0,f0hi=0,fi=0,cent=0,sib=0,mud=0,dyn=0,noise=-90,rmsMed=-30,rms90=-24; int voiced=0,fiN=0; };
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

  // выравнивание дубля
  std::atomic<bool> alRec{false},alReady{false};
  std::atomic<float> alSeconds{0.f},alMeanLag{0.f};
  Aligner al;
  void alStartRecord(){ alRec=false; alReady=false; al.startCapture(); alRec=true; }
  void alStopAnalyze(){ alRec=false; if(al.analyze(150.f)){ alMeanLag=al.meanAbs; alReady=true; } }

private:
  double sr=44100.0; int curLat=0,alLat=12000;
  using Filt=juce::dsp::IIR::Filter<float>;
  using Co=juce::dsp::IIR::Coefficients<float>;
  Filt hp[2],bp[2],lowS[2],mudF[2],presF[2],airF[2],revHp[2];
  float cache[8]{};
  float gEnv=0,gGain=1,dEnv=0,dGain=1,cEnv=0,dkEnv=0,lpRev=0,vMS=0,bMS=0,riderLin=1,riderTarget=1,fbLpL=0,fbLpR=0,dSmooth=0,dsL=0,dsR=0;
  Ring preRing,delL,delR,alL,alR; float alDelA=0,alDelB=0,alFade=0; bool alFading=false;
  Carve carve; std::vector<float> monoD,monoS;
  juce::dsp::Reverb reverb; juce::dsp::Limiter<float> limiter; juce::AudioBuffer<float> revBuf;
  juce::dsp::FFT fft{11}; juce::dsp::WindowingFunction<float> window{2048,juce::dsp::WindowingFunction<float>::hann};
  std::array<float,4096> fftBuf{}; std::array<float,2048> anaBuf{}; int anaPos=0; double anaSec=0;
  std::vector<float> f0s,fis,rmsV,rmsAll; double sTot=0,sMud=0,sSib=0,sCent=0;
  std::atomic<bool> anaReset{false},anaStop{false};
  void anaBlock(); void anaFinish();
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VFProcessor)
};
