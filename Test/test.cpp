#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>
#include <cstring>
static void loop(int ms){ juce::MessageManager::getInstance()->runDispatchLoopUntil(ms); }
struct Head: juce::AudioPlayHead{ long long t=0; bool play=true; juce::Optional<PositionInfo> getPosition() const override{ PositionInfo p; p.setTimeInSamples(t); p.setIsPlaying(play); p.setBpm(120.0); return p; } };
static double goertzel(const std::vector<float>& x,double f,double sr){ double w=2*M_PI*f/sr,c=2*std::cos(w),s1=0,s2=0; for(float v: x){ double s=v+c*s1-s2; s2=s1; s1=s; } return std::sqrt(s1*s1+s2*s2-c*s1*s2)/x.size()*2; }
static double rmsDb(const std::vector<float>& x){ double e=0; for(float v: x) e+=v*v; return 10*std::log10(e/x.size()+1e-12); }
static std::vector<float> runMono(VFProcessor& p,const std::vector<float>& in,int ch=2,const std::vector<float>* side=nullptr,Head* h=nullptr){
  std::vector<float> out; out.reserve(in.size()); const int B=512; if(h) p.setPlayHead(h);
  for(size_t i=0;i<in.size();i+=B){ int n=(int)std::min<size_t>(B,in.size()-i); juce::AudioBuffer<float> b(side?4:2,n); b.clear();
    for(int k=0;k<n;++k){ b.setSample(0,k,in[i+k]); b.setSample(1,k,in[i+k]); if(side){ b.setSample(2,k,(*side)[i+k]); b.setSample(3,k,(*side)[i+k]); } }
    juce::MidiBuffer m; if(h) h->t=(long long)i; p.processBlock(b,m); for(int k=0;k<n;++k) out.push_back(b.getSample(0,k)); } (void)ch; return out; }
static std::vector<float> sine(double f,double sr,double sec,float a){ std::vector<float> v((size_t)(sr*sec)); for(size_t i=0;i<v.size();++i) v[i]=a*(float)std::sin(2*M_PI*f*i/sr); return v; }
static std::vector<float> noise(double sr,double sec,float a,int seed){ juce::Random r(seed); std::vector<float> v((size_t)(sr*sec)); for(auto& x: v) x=a*(r.nextFloat()*2-1); return v; }
static VFProcessor* mk(double sr=48000,bool side=false){ auto* p=new VFProcessor(); p->setPlayConfigDetails(2,2,sr,512); if(side){ auto l=p->getBusesLayout(); l.inputBuses.getReference(1)=juce::AudioChannelSet::stereo(); p->setBusesLayout(l);} p->prepareToPlay(sr,512); return p; }
// формантный синтез
static std::vector<float> vowel(double f0,const double* F,double sr,double sec,int seed){ juce::Random rnd(seed); size_t n=(size_t)(sr*sec); std::vector<float> y(n); double ph=0,lp=0; double bw[3]={90,110,140}; double r[3],c[3],y1[3]={0,0,0},y2[3]={0,0,0};
  for(int k=0;k<3;++k){ r[k]=std::exp(-M_PI*bw[k]/sr); c[k]=2*r[k]*std::cos(2*M_PI*F[k]/sr); }
  for(size_t i=0;i<n;++i){ double fo=f0*(1+.012*std::sin(2*M_PI*5.2*i/sr)); ph+=fo/sr; double x=0; if(ph>=1){ ph-=1; x=1; } lp+=(x-lp)*.08; double s=lp*40; s+=(rnd.nextFloat()-.5)*.02; double o=s;
    for(int k=0;k<3;++k){ double yy=o*(1-r[k])*1.0+c[k]*y1[k]-r[k]*r[k]*y2[k]; y2[k]=y1[k]; y1[k]=yy; o=yy; } y[i]=(float)(o*0.35); } return y; }
