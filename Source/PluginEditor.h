#pragma once
#include "PluginProcessor.h"
#include <functional>

namespace UI{
  const juce::Colour bg0(0xff020806),bg1(0xff08190f),panel(0xff0d2819),edge(0xff1f5240),em(0xff1fe08f),mint(0xff9dffd8),txt(0xffdff7ea),mut(0xff75a58e),warn(0xffffc857),bad(0xffff6b6b);
  inline float gPhase=0.f;
  inline juce::Colour shim(float off,float b=.9f,float s=.78f){ return juce::Colour::fromHSV(.40f+.05f*std::sin(gPhase+off),s,b,1.f); }
  inline juce::Font F(float h,bool b=false){ return juce::Font(juce::FontOptions(h,b?juce::Font::bold:juce::Font::plain)); }
}
using juce::Graphics;

// ---------- Ручка ----------
struct Knob: juce::Slider{
  juce::String lab,unit; juce::StringArray names; float shown=0,hov=0; double shownV=0; bool init=false; float shOff=0;
  Knob(){ setSliderStyle(juce::Slider::RotaryVerticalDrag); setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); setMouseDragSensitivity(320); setVelocityBasedMode(false); }
  void tick(bool sh=true){ if(!init){ init=true; shownV=getMinimum(); }
    float t=(float)valueToProportionOfLength(getValue()); double ts=getValue(); shown+=(t-shown)*.16f; double ov=shownV; shownV+=(ts-shownV)*.2; if(std::abs(ts-shownV)<1e-4) shownV=ts;
    float h=isMouseOverOrDragging()?1.f:0.f; hov+=(h-hov)*.15f; if(sh||std::abs(t-shown)>.0003f||std::abs(h-hov)>.01f||ov!=shownV) repaint(); }
  juce::String valueText() const{
    if(names.size()>0) return names[juce::jlimit(0,names.size()-1,(int)std::round(shownV))];
    if(unit.isEmpty()) return juce::String(shownV*100.0,2);
    if(unit==U("Гц")&&shownV>=1000) return juce::String(shownV/1000.0,2)+"k";
    return juce::String(shownV,2); }
  juce::String unitText() const{ if(names.size()>0) return {}; if(unit.isEmpty()) return "%"; if(unit==U("Гц")&&shownV>=1000) return U("кГц"); return unit; }
  void paint(Graphics& g) override{
    using namespace UI; auto b=getLocalBounds().toFloat(); float d=juce::jmin(b.getWidth(),b.getHeight()-18.f)-8.f;
    juce::Point<float> c(b.getCentreX(),b.getY()+4.f+d/2.f); float ra=d/2.f,cr=ra-9.f;
    const float a0=juce::MathConstants<float>::pi*1.25f,a1=juce::MathConstants<float>::pi*2.75f,ang=a0+shown*(a1-a0);
    auto s1=shim(shOff),s2=shim(shOff+1.6f,1.f,.45f);
    if(hov>.01f){ g.setColour(s1.withAlpha(.12f*hov)); g.fillEllipse(c.x-ra-5,c.y-ra-5,d+10,d+10); }
    juce::Path tr; tr.addCentredArc(c.x,c.y,ra-2,ra-2,0,a0,a1,true);
    g.setColour(edge.withAlpha(.7f)); g.strokePath(tr,juce::PathStrokeType(4,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    juce::Path vp; vp.addCentredArc(c.x,c.y,ra-2,ra-2,0,a0,ang,true);
    g.setColour(s1.withAlpha(.16f+.22f*hov)); g.strokePath(vp,juce::PathStrokeType(9,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setGradientFill(juce::ColourGradient(s1.darker(.4f),c.x-ra,c.y+ra,s2,c.x+ra,c.y-ra,false));
    g.strokePath(vp,juce::PathStrokeType(4,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setColour(juce::Colours::black.withAlpha(.5f)); g.fillEllipse(c.x-cr,c.y-cr+3,cr*2,cr*2);
    g.setGradientFill(juce::ColourGradient(s1.withBrightness(.5f).withSaturation(.8f),c.x-cr*.5f,c.y-cr*.8f,juce::Colour(0xff07140e),c.x+cr*.5f,c.y+cr,true));
    g.fillEllipse(c.x-cr,c.y-cr,cr*2,cr*2);
    g.setColour(s2.withAlpha(.2f+.25f*hov)); g.drawEllipse(c.x-cr,c.y-cr,cr*2,cr*2,1.2f);
    g.setColour(s2); g.drawLine(c.x+std::sin(ang)*(cr*.55f),c.y-std::cos(ang)*(cr*.55f),c.x+std::sin(ang)*(cr-3),c.y-std::cos(ang)*(cr-3),2.4f);
    g.setColour(txt); g.setFont(F(d*.185f,true)); g.drawText(valueText(),juce::Rectangle<float>(c.x-cr,c.y-cr*.42f,cr*2,cr*.62f),juce::Justification::centred);
    g.setColour(mut); g.setFont(F(d*.115f)); g.drawText(unitText(),juce::Rectangle<float>(c.x-cr,c.y+cr*.18f,cr*2,cr*.4f),juce::Justification::centred);
    g.setColour(mut.interpolatedWith(s2,hov)); g.setFont(F(11.f,true)); g.drawText(lab,0,(int)b.getBottom()-17,getWidth(),16,juce::Justification::centred);
  }
};
// ---------- Кнопка ----------
struct Pill: juce::Component{
  juce::String text,sub; bool on=false; float hov=0,onA=0,corner=100.f,fs=13.f,shOff=0; std::function<void()> click;
  void tick(bool sh=true){ float h=isMouseOver()?1.f:0.f; float oh=hov,oa=onA; hov+=(h-hov)*.18f; onA+=((on?1.f:0.f)-onA)*.16f; if(sh||std::abs(oh-hov)>.002f||std::abs(oa-onA)>.002f) repaint(); }
  void paint(Graphics& g) override{
    using namespace UI; auto r=getLocalBounds().toFloat().reduced(2.f); float rad=juce::jmin(r.getHeight()/2.f,corner);
    auto s1=shim(shOff),s2=shim(shOff+2.f,.95f,.6f);
    if(onA>.02f){ g.setColour(s1.withAlpha(.28f*onA)); g.fillRoundedRectangle(r.expanded(2),rad+2); }
    auto bg=panel.interpolatedWith(juce::Colour(0xff17543d),hov*.7f);
    if(onA>.02f) g.setGradientFill(juce::ColourGradient(s1.interpolatedWith(bg,1.f-onA),r.getX(),r.getY(),s2.interpolatedWith(bg,1.f-onA),r.getRight(),r.getBottom(),false));
    else g.setGradientFill(juce::ColourGradient(bg.brighter(.15f),r.getX(),r.getY(),bg.darker(.25f),r.getX(),r.getBottom(),false));
    g.fillRoundedRectangle(r,rad);
    g.setColour(edge.interpolatedWith(s2,juce::jmax(hov*.5f,onA))); g.drawRoundedRectangle(r,rad,1.2f);
    auto tc=onA>.5f?juce::Colour(0xff03150d):txt;
    g.setColour(tc);
    if(sub.isEmpty()){ g.setFont(F(fs,true)); g.drawText(text,getLocalBounds(),juce::Justification::centred); }
    else { g.setFont(F(fs,true)); g.drawText(text,getLocalBounds().withTrimmedBottom(getHeight()/3),juce::Justification::centred); g.setColour(onA>.5f?tc:mut); g.setFont(F(10.5f)); g.drawText(sub,getLocalBounds().withTrimmedTop(getHeight()*5/9),juce::Justification::centred); }
  }
  void mouseUp(const juce::MouseEvent& e) override{ if(contains(e.getPosition())&&click) click(); }
};
inline void tickAll(juce::Component& c,bool sh){ for(auto* ch: c.getChildren()){ if(!ch->isVisible()) continue; if(auto* k=dynamic_cast<Knob*>(ch)) k->tick(sh); else if(auto* p=dynamic_cast<Pill*>(ch)) p->tick(sh); tickAll(*ch,sh); } }
inline juce::String UT(const char* s){ return U(s); }

struct Sec{ juce::String t; int x,y,w; };
inline void drawSecs(Graphics& g,const std::vector<Sec>& secs){ using namespace UI; for(auto& s: secs){ g.setColour(shim(s.x*.01f)); g.setFont(F(12.f,true)); g.drawText(s.t,s.x,s.y,s.w,18,juce::Justification::left); g.setColour(edge); g.drawLine((float)s.x,(float)s.y+20,(float)s.x+s.w,(float)s.y+20,1.f); } }
inline Knob* addKnob(juce::Component& host,VFProcessor& p,std::vector<std::unique_ptr<Knob>>& ks,std::vector<std::unique_ptr<juce::SliderParameterAttachment>>& at,int pi,int x,int y,int size=96){
  auto k=std::make_unique<Knob>(); auto& d=pdefs()[(size_t)pi]; k->lab=U(d.name); k->unit=U(d.unit); k->shOff=x*.004f;
  if(pi==iDelNote) for(auto n: {"1/4","1/8","1/8 пункт.","1/8 триоль","1/16","1/16 пункт."}) k->names.add(U(n));
  if(pi==iDisType) for(auto n: {"Мягкий","Ламповый","Жёсткий","Фолд"}) k->names.add(U(n));
  at.push_back(std::make_unique<juce::SliderParameterAttachment>(*p.apvts.getParameter(d.id),*k,nullptr)); k->setDoubleClickReturnValue(true,d.def);
  k->setBounds(x,y,size,size+26); host.addAndMakeVisible(*k); ks.push_back(std::move(k)); return ks.back().get(); }

// ---------- Пресеты ----------
struct PresetsPage: juce::Component{
  VFProcessor& p; int cat=0; std::vector<std::unique_ptr<Pill>> chips,cards;
  explicit PresetsPage(VFProcessor& pr):p(pr){
    const char* names[]={"ЖАНРЫ","ТИП ГОЛОСА","РУССКИЕ СТИЛИ","ЗАРУБЕЖНЫЕ СТИЛИ"};
    for(int i=0;i<4;++i){ auto c=std::make_unique<Pill>(); c->text=U(names[i]); c->on=i==0; c->click=[this,i]{ setCat(i); }; addAndMakeVisible(*c); chips.push_back(std::move(c)); }
    auto& ps=presets();
    for(int i=0;i<(int)ps.size();++i){ auto c=std::make_unique<Pill>(); c->text=U(ps[(size_t)i].name); c->corner=14.f; c->fs=14.f; c->shOff=i*.3f;
      c->click=[this,i]{ p.applyPreset(i); }; addChildComponent(*c); cards.push_back(std::move(c)); }
    setCat(0); }
  void setCat(int c){ cat=c; for(int i=0;i<4;++i) chips[(size_t)i]->on=i==c; auto& ps=presets();
    for(int i=0;i<(int)ps.size();++i){ bool v=ps[(size_t)i].cat==c; cards[(size_t)i]->setVisible(v); cards[(size_t)i]->setAlpha(0.f); } resized(); }
  void resized() override{ for(int i=0;i<4;++i) chips[(size_t)i]->setBounds(i*196,0,186,36);
    int k=0; auto& ps=presets(); for(int i=0;i<(int)ps.size();++i) if(ps[(size_t)i].cat==cat){ cards[(size_t)i]->setBounds((k%4)*242,60+(k/4)*92,228,76); ++k; } }
  void tickCur(){ auto& ps=presets(); int k=0; for(int i=0;i<(int)ps.size();++i){ auto& c=*cards[(size_t)i]; c.on=(p.curPreset.load()==i);
      if(c.isVisible()&&c.getAlpha()<1.f) c.setAlpha(juce::jmin(1.f,c.getAlpha()+.08f)); (void)k; } }
  void paint(Graphics& g) override{ using namespace UI; g.setColour(mut); g.setFont(F(12.f));
    g.drawFittedText(U("Нажмите на карточку: плагин сразу выставит всю цепочку (чистку, компрессию, тембр, реверб и дилей). Подправьте звук на вкладке «СВЕДЕНИЕ». Пресеты «в стиле…» — приблизительная стилизация общеизвестного звучания, а не точная копия студийной цепочки. Список всех пресетов также доступен в шапке."),0,290,900,60,juce::Justification::topLeft,3); }
};
// ---------- Сведение ----------
struct MixPage: juce::Component{
  VFProcessor& p; std::vector<std::unique_ptr<Knob>> ks; std::vector<std::unique_ptr<juce::SliderParameterAttachment>> at; std::vector<Sec> secs; Pill autoB,riderB;
  explicit MixPage(VFProcessor& pr):p(pr){
    secs={{U("ЧИСТКА"),0,52,384},{U("ДИНАМИКА"),424,52,480},{U("ТЕМБР"),0,206,480},{U("ДИСТОРШН"),520,206,384},{U("РЕВЕРБЕРАЦИЯ"),0,360,288},{U("ДИЛЕЙ"),320,360,384},{U("ВЫХОД"),736,360,192}};
    int y1=74,y2=228,y3=382;
    int a[]={iIn,iHpf,iGate,iDeess}; for(int i=0;i<4;++i) addKnob(*this,p,ks,at,a[i],i*96,y1);
    int b[]={iThr,iRat,iAtk,iRel,iMk}; for(int i=0;i<5;++i) addKnob(*this,p,ks,at,b[i],424+i*96,y1);
    int c[]={iLow,iMud,iPres,iAir,iSat}; for(int i=0;i<5;++i) addKnob(*this,p,ks,at,c[i],i*96,y2);
    int d[]={iDisDrive,iDisType,iDisTone,iDisMix}; for(int i=0;i<4;++i) addKnob(*this,p,ks,at,d[i],520+i*96,y2);
    int e[]={iRevMix,iRevSize,iRevPre}; for(int i=0;i<3;++i) addKnob(*this,p,ks,at,e[i],i*96,y3);
    int f[]={iDelMix,iDelFb,iDelNote,iDuck}; for(int i=0;i<4;++i) addKnob(*this,p,ks,at,f[i],320+i*96,y3);
    int h[]={iOver,iOut}; for(int i=0;i<2;++i) addKnob(*this,p,ks,at,h[i],736+i*96,y3);
    autoB.text=U("АВТО-СВЕДЕНИЕ ГОЛОСА"); autoB.fs=15.f; addAndMakeVisible(autoB); autoB.setBounds(0,4,320,42);
    riderB.text=U("АВТО-УРОВЕНЬ НАД БИТОМ"); riderB.fs=11.f; addAndMakeVisible(riderB); riderB.setBounds(736,508,192,22);
    riderB.click=[this]{ p.setParam(iRider,p.P(iRider)>.5f?0.f:1.f); };
    autoB.click=[this]{ if(p.analyzing.load()) return; p.autoMixPending=true; p.startAnalysis(); }; }
  void tick(){ riderB.on=p.P(iRider)>.5f; }
  void paint(Graphics& g) override{ using namespace UI; drawSecs(g,secs); g.setColour(mut); g.setFont(F(12.f));
    juce::String st=p.analyzing.load()&&p.autoMixPending.load()?U("Слушаю вокал… запустите воспроизведение. ")+juce::String((int)(p.aProgress.load()*100))+"%":U("Нажмите и пропойте / проиграйте вокал 12 секунд: плагин сам выберет пресет, громкость, компрессию и поправки.");
    g.drawFittedText(st,336,2,600,44,juce::Justification::centredLeft,2); }
};
// ---------- Голос ----------
struct VoicePage: juce::Component{
  VFProcessor& p; Pill go,apply,ovM,ovF; Rec rec; bool has=false; Analysis a; float ring=0; int ovr=-1;
  explicit VoicePage(VFProcessor& pr):p(pr){
    go.text=U("АНАЛИЗ ВОКАЛА (12 сек)"); go.fs=15.f; go.click=[this]{ if(p.analyzing.load()) p.stopAnalysis(); else { has=false; apply.setVisible(false); p.autoMixPending=false; p.startAnalysis(); } };
    apply.text=U("ПРИМЕНИТЬ РЕКОМЕНДАЦИЮ"); apply.fs=15.f; apply.click=[this]{ p.applyRec(rec); };
    ovM.text=U("МУЖСКОЙ"); ovF.text=U("ЖЕНСКИЙ"); ovM.click=[this]{ setOvr(ovr==0?-1:0); }; ovF.click=[this]{ setOvr(ovr==1?-1:1); };
    for(auto* c: {&go,&ovM,&ovF}) addAndMakeVisible(*c); addChildComponent(apply); }
  void setOvr(int o){ ovr=o; if(has) rec=VFProcessor::makeRec(a,ovr); }
  void setResult(const Analysis& an){ a=an; rec=VFProcessor::makeRec(a,ovr); has=true; apply.setVisible(true); }
  void resized() override{ go.setBounds(20,300,300,52); apply.setBounds(340,440,320,52); ovM.setBounds(500,244,140,30); ovF.setBounds(648,244,140,30); }
  int fc=0; void tick(){ float t=p.analyzing.load()?p.aProgress.load():(has?1.f:0.f); ring+=(t-ring)*.1f; ovM.on=ovr==0; ovF.on=ovr==1; go.text=p.analyzing.load()?U("ОСТАНОВИТЬ"):U("АНАЛИЗ ВОКАЛА (12 сек)"); if(++fc%3==0||std::abs(t-ring)>.01f) repaint(); }
  void paint(Graphics& g) override{
    using namespace UI; juce::Point<float> c(170,150); float R=100;
    g.setColour(juce::Colour(0xff0a1f14)); g.fillEllipse(c.x-R,c.y-R,R*2,R*2);
    juce::Path tr; tr.addCentredArc(c.x,c.y,R-6,R-6,0,0,juce::MathConstants<float>::twoPi,true); g.setColour(edge); g.strokePath(tr,juce::PathStrokeType(8));
    juce::Path pr; pr.addCentredArc(c.x,c.y,R-6,R-6,0,0,juce::MathConstants<float>::twoPi*juce::jmax(ring,.002f),true);
    g.setColour(shim(0).withAlpha(.25f)); g.strokePath(pr,juce::PathStrokeType(16,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setColour(shim(1.5f,1.f,.45f)); g.strokePath(pr,juce::PathStrokeType(7,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setColour(txt); g.setFont(F(28.f,true)); g.drawText(p.analyzing.load()?juce::String((int)(ring*100))+"%":(has?U("ГОТОВО"):U("ГОЛОС")),juce::Rectangle<float>(c.x-R,c.y-30,R*2,60),juce::Justification::centred);
    g.setColour(mut); g.setFont(F(12.f)); g.drawFittedText(U("1) Нажмите «Анализ»  2) Запустите проект и пропойте или проиграйте вокал  3) Получите рекомендацию. Если пол определён неверно, выберите его вручную справа."),20,370,300,70,juce::Justification::topLeft,5);
    if(!has) return;
    const char* t[]={"ПОЛ И РЕГИСТР","ТЕМБР","ШИПЕНИЕ","ДИНАМИКА","МУТЬ 200–500 Гц","ШУМ В ПАУЗАХ"};
    for(int i=0;i<6;++i){ auto r=juce::Rectangle<float>(340.f+(i%3)*208.f,20.f+(i/3)*104.f,196.f,92.f);
      g.setColour(panel); g.fillRoundedRectangle(r,14); g.setColour(edge); g.drawRoundedRectangle(r,14,1.f);
      g.setColour(mut); g.setFont(F(11.f,true)); g.drawText(U(t[i]),r.withTrimmedTop(10).withHeight(18).reduced(14,0),juce::Justification::left);
      juce::String v=rec.verdict[i]; g.setColour(v.contains(U("сильн"))||v.contains(U("заметн"))||v.contains(U("есть"))||v.contains(U("неуверенно"))?warn:mint); g.setFont(F(16.f,true));
      g.drawFittedText(v,r.toNearestInt().withTrimmedTop(32).reduced(14,4),juce::Justification::topLeft,3); }
    { static const char* nn[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}; auto nt=[&](float f){ int m=(int)std::lround(69+12*std::log2(std::max(f,20.f)/440.f)); return juce::String(nn[((m%12)+12)%12])+juce::String(m/12-1); };
      g.setColour(mut); g.setFont(F(11.f)); juce::String s=a.f0>0?U("Диапазон: ")+nt(a.f0lo)+"–"+nt(a.f0hi)+U(" (центр ")+juce::String(a.f0,0)+U(" Гц)"):juce::String(); if(rec.gender>=0) s+=U("  ·  уверенность ")+juce::String((int)std::round(rec.conf*100))+"%"; g.drawText(s,340,226,420,16,juce::Justification::left); }
    g.setColour(shim(0)); g.setFont(F(12.f,true)); g.drawText(U("РЕКОМЕНДАЦИЯ"),340,248,150,18,juce::Justification::left);
    g.setColour(txt); g.setFont(F(18.f,true)); g.drawText(U("Базовый пресет: ")+U(presets()[(size_t)rec.preset].name),340,274,600,26,juce::Justification::left);
    g.setColour(mut); g.setFont(F(13.f)); for(int i=0;i<rec.notes.size();++i) g.drawFittedText(juce::String(juce::CharPointer_UTF8("\xe2\x80\xa2 "))+rec.notes[i],340,308+i*40,610,38,juce::Justification::topLeft,2);
    if(rec.notes.isEmpty()) g.drawText(U("Вокал в хорошем состоянии: поправок не нужно."),340,308,600,20,juce::Justification::left);
    g.setFont(F(11.f)); g.drawFittedText(U("Пороги анализа ориентировочные: на разном материале результат может отличаться, финал всегда по слуху."),340,500,600,28,juce::Justification::topLeft,2);
  }
};
// ---------- Калькулятор ----------
struct CalcPage: juce::Component{
  VFProcessor& p; std::vector<std::unique_ptr<Knob>> ks; std::vector<std::unique_ptr<juce::SliderParameterAttachment>> at; Knob *bpmK,*fbK;
  Pill autoB,subD,subR; std::vector<std::unique_ptr<Pill>> chL,chR; int sub=0,nL=3,nR=3;
  explicit CalcPage(VFProcessor& pr):p(pr){
    bpmK=addKnob(*this,p,ks,at,iBpm,0,0,104); bpmK->lab=U("ТЕМП"); bpmK->onDragStart=[this]{ p.setParam(iBpmAuto,0.f); };
    fbK=addKnob(*this,p,ks,at,iDelFb,720,0,104); fbK->lab=U("ОБРАТНАЯ СВЯЗЬ");
    autoB.text=U("ТЕМП ИЗ ПРОЕКТА"); autoB.fs=12.f; autoB.click=[this]{ p.setParam(iBpmAuto,p.P(iBpmAuto)>.5f?0.f:1.f); }; addAndMakeVisible(autoB);
    subD.text=U("ДИЛЕЙ · Valhalla Delay"); subR.text=U("РЕВЕРБЕРАЦИЯ · Valhalla VintageVerb"); subD.fs=subR.fs=12.f; subD.on=true;
    subD.click=[this]{ setSub(0); }; subR.click=[this]{ setSub(1); }; addAndMakeVisible(subD); addAndMakeVisible(subR);
    const char* n[]={"1/4","1/8","1/8д","1/8т","1/16","1/16д"};
    for(int i=0;i<6;++i){ auto a=std::make_unique<Pill>(); a->text=U(n[i]); a->fs=12.f; a->click=[this,i]{ nL=i; }; addAndMakeVisible(*a); chL.push_back(std::move(a));
      auto b=std::make_unique<Pill>(); b->text=U(n[i]); b->fs=12.f; b->click=[this,i]{ nR=i; }; addAndMakeVisible(*b); chR.push_back(std::move(b)); }
    resized(); }
  void setSub(int s){ sub=s; subD.on=s==0; subR.on=s==1; for(auto& c: chL) c->setVisible(s==0); for(auto& c: chR) c->setVisible(s==0); fbK->setVisible(s==0); resized(); }
  void resized() override{ autoB.setBounds(124,18,200,34); subD.setBounds(124,60,230,34); subR.setBounds(362,60,300,34);
    for(int i=0;i<6;++i){ chL[(size_t)i]->setBounds(470+i*62,188,58,28); chR[(size_t)i]->setBounds(470+i*62,252,58,28); } }
  void tick(){ autoB.on=p.P(iBpmAuto)>.5f; for(int i=0;i<6;++i){ chL[(size_t)i]->on=i==nL; chR[(size_t)i]->on=i==nR; }
    float h=p.hostBpm.load(); if(p.P(iBpmAuto)>.5f&&h>20.f&&std::abs(p.P(iBpm)-h)>.01f) p.setParam(iBpm,h); }
  void paint(Graphics& g) override{
    using namespace UI; float bpm=p.currentBpm(),b=60000.f/bpm; auto T=[&](const juce::String& s,int x,int y,int w,float sz,bool bold,juce::Colour c,int j=juce::Justification::left){ g.setColour(c); g.setFont(F(sz,bold)); g.drawText(s,x,y,w,(int)sz+8,j); };
    T(juce::String(bpm,2)+U(" уд/мин"),340,10,300,30,true,txt); T(U("Четвертная нота = ")+juce::String(b,2)+U(" мс  ·  такт 4/4 = ")+juce::String(b*4/1000.f,2)+U(" с"),340,100,500,13,false,mut);
    T(p.P(iBpmAuto)>.5f?(p.hostBpm.load()>20.f?U("Темп берётся из проекта FL Studio"):U("Темп проекта не получен: используйте ручку «Темп»")):U("Ручной режим: темп задаёт ручка слева"),340,44,380,13,false,mut);
    const char* nn[]={"1/1","1/2","1/4","1/8","1/16","1/32","1/64"}; float mu[]={4,2,1,.5f,.25f,.125f,.0625f};
    if(sub==0){
      T(U("ВРЕМЯ ДИЛЕЯ, мс"),0,140,300,12,true,shim(0)); const char* hd[]={"длительность","прямая","пунктирная","триоль"};
      for(int c=0;c<4;++c) T(U(hd[c]),c*112,164,112,11,true,mut);
      for(int r=0;r<7;++r){ T(U(nn[r]),0,188+r*30,100,14,true,txt); float v[3]={b*mu[r],b*mu[r]*1.5f,b*mu[r]*2.f/3.f}; for(int c=0;c<3;++c) T(juce::String(v[c],2),(c+1)*112,188+r*30,112,14,false,txt); }
      T(U("ДЛЯ Valhalla Delay"),470,140,300,12,true,shim(1));
      T(U("Левый канал (DelayL)"),470,164,200,11,true,mut); T(U("Правый канал (DelayR)"),470,228,200,11,true,mut);
      static const float NM[6]={1.f,.5f,.75f,.3333f,.25f,.375f}; float tL=b*NM[nL],tR=b*NM[nR]; float fb=p.P(iDelFb); int rep=fb<=0?1:(int)std::ceil(std::log(.001f)/std::log(fb));
      T(U("Левый: ")+juce::String(tL,2)+U(" мс     Правый: ")+juce::String(tR,2)+U(" мс"),470,292,440,15,true,mint);
      T(U("Повторов до −60 дБ: ")+juce::String(rep)+U("   ·   хвост ≈ ")+juce::String(rep*std::max(tL,tR)/1000.f,2)+U(" с"),470,318,440,13,false,txt);
      T(U("Введите эти значения в Valhalla Delay (или выберите те же ноты в режиме синхронизации). «д» — пунктирная, «т» — триоль."),470,346,440,40,false,mut);
    } else {
      T(U("ПРЕДЗАДЕРЖКА (PreDelay), мс"),0,140,330,12,true,shim(0)); const char* pn[]={"1/128","1/64","1/32","1/16","1/8"}; float pv[]={b/32,b/16,b/8,b/4,b/2};
      const char* pd[]={"плотный звук","почти слитно","универсально","заметное разделение","вокал отдельно от хвоста"};
      for(int r=0;r<5;++r){ T(U(pn[r]),0,166+r*30,90,14,true,txt); T(juce::String(pv[r],2),90,166+r*30,100,14,false,mint); T(U(pd[r]),190,166+r*30,260,12,false,mut); }
      T(U("ЗАТУХАНИЕ (Decay), с"),480,140,330,12,true,shim(1)); const char* dn[]={"1 доля","2 доли","1 такт","2 такта","4 такта"}; float dv[]={b/1000,b*2/1000,b*4/1000,b*8/1000,b*16/1000};
      const char* dd[]={"малая комната","комната / плита","зал","большой зал","собор / эмбиент"};
      for(int r=0;r<5;++r){ T(U(dn[r]),480,166+r*30,100,14,true,txt); T(juce::String(dv[r],2),580,166+r*30,90,14,false,mint); T(U(dd[r]),670,166+r*30,260,12,false,mut); }
      T(U("Рекомендация для этого темпа"),0,350,400,12,true,shim(2)); float dec=bpm<90?b*4/1000.f:bpm<130?b*2/1000.f:b/1000.f*3.f;
      T(U("Decay ≈ ")+juce::String(dec,2)+U(" с, PreDelay ≈ ")+juce::String(b/8,2)+U(" мс (1/32)."),0,374,600,15,true,txt);
      T(U("Хвост, кратный темпу, «дышит» вместе с битом и не мутит следующую фразу. Для быстрых треков берите короче, для медленных длиннее. Значения вводятся в Valhalla VintageVerb: PreDelay и Decay."),0,402,880,50,false,mut); }
  }
};
// ---------- Выравнивание дубля ----------
struct AlignPage: juce::Component{
  VFProcessor& p; std::vector<std::unique_ptr<Knob>> ks; std::vector<std::unique_ptr<juce::SliderParameterAttachment>> at; Pill rec,on; float scan=0; int fc=0;
  explicit AlignPage(VFProcessor& pr):p(pr){
    addKnob(*this,p,ks,at,iAlAmt,816,20,104); rec.text=U("● ЗАПИСЬ"); rec.fs=15.f; on.text=U("ВЫРАВНИВАНИЕ ВКЛ"); on.fs=14.f;
    rec.click=[this]{ if(p.alRec.load()){ p.alStopAnalyze(); } else p.alStartRecord(); }; on.click=[this]{ p.setParam(iAlOn,p.P(iAlOn)>.5f?0.f:1.f); };
    addAndMakeVisible(rec); addAndMakeVisible(on); rec.setBounds(0,150,230,46); on.setBounds(250,150,230,46); }
  void tick(){ rec.text=p.alRec.load()?U("■ СТОП И АНАЛИЗ"):U("● ЗАПИСЬ"); rec.on=p.alRec.load(); on.on=p.P(iAlOn)>.5f; scan=std::fmod(scan+.004f,1.f); if(isShowing()&&++fc%3==0) repaint(); }
  void paint(Graphics& g) override{ using namespace UI;
    g.setColour(shim(0)); g.setFont(F(12.f,true)); g.drawText(U("ВЫРАВНИВАНИЕ ДУБЛЯ ПО ЛИД-ВОКАЛУ"),0,0,500,18,juce::Justification::left);
    g.setColour(mut); g.setFont(F(13.f)); g.drawFittedText(U("1) Вставьте плагин на дорожку ДУБЛЯ, а лид-вокал подайте на вход сайдчейн.   2) Нажмите «Запись» и проиграйте проект один раз (весь фрагмент).   3) Нажмите «Стоп и анализ».   4) Включите «Выравнивание»: дубль подтянется к лиду по времени. Ручка «Сила» задаёт долю коррекции."),0,22,780,70,juce::Justification::topLeft,4);
    g.drawFittedText(p.alRec.load()?U("Идёт запись: ")+juce::String(p.alSeconds.load(),1)+U(" с"):(p.alReady.load()?U("Готово. Средний сдвиг дубля относительно лида: ")+juce::String(p.alMeanLag.load(),1)+U(" мс. Задержка плагина ≈ 250 мс (хост компенсирует автоматически)."):U("Анализ ещё не выполнен.")),0,100,780,40,juce::Justification::topLeft,2);
    auto r=juce::Rectangle<float>(0,220,930,290); g.setColour(panel); g.fillRoundedRectangle(r,14); g.setColour(edge); g.drawRoundedRectangle(r,14,1.f);
    g.setColour(mut); g.setFont(F(11.f)); g.drawText(U("Сдвиг дубля относительно лида, мс (выше нуля = дубль опаздывает)"),20,226,600,16,juce::Justification::left);
    float y0=r.getCentreY()+8; g.setColour(edge); g.drawLine(r.getX()+10,y0,r.getRight()-10,y0,1.f);
    auto& cv=p.al.curve; if(!cv.empty()){ juce::Path path; for(size_t i=0;i<cv.size();++i){ float x=r.getX()+10+(r.getWidth()-20)*(float)i/(float)std::max<size_t>(1,cv.size()-1),y=y0-cv[i]*0.7f; if(i==0) path.startNewSubPath(x,y); else path.lineTo(x,y); }
      g.setColour(shim(0).withAlpha(.25f)); g.strokePath(path,juce::PathStrokeType(7)); g.setColour(shim(1.5f,1.f,.45f)); g.strokePath(path,juce::PathStrokeType(2.4f));
      float sx=r.getX()+10+(r.getWidth()-20)*scan; g.setColour(mint.withAlpha(.3f)); g.drawLine(sx,r.getY()+30,sx,r.getBottom()-10,1.f); } }
};
// ---------- Вырез бита ----------
struct CarvePage: juce::Component{
  VFProcessor& p; std::vector<std::unique_ptr<Knob>> ks; std::vector<std::unique_ptr<juce::SliderParameterAttachment>> at; float bars[32]{};
  explicit CarvePage(VFProcessor& pr):p(pr){ int a[]={iCvAmt,iCvMax,iCvLo,iCvHi,iCvSens,iCvAtk,iCvRel,iCvSharp}; for(int i=0;i<8;++i) addKnob(*this,p,ks,at,a[i],i*112,200,104); }
  void tick(){ for(int b=0;b<32;++b) bars[b]+=(p.cvBands[(size_t)b].load()-bars[b])*.25f; if(isShowing()) repaint(); }
  void paint(Graphics& g) override{ using namespace UI;
    g.setColour(shim(0)); g.setFont(F(12.f,true)); g.drawText(U("АВТО-ВЫРЕЗ БИТА ПОД ВОКАЛ (как Trackspacer, с расширенной настройкой)"),0,0,700,18,juce::Justification::left);
    auto r=juce::Rectangle<float>(0,24,930,150); g.setColour(panel); g.fillRoundedRectangle(r,14); g.setColour(edge); g.drawRoundedRectangle(r,14,1.f);
    for(int b=0;b<32;++b){ float h=juce::jlimit(0.f,1.f,bars[b]/18.f)*(r.getHeight()-30); float x=r.getX()+16+b*(r.getWidth()-32)/32.f; auto c=shim(b*.2f);
      g.setColour(c.withAlpha(.25f)); g.fillRoundedRectangle(x,r.getY()+10,(r.getWidth()-32)/32.f-4,h,3); g.setColour(c); g.fillRoundedRectangle(x,r.getY()+10,(r.getWidth()-32)/32.f-4,juce::jmax(2.f,h),3); }
    g.setColour(mut); g.setFont(F(10.5f)); g.drawText(U("полосы спектра (40 Гц → 18 кГц), столбики: на сколько дБ плагин вырезает бит"),16,r.getBottom()-18,700,14,juce::Justification::left);
    g.setFont(F(13.f)); g.drawFittedText(U("Как использовать: 1) Вставьте плагин на дорожку БИТА (или шину музыки). 2) Вверху справа выберите режим «БИТ». 3) Подайте вокал на вход сайдчейн этого плагина. 4) Подберите «Количество» и «Макс. вырез»: там, где поёт вокал, бит уступает ему место. «От / До частоты» ограничивают область выреза, «Чувствительность» — порог реакции на вокал, «Резкость» — насколько точно вырезаются узкие полосы."),0,340,930,110,juce::Justification::topLeft,6); }
};
// ---------- Помощь ----------
struct HelpPage: juce::Component{
  juce::TextEditor te;
  HelpPage(){
    te.setMultiLine(true,true); te.setReadOnly(true); te.setScrollbarsShown(true); te.setCaretVisible(false);
    te.setColour(juce::TextEditor::backgroundColourId,juce::Colours::transparentBlack); te.setColour(juce::TextEditor::outlineColourId,juce::Colours::transparentBlack);
    te.setColour(juce::TextEditor::focusedOutlineColourId,juce::Colours::transparentBlack); te.setColour(juce::TextEditor::textColourId,UI::txt);
    te.setFont(UI::F(15.f)); te.setText(
      U(R"(БЫСТРЫЙ СТАРТ (1 минута)
1. Вставьте плагин на дорожку с вокалом в микшере FL Studio.
2. Нажмите «СВЕДЕНИЕ» → «АВТО-СВЕДЕНИЕ ГОЛОСА», запустите проект и пропойте или проиграйте вокал 12 секунд. Плагин сам выберет пресет, выставит громкость, компрессию и поправки.
3. Или выберите пресет вручную: вкладка «ПРЕСЕТЫ» или кнопка «СПИСОК» в шапке (жанры, типы голоса, стили артистов).
4. Подправьте ручками на вкладке «СВЕДЕНИЕ» и сравните с исходным звуком (включайте и выключайте плагин).

ЦЕПОЧКА ОБРАБОТКИ
Вход → выравнивание дубля (по желанию) → фильтр низких → шумодав → де-эссер → компрессор → насыщение → дисторшн → эквалайзер (тепло, муть, присутствие, воздух) → реверберация и дилей (с прижимом под вокал) → лимитер -1 дБ.

ВКЛАДКА «СВЕДЕНИЕ»
ЧИСТКА: вход, фильтр низких частот, шумодав (-80 = выключен), де-эссер.
ДИНАМИКА: порог, степень, атака, спад и усиление компрессора. Ориентир: сжатие 3–6 дБ на самых громких местах.
ТЕМБР: тепло (120 Гц), муть (280 Гц), присутствие (3.5 кГц), воздух (11 кГц) и лёгкое насыщение.
ДИСТОРШН: драйв, тип (мягкий, ламповый, жёсткий, фолд), тон (срез верха) и микс. Драйв 0 — выключено. Пресеты дисторшн не включают.
РЕВЕРБЕРАЦИЯ и ДИЛЕЙ: количество, размер, предзадержка, повторы и нота дилея (по темпу проекта). «Прижим» убирает эффекты, пока поёт вокал.
Двойной клик по ручке сбрасывает значение. Колесо мыши меняет значение, Shift — точнее.

ВКЛАДКА «ГОЛОС»
Анализ определяет пол и регистр (по высоте голоса и формантам), яркость, шипение, динамику, муть и шум, и предлагает пресет с поправками. Если пол определён неверно (например, высокий тенор принят за женский голос), выберите «МУЖСКОЙ» или «ЖЕНСКИЙ» вручную. Пороги ориентировочные.

КАЛЬКУЛЯТОР
Считает время дилея (Valhalla Delay) и предзадержку с затуханием реверберации (Valhalla VintageVerb) под темп. Темп берётся из проекта, а при вращении ручки «Темп» переключается на ручной.

ВЫРАВНИВАНИЕ ДУБЛЯ
Подтягивает дубль к лид-вокалу по времени (как в Revoice Pro, но только по времени, без правки высоты тона). Плагин ставится на дорожку дубля, лид подаётся в сайдчейн. Нажмите «Запись», проиграйте фрагмент один раз, «Стоп и анализ», затем включите «Выравнивание». Для такой работы плагин сообщает хосту задержку около 250 мс.

ВЫРЕЗ БИТА (режим «БИТ»)
Как Trackspacer: плагин ставится на бит, вокал подаётся в сайдчейн. В тех частотах, где поёт вокал, бит автоматически вырезается, и вокал читается без повышения громкости. Режим переключается вверху справа.

АВТО-УРОВЕНЬ НАД БИТОМ
На вкладке «СВЕДЕНИЕ» кнопка держит вокал на нужное число дБ выше бита, если бит подан на сайдчейн.

ГДЕ НАЗНАЧАЕТСЯ САЙДЧЕЙН
В FL Studio вход сайдчейн сторонних плагинов назначается в настройках обёртки плагина. Если не получается, плагин работает и без него.

СОВЕТЫ НАЧИНАЮЩИМ
• Вокал должен приходить на плагин без клиппинга: пики не выше -6 дБ.
• Сначала пресет или авто-сведение, потом реверберация и дилей.
• Если вокал «лезет» вперёд, уменьшите присутствие; если тусклый, добавьте воздух.
• Пресеты «в стиле…» дают направление, а не точную копию.
• Всегда сравнивайте на одной громкости.)"));
    addAndMakeVisible(te); }
  void resized() override{ te.setBounds(getLocalBounds()); }
};

struct VFLook: juce::LookAndFeel_V4{
  VFLook(){ using namespace UI; setColour(juce::PopupMenu::backgroundColourId,panel); setColour(juce::PopupMenu::textColourId,txt); setColour(juce::PopupMenu::highlightedBackgroundColourId,juce::Colour(0xff1b6b4a));
    setColour(juce::PopupMenu::highlightedTextColourId,juce::Colours::white); setColour(juce::PopupMenu::headerTextColourId,em); setColour(juce::ScrollBar::thumbColourId,edge); }
};

// ---------- Редактор ----------
class VFEditor: public juce::AudioProcessorEditor, private juce::Timer{
public:
  explicit VFEditor(VFProcessor& pr): AudioProcessorEditor(&pr),p(pr),presetsPg(pr),mixPg(pr),voicePg(pr),calcPg(pr),alignPg(pr),carvePg(pr){
    setLookAndFeel(&look);
    const char* tn[]={"ПРЕСЕТЫ","СВЕДЕНИЕ","ГОЛОС","КАЛЬКУЛЯТОР","ВЫРАВНИВАНИЕ","ВЫРЕЗ БИТА","ПОМОЩЬ"};
    juce::Component* pages[]={&presetsPg,&mixPg,&voicePg,&calcPg,&alignPg,&carvePg,&helpPg};
    for(int i=0;i<7;++i){ pg[i]=pages[i]; addChildComponent(*pg[i]); auto t=std::make_unique<Pill>(); t->text=U(tn[i]); t->fs=12.f; t->shOff=i*.5f; t->click=[this,i]{ showTab(i); }; addAndMakeVisible(*t); tabs.push_back(std::move(t)); }
    prevB.text=juce::String(juce::CharPointer_UTF8("\xe2\x97\x80")); nextB.text=juce::String(juce::CharPointer_UTF8("\xe2\x96\xb6")); prevB.click=[this]{ step(-1); }; nextB.click=[this]{ step(1); };
    nameB.corner=18.f; nameB.fs=14.f; nameB.click=[this]{ showMenu(); }; listB.text=U("СПИСОК ▾"); listB.fs=12.f; listB.click=[this]{ showMenu(); };
    modeV.text=U("ВОКАЛ"); modeB.text=U("БИТ"); modeV.fs=modeB.fs=13.f; modeV.click=[this]{ p.setParam(iMode,0.f); }; modeB.click=[this]{ p.setParam(iMode,1.f); };
    for(auto* c: {&prevB,&nextB,&nameB,&listB,&modeV,&modeB}) addAndMakeVisible(*c);
    pg[0]->setVisible(true); tabs[0]->on=true; setSize(1000,700); layoutAll(); startTimerHz(60); }
  ~VFEditor() override{ stopTimer(); setLookAndFeel(nullptr); }
  VFProcessor& p; PresetsPage presetsPg; MixPage mixPg; VoicePage voicePg; CalcPage calcPg; AlignPage alignPg; CarvePage carvePg; HelpPage helpPg;
  juce::Component* pg[7]; std::vector<std::unique_ptr<Pill>> tabs; Pill prevB,nextB,nameB,listB,modeV,modeB; VFLook look;
  int cur=0,prevTab=-1,dir=1; float tabT=1.f,phase=0,mIn=0,mOut=0,mGr=0,flash=0; int frame=0;
  juce::Rectangle<int> content{20,152,960,540};
  void layoutAll(){ if(tabs.size()<7) return; for(int i=0;i<7;++i) tabs[(size_t)i]->setBounds(24+i*136,104,130,34);
    prevB.setBounds(268,20,36,36); nameB.setBounds(308,20,224,36); nextB.setBounds(536,20,36,36); listB.setBounds(576,20,90,36); modeV.setBounds(684,18,96,40); modeB.setBounds(784,18,96,40);
    for(int i=0;i<7;++i) if(pg[i]->isVisible()&&(i==cur&&tabT>=1.f)) pg[i]->setBounds(content); }
  void step(int d){ int n=(int)presets().size(); int c=p.curPreset.load(); c=c<0?(d>0?0:n-1):(c+d+n)%n; p.applyPreset(c); flash=1.f; }
  void showMenu(){ juce::PopupMenu m; const char* cats[]={"ЖАНРЫ","ТИП ГОЛОСА","РУССКИЕ СТИЛИ","ЗАРУБЕЖНЫЕ СТИЛИ"}; auto& ps=presets();
    for(int c=0;c<4;++c){ m.addSectionHeader(U(cats[c])); for(int i=0;i<(int)ps.size();++i) if(ps[(size_t)i].cat==c) m.addItem(i+1,U(ps[(size_t)i].name),true,p.curPreset.load()==i); }
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&nameB).withMinimumWidth(240).withMaximumNumColumns(1),[this](int r){ if(r>0){ p.applyPreset(r-1); flash=1.f; } }); }
  void showTab(int i){
    if(i==cur&&tabT>=1.f) return; if(prevTab>=0&&tabT<1.f){ pg[prevTab]->setVisible(false); }
    prevTab=cur; dir=i>cur?1:-1; cur=i; tabT=0.f; for(int k=0;k<7;++k) tabs[(size_t)k]->on=k==i;
    pg[cur]->setBounds(content.translated(60*dir,0)); pg[cur]->setAlpha(0.f); pg[cur]->setVisible(true); pg[cur]->toFront(false); }
  void timerCallback() override{
    phase+=.011f; UI::gPhase=phase; flash*=.92f; ++frame;
    if(tabT<1.f){ tabT=juce::jmin(1.f,tabT+.065f); float e=1.f-std::pow(1.f-tabT,3.f);
      pg[cur]->setBounds(content.translated((int)((1.f-e)*60*dir),0)); pg[cur]->setAlpha(e);
      if(prevTab>=0){ pg[prevTab]->setBounds(content.translated((int)(-e*60*dir),0)); pg[prevTab]->setAlpha(1.f-e); if(tabT>=1.f){ pg[prevTab]->setVisible(false); pg[prevTab]->setAlpha(1.f); prevTab=-1; } }
      if(tabT>=1.f){ pg[cur]->setBounds(content); pg[cur]->setAlpha(1.f); } }
    bool beat=p.P(iMode)>.5f; modeV.on=!beat; modeB.on=beat; int ci=p.curPreset.load(); nameB.text=ci>=0?U(presets()[(size_t)ci].name):U("— выберите пресет —");
    presetsPg.tickCur(); mixPg.tick(); voicePg.tick(); calcPg.tick(); alignPg.tick(); carvePg.tick();
    if(p.resultReady.exchange(false)){ auto a=p.result; voicePg.setResult(a); if(p.autoMixPending.exchange(false)) p.applyAutoMix(a,VFProcessor::makeRec(a,voicePg.ovr)); }
    auto sm=[](float& m,float db,float lo){ float t=juce::jlimit(0.f,1.f,(db-lo)/-lo); m+=(t-m)*.35f; };
    sm(mIn,p.inDb.load(),-60.f); sm(mOut,p.outDb.load(),-60.f); mGr+=(juce::jlimit(0.f,1.f,p.grDb.load()/18.f)-mGr)*.3f;
    bool sh=(frame%4==0); tickAll(*this,sh); if(sh||tabT<1.f) repaint(); }
  void paint(Graphics& g) override{
    using namespace UI; auto b=getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(bg1,0,0,bg0,0,b.getHeight(),false)); g.fillAll();
    for(int k=0;k<3;++k){ float ph=phase*(.7f+.3f*k)+k*2.1f; float gx=b.getWidth()*(.5f+.42f*std::sin(ph)),gy=b.getHeight()*(.35f+.3f*std::cos(ph*.8f)); auto c=shim(k*1.7f,.85f);
      g.setGradientFill(juce::ColourGradient(c.withAlpha(.13f),gx,gy,c.withAlpha(0.f),gx+420.f,gy+300.f,true)); g.fillAll(); }
    g.setColour(shim(0).withAlpha(.4f)); g.fillRect(0.f,148.f,b.getWidth(),1.f);
    g.setColour(mut); g.setFont(F(11.f,true)); float x=24; for(auto ch: juce::String("M U S I C")){ g.drawText(juce::String::charToString(ch),(int)x,16,14,14,juce::Justification::left); x+=8.f; }
    g.setColour(txt); g.setFont(F(26.f,true)); g.drawText("VOCAL",24,32,120,32,juce::Justification::left); g.setColour(shim(0)); g.drawText("FORGE",108,32,130,32,juce::Justification::left);
    g.setColour(mut); g.setFont(F(11.f)); g.drawText(U("студия вокала в один клик"),24,66,230,16,juce::Justification::left);
    bool beat=p.P(iMode)>.5f; bool sc=p.sideActive.load(); g.setColour(sc?mint:mut); g.setFont(F(11.5f));
    g.drawText(beat?(sc?U("● Режим «БИТ»: вокал подан на сайдчейн, вырез работает"):U("○ Режим «БИТ»: подайте вокал на вход сайдчейн")):(sc?U("● Бит подан на сайдчейн: доступен авто-уровень"):U("Режим «ВОКАЛ»: полная цепочка сведения")),268,66,420,16,juce::Justification::left);
    g.drawText(U("Темп: ")+juce::String(p.currentBpm(),2)+(p.hostBpm.load()>20.f&&p.P(iBpmAuto)>.5f?U(" уд/мин (проект)"):U(" уд/мин"))+(curLatencyText()),268,82,420,16,juce::Justification::left);
    const char* ml[]={"IN","OUT","GR"}; float mv[]={mIn,mOut,mGr};
    for(int i=0;i<3;++i){ float mx=906.f+i*28.f; auto r=juce::Rectangle<float>(mx,18.f,16.f,64.f); g.setColour(juce::Colour(0xff0a1a13)); g.fillRoundedRectangle(r,4);
      float h=r.getHeight()*juce::jlimit(0.f,1.f,mv[i]); auto f=juce::Rectangle<float>(r.getX(),r.getBottom()-h,r.getWidth(),h);
      g.setGradientFill(juce::ColourGradient(i==2?warn:shim(i),0,r.getY(),shim(i+1.f).darker(.5f),0,r.getBottom(),false)); g.fillRoundedRectangle(f,4);
      g.setColour(mut); g.setFont(F(9.5f,true)); g.drawText(ml[i],(int)mx-6,84,28,12,juce::Justification::centred); }
  }
  juce::String curLatencyText() const{ int l=p.getLatencySamples(); return l>0?U("  ·  задержка ")+juce::String(l*1000.0/std::max(1.0,p.getSampleRate()),0)+U(" мс"):juce::String(); }
  void resized() override{ layoutAll(); }
};