int main(int argc,char** argv){ setvbuf(stdout,nullptr,_IONBF,0); juce::ScopedJuceInitialiser_GUI init; auto want=[&](const char* s){ return argc<2||!std::strcmp(argv[1],s)||!std::strcmp(argv[1],"all"); };
  const double SR=48000;
  if(want("ui")){ puts("== UI: реальные клики ==");
    std::unique_ptr<VFProcessor> p(mk()); std::unique_ptr<VFEditor> ed(new VFEditor(*p)); ed->addToDesktop(juce::ComponentPeer::windowAppearsOnTaskbar); ed->setVisible(true); loop(500);
    auto LB=juce::ModifierKeys::leftButtonModifier;
    auto ev=[&](juce::Point<float> pt,int fl){ ed->getPeer()->handleMouseEvent(juce::MouseInputSource::InputSourceType::mouse,pt,juce::ModifierKeys(fl),juce::MouseInputSource::defaultPressure,juce::MouseInputSource::defaultOrientation,juce::Time::currentTimeMillis()); loop(20); };
    auto click=[&](juce::Point<float> q){ ev(q,0); ev(q,LB); ev(q,0); };
    auto drag=[&](juce::Point<float> q,float dy){ ev(q,0); ev(q,LB); for(int s=1;s<=10;++s) ev({q.x,q.y+dy*s/10.f},LB); ev({q.x,q.y+dy},0); };
    auto lp=[&](juce::Component& c,int x,int y){ return ed->getLocalPoint(&c,juce::Point<int>(x,y)).toFloat(); };
    click({24+0*136+65.f,121.f}); loop(1500);
    printf("presets: %d карточек видно (ждём 8), alpha %.2f\n",(int)std::count_if(ed->presetsPg.cards.begin(),ed->presetsPg.cards.end(),[](auto& c){ return c->isShowing()&&c->getAlpha()>.9f; }),ed->presetsPg.cards[0]->getAlpha());
    click({20+1*196+90.f,152+18.f}); loop(1500); int vis=0; for(auto& c: ed->presetsPg.cards) if(c->isShowing()&&c->getAlpha()>.9f) ++vis; printf("категория 2 (голос): %d карточек (ждём 6)\n",vis);
    for(auto& c: ed->presetsPg.cards) if(c->isShowing()&&c->getWidth()>10){ click(lp(*c,100,38)); break; } loop(200); printf("curPreset=%d (ждём 8)\n",p->curPreset.load());
    click({20+2*196+90.f,152+18.f}); loop(1500); for(auto& c: ed->presetsPg.cards) if(c->isShowing()&&c->getAlpha()>.9f&&c->getWidth()>10){ click(lp(*c,100,38)); break; } loop(200); printf("русский стиль: curPreset=%d (ждём 14)\n",p->curPreset.load());
    click({24+1*136+65.f,121.f}); loop(1500); printf("СВЕДЕНИЕ: видно=%d alpha=%.2f bounds=%d,%d\n",(int)ed->mixPg.isShowing(),ed->mixPg.getAlpha(),ed->mixPg.getX(),ed->mixPg.getY());
    int ok=0,bad=0; for(auto& kp: ed->mixPg.ks){ auto& k=*kp; double b=k.getValue(); drag(lp(k,48,44),-60.f); loop(40); double a=k.getValue(); int pi=-1; for(int i=0;i<iCount;++i) if(U(pdefs()[(size_t)i].name)==k.lab&&std::abs(p->P(i)-a)<1e-3*(pdefs()[(size_t)i].mx-pdefs()[(size_t)i].mn)) pi=i; if(std::abs(a-b)>1e-6&&pi>=0) ++ok; else { ++bad; printf("  ПРОБЛЕМА: %s %.3f->%.3f param=%d\n",k.lab.toRawUTF8(),b,a,pi); } }
    printf("ручки «Сведение»: работают %d, проблем %d\n",ok,bad);
    for(int t=2;t<7;++t){ click({24+t*136+65.f,121.f}); loop(1500); printf("вкладка %d видна=%d\n",t,(int)ed->pg[t]->isShowing()); }
    click({24+3*136+65.f,121.f}); loop(500); auto& cp=ed->calcPg; p->setParam(iBpmAuto,1.f); double b0=p->currentBpm(); drag(lp(*cp.bpmK,52,50),-40.f); loop(60); printf("темп: до %.2f после %.2f, авто=%.0f (ждём ручной режим 0)\n",b0,p->currentBpm(),p->P(iBpmAuto)); }
  if(want("perf")){ puts("== Производительность отрисовки =="); std::unique_ptr<VFProcessor> p(mk()); std::unique_ptr<VFEditor> ed(new VFEditor(*p)); ed->setBounds(0,0,1000,700); ed->addToDesktop(0); ed->setVisible(true); loop(300);
    struct Cnt:juce::Timer{ int n=0; void timerCallback() override{ ++n; } } cnt; cnt.startTimerHz(60); int f0=ed->frame; printf("frame сейчас=%d\n",ed->frame); loop(1000); printf("контрольный таймер: %d тиков/с\n",cnt.n); printf("кадров таймера за 1 с: %d (идеал 60)\n",ed->frame-f0);
    juce::Image img(juce::Image::ARGB,1000,700,true); auto t0=juce::Time::getMillisecondCounterHiRes(); for(int i=0;i<10;++i){ juce::Graphics g(img); ed->paintEntireComponent(g,true); } printf("полная отрисовка окна: %.1f мс\n",(juce::Time::getMillisecondCounterHiRes()-t0)/10); }
  if(want("presets")){ puts("== Все пресеты: значения и звук =="); std::unique_ptr<VFProcessor> p(mk()); static const double FA[3]={700,1220,2600}; auto in=vowel(180,FA,SR,3.0,3); for(auto& x: in) x*=.7f;
    for(int i=0;i<(int)presets().size();++i){ p->applyPreset(i); p->prepareToPlay(SR,512); bool okv=true; for(auto& o: presets()[(size_t)i].o){ int pi=pidx(o.first); if(pi<0||std::abs(p->P(pi)-o.second)>1e-3f*(pdefs()[(size_t)pi].mx-pdefs()[(size_t)pi].mn)+1e-4f){ okv=false; printf("   значение %s: %.3f != %.3f\n",o.first,p->P(pi),o.second); } }
      auto out=runMono(*p,in); float pk=0; bool fin=true; for(float v: out){ if(!std::isfinite(v)) fin=false; pk=std::max(pk,std::abs(v)); } std::vector<float> tail(out.end()-48000,out.end());
      printf("%2d %-20s знач=%s конечн=%s пик %.2f rms %.1f GR %.1f\n",i,presets()[(size_t)i].name,okv?"OK":"ОШ",fin?"да":"НЕТ",pk,rmsDb(tail),p->grDb.load()); } }
  if(want("dist")){ puts("== Дисторшн (синус 1 кГц, -12 dBFS) =="); const char* tn[]={"мягкий","ламповый","жёсткий","фолд"}; auto in=sine(1000,SR,1.0,.25f);
    for(int t=0;t<4;++t){ printf("%s:",tn[t]); for(float dr: {0.f,.25f,.5f,1.f}){ std::unique_ptr<VFProcessor> p(mk()); p->applyPreset(0); for(int i: {iThr}) p->setParam(i,0); p->setParam(iDeess,0); p->setParam(iSat,0); p->setParam(iMk,0); p->setParam(iRevMix,0); p->setParam(iDelMix,0); p->setParam(iLow,0); p->setParam(iMud,0); p->setParam(iPres,0); p->setParam(iAir,0); p->setParam(iHpf,20);
        p->setParam(iDisType,(float)t); p->setParam(iDisDrive,dr); p->setParam(iDisMix,1.f); p->setParam(iDisTone,16000.f); p->prepareToPlay(SR,512); auto out=runMono(*p,in); std::vector<float> seg(out.begin()+24000,out.end()); bool fin=true; float pk=0; for(float v: seg){ if(!std::isfinite(v)) fin=false; pk=std::max(pk,std::abs(v)); }
        double f1=goertzel(seg,1000,SR),h3=goertzel(seg,3000,SR),h2=goertzel(seg,2000,SR); printf("  драйв %.2f: 1к %.3f, 2к %.4f, 3к %.4f (3к/1к %.1f%%) пик %.2f%s",dr,f1,h2,h3,100*h3/f1,pk,fin?"":" NaN!"); }
      puts(""); }
    { std::unique_ptr<VFProcessor> p(mk()); p->applyPreset(0); p->setParam(iThr,0); p->setParam(iDisType,1.f); p->setParam(iDisDrive,1.f); p->setParam(iDisMix,0.f); p->prepareToPlay(SR,512); auto a=runMono(*p,in); p->setParam(iDisDrive,0.f); p->prepareToPlay(SR,512); auto b=runMono(*p,in); double d=0; for(size_t i=24000;i<a.size();++i) d=std::max(d,(double)std::abs(a[i]-b[i])); printf("микс 0 = обход: макс. разница %.6f\n",d); } }
  if(want("voice")){ puts("== Определение пола (формантный синтез, 5 гласных по Петерсону-Барнесу) =="); 
    const double M[5][3]={{700,1220,2600},{530,1840,2480},{270,2290,3010},{570,840,2410},{300,870,2240}},Fm[5][3]={{850,1220,2810},{610,2330,2990},{310,2790,3310},{590,920,2710},{370,950,2670}};
    struct R{ const char* g; double f0; int vow; } ; int right=0,tot=0,unsure=0; 
    for(int gen=0;gen<2;++gen){ for(double f0: gen==0?std::vector<double>{90,120,150,180,220,280,330,400}:std::vector<double>{170,200,250,300,350,420,500}){ std::vector<float> sig; for(int v=0;v<5;++v){ auto s=vowel(f0,gen==0?M[v]:Fm[v],SR,2.5,v+1); sig.insert(sig.end(),s.begin(),s.end()); } if(sig.size()<(size_t)(SR*12.5)) sig.resize((size_t)(SR*12.5),0.f);
        std::unique_ptr<VFProcessor> p(mk()); p->startAnalysis(); runMono(*p,sig); Analysis a=p->result; Rec r=VFProcessor::makeRec(a); ++tot; bool ok=r.gender==gen||r.gender<0; if(r.gender<0) ++unsure; else if(r.gender==gen) ++right;
        printf("  %s f0=%4.0f -> f0изм %.0f FI %.0f (n=%d) -> %s%s\n",gen==0?"муж":"жен",f0,a.f0,a.fi,a.fiN,r.gender==0?"муж":r.gender==1?"жен":"?",ok?"":"  <<< ОШИБКА"); } }
    printf("уверенно верно %d, неоднозначно %d, уверенно НЕВЕРНО %d (из %d)\n",right,unsure,tot-right-unsure,tot); }
  if(want("auto")){ puts("== Авто-сведение =="); static const double FA[3]={600,1500,2500}; std::vector<float> sig; for(int v=0;v<6;++v){ auto s=vowel(150+20*v,FA,SR,2.2,v+1); for(auto& x: s) x*=(v%2?.9f:1.6f); sig.insert(sig.end(),s.begin(),s.end()); }
    std::unique_ptr<VFProcessor> p(mk()); p->autoMixPending=true; p->startAnalysis(); runMono(*p,sig); Analysis a=p->result; Rec r=VFProcessor::makeRec(a); p->applyAutoMix(a,r);
    printf("анализ: f0 %.0f, rmsMed %.1f, rms90 %.1f, шум %.1f -> пресет %s\n",a.f0,a.rmsMed,a.rms90,a.noise,presets()[(size_t)r.preset].name);
    printf("выставлено: вход %.2f дБ, порог %.2f, степень %.2f, усиление %.2f, де-эссер %.2f\n",p->P(iIn),p->P(iThr),p->P(iRat),p->P(iMk),p->P(iDeess));
    p->prepareToPlay(SR,512); auto out=runMono(*p,sig); std::vector<float> tail(out.end()-(size_t)(SR*4),out.end()); printf("уровень на выходе (rms последних 4 с): %.1f дБ, пик %.2f, GR %.1f\n",rmsDb(tail),*std::max_element(out.begin(),out.end()),p->grDb.load()); }
  if(want("carve")){ puts("== Вырез бита (режим БИТ) =="); std::unique_ptr<VFProcessor> p(mk(SR,true)); p->setParam(iMode,1.f); p->setParam(iCvAmt,1.f); p->setParam(iCvMax,12.f); p->setParam(iCvSens,-60.f); p->setParam(iCvLo,100.f); p->setParam(iCvHi,12000.f);
    auto beat=noise(SR,4.0,.2f,5); auto voc=sine(1000,SR,4.0,.1f); auto out=runMono(*p,beat,2,&voc); std::vector<float> o(out.begin()+(size_t)SR*2,out.end()),b(beat.begin()+(size_t)SR*2-2048,beat.end()-2048);
    auto band=[&](const std::vector<float>& x,double c){ double s=0; for(int k=-3;k<=3;++k) if(k) s+=goertzel(x,c*(1+k*.05),SR); return s/6; };
    for(double f: {250.,1000.,3000.,8000.}) printf("  %5.0f Гц: бит %.4f -> %.4f (%+.1f дБ)\n",f,band(b,f),band(o,f),20*std::log10(band(o,f)/band(b,f)));
    std::unique_ptr<VFProcessor> q(mk(SR,true)); q->setParam(iMode,1.f); q->setParam(iCvAmt,0.f); auto out2=runMono(*q,beat,2,&voc); double e=0,e0=0; for(size_t i=(size_t)SR;i<out2.size();++i){ double d=out2[i]-beat[i-2048]; e+=d*d; e0+=beat[i-2048]*(double)beat[i-2048]; } printf("количество 0: ошибка относительно задержанного входа %.1f дБ (прозрачно, если < -60)\n",10*std::log10(e/e0+1e-20));
    printf("полосы выреза на сайдчейне 1 кГц: макс. %.1f дБ\n",[&]{ float m=0; for(auto& v: p->cvBands) m=std::max(m,v.load()); return m; }()); }
  if(want("align")){ puts("== Выравнивание дубля =="); const double SRa=48000; size_t N=(size_t)(SRa*24); juce::Random rnd(11);
    std::vector<float> lead(N,0.f),lead2(N,0.f); size_t pos=(size_t)(SRa*.5); while(pos<N-(size_t)(SRa*.6)){ size_t len=(size_t)(SRa*(.15+.3*rnd.nextFloat())); double f=180+120*rnd.nextFloat(); for(size_t i=0;i<len;++i){ double env=std::sin(M_PI*i/len); double v=0; for(int h=1;h<=8;++h) v+=std::sin(2*M_PI*f*h*i/SRa)/h; lead[pos+i]+=(float)(v*env*.25); lead2[pos+i]+=(float)(v*1.01*env*.22+(rnd.nextFloat()-.5)*env*.03); } pos+=len+(size_t)(SRa*(.1+.25*rnd.nextFloat())); }
    auto lagMs=[&](double t){ return 40.0+30.0*std::sin(2*M_PI*t/9.0); }; std::vector<float> dbl(N,0.f); for(size_t i=0;i<N;++i){ double src=(double)i-lagMs(i/SRa)*.001*SRa; if(src<0) continue; size_t i0=(size_t)src; double fr=src-i0; dbl[i]=(float)(lead2[i0]*(1-fr)+lead2[std::min(i0+1,N-1)]*fr); }
    std::unique_ptr<VFProcessor> p(mk(SRa,true)); Head h; p->setPlayHead(&h); p->alStartRecord(); runMono(*p,dbl,2,&lead,&h); p->alStopAnalyze();
    printf("запись %.1f с, анализ готов=%d, средний |сдвиг| %.1f мс (истина ≈ %.1f)\n",p->alSeconds.load(),(int)p->alReady.load(),p->alMeanLag.load(),2*(40.0+30*0.0)/2+0.0);
    double err=0; int cn=0; for(size_t f=2;f+2<p->al.curve.size();++f){ double t=(f+.5)*.1; err+=std::abs(p->al.curve[f]-lagMs(t)); ++cn; } printf("ошибка оценки сдвига: %.1f мс в среднем (истинный сдвиг 10–70 мс)\n",err/cn);
    p->setParam(iAlOn,1.f); p->setParam(iAlAmt,1.f); p->prepareToPlay(SRa,512); p->setPlayHead(&h); h.t=0; auto out=runMono(*p,dbl,2,nullptr,&h); int L=(int)(.25*SRa);
    auto env=[&](const std::vector<float>& x,size_t a,size_t len){ std::vector<float> s(x.begin()+(long)a,x.begin()+(long)(a+len)); return Aligner::envelope(s,(int)len,240); };
    auto estLag=[&](const std::vector<float>& ref,const std::vector<float>& x,size_t a,size_t len){ auto A=env(ref,a,len),B=env(x,a,len); int best=0; double bv=-1e9; for(int lg=-30;lg<=30;++lg){ double s=0; for(size_t k=40;k+40<std::min(A.size(),B.size());++k){ long j=(long)k+lg; if(j<0||j>=(long)B.size()) continue; s+=A[k]*B[(size_t)j]; } if(s>bv){ bv=s; best=lg; } } return best*5.0; };
    double sb=0,sa=0; int m=0; for(size_t a=(size_t)(SRa*2);a+(size_t)(SRa*3)<N-(size_t)SRa;a+=(size_t)(SRa*3)){ std::vector<float> alg(out.begin()+L,out.end()); double before=estLag(lead,dbl,a,(size_t)(SRa*3)),after=estLag(lead,alg,a,(size_t)(SRa*3)); printf("  сегмент %2.0f–%2.0f с: сдвиг до %+5.0f мс, после %+5.0f мс\n",a/SRa,a/SRa+3,before,after); sb+=std::abs(before); sa+=std::abs(after); ++m; }
    printf("средний |сдвиг|: до %.1f мс, после %.1f мс\n",sb/m,sa/m); }
  if(want("shots")){ std::unique_ptr<VFProcessor> p(mk()); static const double FA[3]={600,1500,2500}; p->applyPreset(14); std::unique_ptr<VFEditor> ed(new VFEditor(*p)); ed->addToDesktop(juce::ComponentPeer::windowAppearsOnTaskbar); ed->setVisible(true); loop(800);
    ed->voicePg.a.f0=330; ed->voicePg.a.f0lo=260; ed->voicePg.a.f0hi=400; ed->voicePg.a.cent=900; ed->voicePg.a.mud=.7f; ed->voicePg.setResult(ed->voicePg.a);
    p->al.curve.assign(200,0.f); for(size_t i=0;i<200;++i) p->al.curve[i]=40+30*std::sin(i*.07); p->alReady=true; for(int b=0;b<32;++b) p->cvBands[(size_t)b]=10*std::max(0.0,std::sin(b*.3)); (void)FA;
    const char* nm[]={"presets","mix","voice","calc","align","carve","help"}; for(int i=0;i<7;++i){ ed->showTab(i); loop(1400); auto img=ed->createComponentSnapshot(ed->getLocalBounds()); juce::File f(juce::String("/home/claude/shot_")+nm[i]+".png"); f.deleteFile(); juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img,os); } puts("снимки готовы"); }
  return 0; }
