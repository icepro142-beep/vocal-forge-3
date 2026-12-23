#pragma once
#include "PluginProcessor.h"
#include <functional>

namespace UI{
  const juce::Colour bg0(0xff010504),bg1(0xff04120c),panel(0xff081b12),edge(0xff17402f),em(0xff139e66),mint(0xff7fe3b8),txt(0xffd4ebe0),mut(0xff5f8f78),warn(0xffe0b040),bad(0xffd95555);
  inline float gPhase=0.f;
  inline juce::Colour shim(float off,float b=.9f,float s=.78f){ float h=.405f+.07f*std::sin(gPhase+off)+.02f*std::sin(gPhase*.53f+off*2.1f); return juce::Colour::fromHSV(h,juce::jmin(1.f,s+.12f),b*.74f,1.f); }
  inline juce::Font F(float h,bool b=false){ return juce::Font(juce::FontOptions(h,b?juce::Font::bold:juce::Font::plain)); }
}
using juce::Graphics;

// ---------- Ручка ----------
struct Knob: juce::Slider{
  juce::String lab,unit; juce::StringArray names; float shown=0,hov=0; double shownV=0; bool init=false; float shOff=0;
  std::unique_ptr<juce::TextEditor> ed; bool dragged=false; juce::Point<int> down; int tok=0;
  void mouseDown(const juce::MouseEvent& e) override{ dragged=false; down=e.getPosition(); Slider::mouseDown(e); }
  void mouseDrag(const juce::MouseEvent& e) override{ if(e.getPosition().getDistanceFrom(down)>3) dragged=true; Slider::mouseDrag(e); }
  void mouseUp(const juce::MouseEvent& e) override{ Slider::mouseUp(e); if(!dragged&&names.isEmpty()&&e.getNumberOfClicks()==1){ int t=++tok; juce::Component::SafePointer<Knob> sp(this); juce::Timer::callAfterDelay(380,[sp,t]{ if(sp&&sp->tok==t) sp->openEditor(); }); } }
  void mouseDoubleClick(const juce::MouseEvent& e) override{ ++tok; closeEditor(); Slider::mouseDoubleClick(e); }
  void closeEditor(){ if(!ed) return; juce::Component::SafePointer<Knob> sp(this); juce::MessageManager::callAsync([sp]{ if(sp) sp->ed.reset(); }); }
  void openEditor(){ if(ed||!isShowing()) return; ed=std::make_unique<juce::TextEditor>(); auto b=getLocalBounds(); int w=70; ed->setBounds(b.getCentreX()-w/2,(int)(b.getHeight()*.36f),w,24); ed->setJustification(juce::Justification::centred); ed->setFont(UI::F(14.f,true));
    ed->setColour(juce::TextEditor::backgroundColourId,UI::bg0); ed->setColour(juce::TextEditor::textColourId,UI::txt); ed->setColour(juce::TextEditor::outlineColourId,UI::shim(0)); ed->setColour(juce::TextEditor::focusedOutlineColourId,UI::mint); ed->setColour(juce::CaretComponent::caretColourId,UI::mint);
    ed->setText(unit.isEmpty()?juce::String(getValue()*100.0,2):juce::String(getValue(),2)); addAndMakeVisible(*ed); ed->selectAll(); ed->grabKeyboardFocus();
    ed->onReturnKey=[this]{ auto t=ed->getText().trim().toLowerCase(); double v=t.getDoubleValue(); if(t.endsWithChar('k')) v*=1000.0; if(unit.isEmpty()) v/=100.0; setValue(juce::jlimit(getMinimum(),getMaximum(),v),juce::sendNotificationSync); closeEditor(); };
    ed->onEscapeKey=[this]{ closeEditor(); }; ed->onFocusLost=[this]{ closeEditor(); }; }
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
    secs={{U("ЧИСТКА"),0,52,384},{U("ДИНАМИКА"),424,52,480},{U("ТЕМБР"),0,206,480},{U("ДИСТОРШН"),520,206,384},{U("РЕВЕРБЕРАЦИЯ"),0,360,352},{U("ДИЛЕЙ"),376,360,352},{U("ВЫХОД"),752,360,176}};
    int y1=74,y2=228,y3=382;
    int a[]={iIn,iHpf,iGate,iDeess}; for(int i=0;i<4;++i) addKnob(*this,p,ks,at,a[i],i*96,y1);
    int b[]={iThr,iRat,iAtk,iRel,iMk}; for(int i=0;i<5;++i) addKnob(*this,p,ks,at,b[i],424+i*96,y1);
    int c[]={iLow,iMud,iPres,iAir,iSat}; for(int i=0;i<5;++i) addKnob(*this,p,ks,at,c[i],i*96,y2);
    int d[]={iDisDrive,iDisType,iDisTone,iDisMix}; for(int i=0;i<4;++i) addKnob(*this,p,ks,at,d[i],520+i*96,y2);
    int e[]={iRevMix,iRevSize,iRevDecay,iRevPre}; for(int i=0;i<4;++i) addKnob(*this,p,ks,at,e[i],i*88,y3,88);
    int f[]={iDelMix,iDelFb,iDelNote,iDuck}; for(int i=0;i<4;++i) addKnob(*this,p,ks,at,f[i],376+i*88,y3,88);
    int h[]={iOver,iOut}; for(int i=0;i<2;++i) addKnob(*this,p,ks,at,h[i],752+i*88,y3,88);
    autoB.text=U("АВТО-СВЕДЕНИЕ ГОЛОСА"); autoB.fs=15.f; addAndMakeVisible(autoB); autoB.setBounds(0,4,320,42);
    riderB.text=U("АВТО-УРОВЕНЬ НАД БИТОМ"); riderB.fs=11.f; addAndMakeVisible(riderB); riderB.setBounds(752,508,176,22);
    riderB.click=[this]{ p.setParam(iRider,p.P(iRider)>.5f?0.f:1.f); };
    autoB.click=[this]{ if(p.analyzing.load()) return; p.autoMixPending=true; p.startAnalysis(); }; }
  void tick(){ riderB.on=p.P(iRider)>.5f; }
  void paint(Graphics& g) override{ using namespace UI; drawSecs(g,secs); g.setColour(mut); g.setFont(F(12.f));
    juce::String st=p.analyzing.load()&&p.autoMixPending.load()?U("Слушаю вокал… запустите воспроизведение. ")+juce::String((int)(p.aProgress.load()*100))+"%":U("Нажмите и пропойте / проиграйте вокал 12 секунд: плагин сам выберет пресет, громкость, компрессию и поправки.");
    g.drawFittedText(st,336,2,600,44,juce::Justification::centredLeft,2); }
};
// ---------- Голос ----------
struct VoicePage: juce::Component{
  VFProcessor& p; Pill go,apply,ovM,ovF,roleB[3]; Rec rec; bool has=false; Analysis a; float ring=0; int ovr=-1;
  explicit VoicePage(VFProcessor& pr):p(pr){
    go.text=U("АНАЛИЗ ВОКАЛА (12 сек)"); go.fs=15.f; go.click=[this]{ if(p.analyzing.load()) p.stopAnalysis(); else { has=false; apply.setVisible(false); p.autoMixPending=false; p.startAnalysis(); } };
    apply.text=U("ПРИМЕНИТЬ РЕКОМЕНДАЦИЮ"); apply.fs=15.f; apply.click=[this]{ p.applyRec(rec); };
    ovM.text=U("МУЖСКОЙ"); ovF.text=U("ЖЕНСКИЙ"); ovM.click=[this]{ setOvr(ovr==0?-1:0); }; ovF.click=[this]{ setOvr(ovr==1?-1:1); };
    for(auto* c: {&go,&ovM,&ovF}) addAndMakeVisible(*c); addChildComponent(apply);
    const char* rn[]={"ЛИД","ДАБЛ","БЭК"}; for(int i=0;i<3;++i){ roleB[i].text=U(rn[i]); roleB[i].fs=12.f; roleB[i].click=[this,i]{ p.setParam(iRole,(float)i); }; addAndMakeVisible(roleB[i]); } }
  void setOvr(int o){ ovr=o; if(has) rec=VFProcessor::makeRec(a,ovr); }
  void setResult(const Analysis& an){ a=an; rec=VFProcessor::makeRec(a,ovr); has=true; apply.setVisible(true); }
  void resized() override{ go.setBounds(20,290,300,48); apply.setBounds(340,500,320,40); ovM.setBounds(500,244,140,30); ovF.setBounds(648,244,140,30); for(int i=0;i<3;++i) roleB[i].setBounds(20+i*104,0,98,30); }
  int fc=0; void tick(){ float t=p.analyzing.load()?p.aProgress.load():(has?1.f:0.f); ring+=(t-ring)*.1f; ovM.on=ovr==0; ovF.on=ovr==1; for(int i=0;i<3;++i) roleB[i].on=(int)std::lround(p.P(iRole))==i; go.text=p.analyzing.load()?U("ОСТАНОВИТЬ"):U("АНАЛИЗ ВОКАЛА (12 сек)"); if(++fc%3==0||std::abs(t-ring)>.01f) repaint(); }
  void paint(Graphics& g) override{
    using namespace UI; juce::Point<float> c(170,160); float R=90;
    g.setColour(juce::Colour(0xff06150d)); g.fillEllipse(c.x-R,c.y-R,R*2,R*2);
    juce::Path tr; tr.addCentredArc(c.x,c.y,R-6,R-6,0,0,juce::MathConstants<float>::twoPi,true); g.setColour(edge); g.strokePath(tr,juce::PathStrokeType(8));
    juce::Path pr; pr.addCentredArc(c.x,c.y,R-6,R-6,0,0,juce::MathConstants<float>::twoPi*juce::jmax(ring,.002f),true);
    g.setColour(shim(0).withAlpha(.25f)); g.strokePath(pr,juce::PathStrokeType(16,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setColour(shim(1.5f,1.f,.45f)); g.strokePath(pr,juce::PathStrokeType(7,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setColour(txt); g.setFont(F(28.f,true)); g.drawText(p.analyzing.load()?juce::String((int)(ring*100))+"%":(has?U("ГОТОВО"):U("ГОЛОС")),juce::Rectangle<float>(c.x-R,c.y-30,R*2,60),juce::Justification::centred);
    g.setColour(mut); g.setFont(F(12.f)); g.drawFittedText(U("Выберите роль дорожки (лид, дабл или бэк), нажмите «Анализ», запустите проект и пропойте или проиграйте вокал. Если пол определён неверно, выберите его вручную справа. Пороги анализа ориентировочные, финал по слуху."),20,346,300,80,juce::Justification::topLeft,6);
    if(!has) return;
    const char* t[]={"ПОЛ И РЕГИСТР","ТЕМБР","ШИПЕНИЕ","ДИНАМИКА","МУТЬ 200–500 Гц","ШУМ В ПАУЗАХ"};
    for(int i=0;i<6;++i){ auto r=juce::Rectangle<float>(340.f+(i%3)*208.f,20.f+(i/3)*104.f,196.f,92.f);
      g.setColour(panel); g.fillRoundedRectangle(r,14); g.setColour(edge); g.drawRoundedRectangle(r,14,1.f);
      g.setColour(mut); g.setFont(F(11.f,true)); g.drawText(U(t[i]),r.withTrimmedTop(10).withHeight(18).reduced(14,0),juce::Justification::left);
      juce::String v=rec.verdict[i]; g.setColour(v.contains(U("сильн"))||v.contains(U("заметн"))||v.contains(U("есть"))||v.contains(U("неуверенно"))?warn:mint); g.setFont(F(16.f,true));
      g.drawFittedText(v,r.toNearestInt().withTrimmedTop(32).reduced(14,4),juce::Justification::topLeft,3); }
    { static const char* nn[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}; auto nt=[&](float f){ int m=(int)std::lround(69+12*std::log2(std::max(f,20.f)/440.f)); return juce::String(nn[((m%12)+12)%12])+juce::String(m/12-1); };
      g.setColour(mut); g.setFont(F(11.f)); juce::String s=a.f0>0?U("Диапазон: ")+nt(a.f0lo)+"–"+nt(a.f0hi)+U(" (центр ")+juce::String((int)std::lround(a.f0))+U(" Гц)"):juce::String(); if(rec.gender>=0) s+=U("  ·  уверенность ")+juce::String((int)std::round(rec.conf*100))+"%"; g.drawText(s,340,226,420,16,juce::Justification::left); }
    g.setColour(shim(0)); g.setFont(F(12.f,true)); g.drawText(U("РЕКОМЕНДАЦИЯ"),340,248,150,18,juce::Justification::left);
    g.setColour(txt); g.setFont(F(18.f,true)); g.drawText(U("Базовый пресет: ")+U(presets()[(size_t)rec.preset].name),340,274,600,26,juce::Justification::left);
    g.setColour(mut); g.setFont(F(13.f)); for(int i=0;i<rec.notes.size();++i) g.drawFittedText(juce::String(juce::CharPointer_UTF8("\xe2\x80\xa2 "))+rec.notes[i],340,304+i*32,610,32,juce::Justification::topLeft,2);
    if(rec.notes.isEmpty()) g.drawText(U("Вокал в хорошем состоянии: поправок не нужно."),340,308,600,20,juce::Justification::left);
    for(int b=0;b<8;++b){ float h=juce::jlimit(2.f,70.f,(a.bands[b]+40.f)*2.4f),x=20+b*38.f; g.setColour(shim(b*.4f).withAlpha(.3f)); g.fillRoundedRectangle(x,530-h,30,h,3); g.setColour(shim(b*.4f)); g.fillRoundedRectangle(x,530-h,30,juce::jmin(h,3.f)+h*.2f,3); }
    g.setColour(mut); g.setFont(F(10.f)); g.drawText(U("спектр голоса по октавам (125 Гц → 16 кГц)"),20,436,300,12,juce::Justification::left);
    g.setFont(F(11.5f)); for(int i=0;i<p.report.size()&&i<8;++i) g.drawFittedText(juce::String(juce::CharPointer_UTF8("\xe2\x80\xa2 "))+p.report[i],340,372+i*17,610,17,juce::Justification::left,1);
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
// ---------- Тюнинг: автотюн и питч-коррекция ----------
struct TunerPage: juce::Component{
  VFProcessor& p; std::vector<std::unique_ptr<Knob>> ks; std::vector<std::unique_ptr<juce::SliderParameterAttachment>> at;
  std::vector<std::unique_ptr<Pill>> pres,roots,scales; Pill onB,formB,keyB; float needle=0,detA=0; int fc=0; juce::Rectangle<float> keyR[12];
  explicit TunerPage(VFProcessor& pr):p(pr){
    auto& tp=tunerPresets(); for(int i=0;i<(int)tp.size();++i){ auto c=std::make_unique<Pill>(); c->text=U(tp[(size_t)i].name); c->fs=10.5f; c->shOff=i*.4f; c->click=[this,i]{ p.applyTunerPreset(i); }; addAndMakeVisible(*c); pres.push_back(std::move(c)); }
    const char* nn[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    for(int i=0;i<12;++i){ auto c=std::make_unique<Pill>(); c->text=nn[i]; c->fs=11.f; c->click=[this,i]{ p.setParam(iTRoot,(float)i); int sc=(int)std::lround(p.P(iTScale)); if(sc<9) p.setParam(iTMask,(float)vf::scaleMask(i,sc)); }; addAndMakeVisible(*c); roots.push_back(std::move(c)); }
    const char* sn[]={"Хроматика","Мажор","Минор","Гарм. минор","Пент. мажор","Пент. минор","Дорийский","Миксолид.","Блюз"};
    for(int i=0;i<9;++i){ auto c=std::make_unique<Pill>(); c->text=U(sn[i]); c->fs=10.5f; c->click=[this,i]{ p.setParam(iTScale,(float)i); p.setParam(iTMask,(float)vf::scaleMask((int)std::lround(p.P(iTRoot)),i)); }; addAndMakeVisible(*c); scales.push_back(std::move(c)); }
    int a[]={iTAmt,iTSpeed,iTVib,iTMix,iTRef}; for(int i=0;i<5;++i) addKnob(*this,p,ks,at,a[i],i*112,246,104);
    onB.text=U("АВТОТЮН ВКЛ"); onB.fs=14.f; onB.click=[this]{ p.setParam(iTOn,p.P(iTOn)>.5f?0.f:1.f); };
    formB.text=U("СОХРАНЯТЬ ФОРМАНТЫ"); formB.fs=11.f; formB.click=[this]{ p.setParam(iTForm,p.P(iTForm)>.5f?0.f:1.f); };
    keyB.text=U("ОПРЕДЕЛИТЬ ТОНАЛЬНОСТЬ ПО ВОКАЛУ"); keyB.fs=11.f; keyB.click=[this]{ bool mi; int r=p.tunerKey(mi); if(r>=0){ int sc=mi?2:1; p.setParam(iTRoot,(float)r); p.setParam(iTScale,(float)sc); p.setParam(iTMask,(float)vf::scaleMask(r,sc)); } };
    for(auto* c: {&onB,&formB,&keyB}) addAndMakeVisible(*c); resized(); }
  void resized() override{ for(int i=0;i<(int)pres.size();++i) pres[(size_t)i]->setBounds(i*120,0,114,30); for(int i=0;i<12;++i) roots[(size_t)i]->setBounds(76+i*50,40,46,26); for(int i=0;i<9;++i) scales[(size_t)i]->setBounds(76+i*98,74,94,26);
    onB.setBounds(640,262,150,40); formB.setBounds(796,262,144,40); keyB.setBounds(640,312,300,34);
    static const int wp[7]={0,2,4,5,7,9,11},bp[5]={1,3,6,8,10},bi[5]={0,1,3,4,5}; for(int i=0;i<7;++i) keyR[wp[i]]=juce::Rectangle<float>(i*88.f,116.f,86.f,112.f); for(int i=0;i<5;++i) keyR[bp[i]]=juce::Rectangle<float>((bi[i]+1)*88.f-26.f,116.f,52.f,68.f); }
  int keyAt(juce::Point<float> q) const{ static const int bp[5]={1,3,6,8,10}; for(int k: bp) if(keyR[k].contains(q)) return k; for(int k=0;k<12;++k) if(keyR[k].contains(q)) return k; return -1; }
  void mouseDown(const juce::MouseEvent& e) override{ int k=keyAt(e.position); if(k<0) return; int m=(int)std::lround(p.P(iTMask)); m^=1<<k; p.setParam(iTMask,(float)m); p.setParam(iTScale,9.f); }
  void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& w) override{ int k=keyAt(e.position); if(k<0) return; p.setParam(iTO0+k,p.P(iTO0+k)+(w.deltaY>0?1.f:-1.f)*(e.mods.isShiftDown()?5.f:1.f)); }
  void tick(){ onB.on=p.P(iTOn)>.5f; formB.on=p.P(iTForm)>.5f; int r=(int)std::lround(p.P(iTRoot)),sc=(int)std::lround(p.P(iTScale)); for(int i=0;i<12;++i) roots[(size_t)i]->on=i==r; for(int i=0;i<9;++i) scales[(size_t)i]->on=i==sc;
    float err=0; bool live=p.tDet.load()>20.f&&p.P(iTOn)>.5f; if(live) err=juce::jlimit(-50.f,50.f,(p.tDet.load()-p.tTgt.load())*100.f); needle+=(err-needle)*.2f; detA+=((live?1.f:0.f)-detA)*.1f; if(isShowing()&&++fc%2==0) repaint(); }
  void paint(Graphics& g) override{ using namespace UI; static const char* nn[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}; static const bool blk[12]={0,1,0,1,0,0,1,0,1,0,1,0};
    g.setColour(mut); g.setFont(F(11.f,true)); g.drawText(U("ТОНИКА"),0,42,70,22,juce::Justification::left); g.drawText(U("ЛАД"),0,76,70,22,juce::Justification::left);
    int mask=(int)std::lround(p.P(iTMask)),det=p.tDet.load()>20.f?vf::pc((int)std::lround(p.tDet.load())):-1,tg=p.tTgt.load()>20.f?vf::pc((int)std::lround(p.tTgt.load())):-1;
    for(int pass=0;pass<2;++pass) for(int k=0;k<12;++k){ if(blk[k]!=(pass==1)) continue; auto r=keyR[k]; bool on=(mask>>k)&1; auto c=blk[k]?juce::Colour(0xff06100b):juce::Colour(0xff0d2a1c);
      if(on) c=c.interpolatedWith(shim(k*.5f),blk[k]?.45f:.35f); g.setColour(c); g.fillRoundedRectangle(r,5);
      if(k==det&&detA>.05f){ g.setColour(mint.withAlpha(.55f*detA)); g.fillRoundedRectangle(r,5); } if(k==tg&&detA>.05f){ g.setColour(warn.withAlpha(.9f*detA)); g.drawRoundedRectangle(r.reduced(2),5,2.f); }
      g.setColour(edge); g.drawRoundedRectangle(r,5,1.f); g.setColour(on?txt:mut.withAlpha(.6f)); g.setFont(F(blk[k]?10.f:12.f,true)); g.drawText(nn[k],r.withTrimmedTop(r.getHeight()-24),juce::Justification::centred);
      float o=p.P(iTO0+k); if(std::abs(o)>.4f){ g.setColour(warn); g.setFont(F(10.f,true)); g.drawText((o>0?"+":"")+juce::String((int)std::lround(o)),r.withHeight(18),juce::Justification::centred); } }
    g.setColour(mut); g.setFont(F(11.f));
    g.drawFittedText(U("Клик по клавише — включить или выключить ноту лада. Колесо мыши над клавишей — подстройка этой ноты в центах (Shift — по 5)."),0,408,620,34,juce::Justification::topLeft,2);
    auto pr=juce::Rectangle<float>(640,116,300,128); g.setColour(panel); g.fillRoundedRectangle(pr,14); g.setColour(edge); g.drawRoundedRectangle(pr,14,1.f);
    float m=p.tDet.load(); juce::String nm=detA>.3f&&m>20?juce::String(nn[vf::pc((int)std::lround(m))])+juce::String((int)std::floor(std::round(m)/12)-1):juce::String(juce::CharPointer_UTF8("—"));
    g.setColour(txt.withAlpha(.35f+.65f*detA)); g.setFont(F(40.f,true)); g.drawText(nm,pr.withHeight(60).translated(0,6),juce::Justification::centred);
    float cx=pr.getCentreX(),by=pr.getY()+84; g.setColour(edge); g.drawLine(pr.getX()+20,by,pr.getRight()-20,by,2.f); for(int t=-50;t<=50;t+=25){ float x=cx+t*2.6f; g.drawLine(x,by-6,x,by+6,t==0?2.f:1.f); }
    g.setColour(shim(0).withAlpha(.9f*detA)); g.fillEllipse(cx+needle*2.6f-6,by-6,12,12); g.setColour(mut); g.setFont(F(10.5f)); g.drawText(U("−50 цент"),pr.getX()+16,by+10,80,14,juce::Justification::left); g.drawText(U("+50 цент"),pr.getRight()-96,by+10,80,14,juce::Justification::right);
    g.setColour(txt); g.setFont(F(12.f,true)); g.drawText(detA>.3f?U("отклонение ")+juce::String(needle,1)+U(" цент"):(p.P(iTOn)>.5f?U("жду вокал…"):U("автотюн выключен")),pr.withTrimmedTop(104).withHeight(20),juce::Justification::centred); }
};
// ---------- Дабл: выравнивание по лиду без записи ----------
struct DoublesPage: juce::Component{
  VFProcessor& p; std::vector<std::unique_ptr<Knob>> ks; std::vector<std::unique_ptr<juce::SliderParameterAttachment>> at; Pill roleB[3],on; std::vector<float> hist; int fc=0; float lagS=0;
  explicit DoublesPage(VFProcessor& pr):p(pr){ addKnob(*this,p,ks,at,iAlAmt,816,200,104); const char* rn[]={"ЛИД","ДАБЛ","БЭК"}; for(int i=0;i<3;++i){ roleB[i].text=U(rn[i]); roleB[i].fs=14.f; roleB[i].click=[this,i]{ p.setParam(iRole,(float)i); }; addAndMakeVisible(roleB[i]); roleB[i].setBounds(i*116,28,110,40); }
    on.text=U("ВЫРАВНИВАНИЕ ВКЛ"); on.fs=14.f; on.click=[this]{ p.setParam(iAlOn,p.P(iAlOn)>.5f?0.f:1.f); }; addAndMakeVisible(on); on.setBounds(372,28,250,40); hist.assign(260,0.f); }
  void tick(){ int r=(int)std::lround(p.P(iRole)); for(int i=0;i<3;++i) roleB[i].on=i==r; on.on=p.P(iAlOn)>.5f; lagS+=(p.alLag.load()-lagS)*.2f; if(++fc%6==0){ hist.erase(hist.begin()); hist.push_back(p.alLag.load()); } if(isShowing()&&fc%2==0) repaint(); }
  void paint(Graphics& g) override{ using namespace UI;
    g.setColour(shim(0)); g.setFont(F(12.f,true)); g.drawText(U("ДАБЛЫ: ВЫРАВНИВАНИЕ ПО ЛИДУ БЕЗ ЗАПИСИ"),0,0,600,18,juce::Justification::left);
    g.setColour(mut); g.setFont(F(12.5f)); g.drawFittedText(U("1) Поставьте плагин на дорожку дабла и выберите роль «ДАБЛ». 2) На дорожку лида поставьте плагин с ролью «ЛИД» и в шапке выберите один и тот же канал «СВЯЗЬ». Либо подайте лид в сайдчейн. 3) Включите «Выравнивание»: дубль подтягивается по времени автоматически, ничего записывать не нужно. Роль задаёт громкость и тембр: дабл тише на 4 дБ, бэк на 7 дБ."),0,76,940,64,juce::Justification::topLeft,4);
    bool ld=p.leadFound.load(); g.setColour(ld?mint:warn); g.setFont(F(13.f,true)); g.drawText(p.P(iAlOn)>.5f?(ld?U("Лид найден, идёт выравнивание"):U("Лид не найден: подайте его в сайдчейн или включите связь")):U("Выравнивание выключено"),0,148,620,20,juce::Justification::left);
    g.setColour(txt); g.setFont(F(30.f,true)); g.drawText(juce::String(lagS,1)+U(" мс"),640,20,200,40,juce::Justification::left); g.setColour(mut); g.setFont(F(11.f)); g.drawText(U("текущий сдвиг дабла (+ дабл опаздывает)  ·  надёжность ")+juce::String((int)std::lround(juce::jlimit(0.f,1.f,p.alConf.load())*100))+"%",640,60,300,14,juce::Justification::left);
    auto r=juce::Rectangle<float>(0,176,800,200); g.setColour(panel); g.fillRoundedRectangle(r,14); g.setColour(edge); g.drawRoundedRectangle(r,14,1.f); float y0=r.getCentreY(); g.setColour(edge); g.drawLine(r.getX()+10,y0,r.getRight()-10,y0,1.f);
    juce::Path path; for(size_t i=0;i<hist.size();++i){ float x=r.getX()+10+(r.getWidth()-20)*(float)i/(float)(hist.size()-1),y=y0-hist[i]*1.1f; if(i==0) path.startNewSubPath(x,y); else path.lineTo(x,y); }
    g.setColour(shim(0).withAlpha(.25f)); g.strokePath(path,juce::PathStrokeType(7)); g.setColour(shim(1.5f,1.f,.45f)); g.strokePath(path,juce::PathStrokeType(2.4f));
    g.setColour(mut); g.setFont(F(10.5f)); g.drawText(U("история сдвига, мс (последние ≈ 26 с)"),r.getX()+14,r.getY()+6,400,14,juce::Justification::left);
    g.setFont(F(12.f)); g.drawFittedText(U("Задержка плагина при включённом выравнивании ≈ 400 мс, хост компенсирует её сам. Выравнивается только время (высоту тона правит вкладка «ТЮНИНГ»)."),0,392,800,34,juce::Justification::topLeft,2); }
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
    int link=(int)std::lround(p.P(iLink)); bool beat=p.P(iMode)>.5f&&p.P(iMode)<1.5f; g.setFont(F(13.f,true));
    juce::String st; if(!beat) st=U("Включите режим «БИТ» вверху справа"); else if(link>0) st=U("Связь с каналом ")+juce::String(link)+(p.linkOk.load()?U(": вокал принимается"):U(": вокал не слышно (на вокальной дорожке выберите тот же канал связи)")); else st=p.sideActive.load()?U("Вокал подан на сайдчейн"):U("Выберите канал «СВЯЗЬ» в шапке или подайте вокал в сайдчейн");
    g.setColour((beat&&(p.sideActive.load()||p.linkOk.load()))?mint:warn); g.drawText(st,0,322,930,18,juce::Justification::left);
    g.setColour(mut); g.setFont(F(13.f)); g.drawFittedText(U("Как использовать: 1) На дорожку ВОКАЛА поставьте плагин (режим «ВОКАЛ», роль «ЛИД») и в шапке выберите канал «СВЯЗЬ», например 1. 2) На дорожку БИТА (или шину музыки) поставьте плагин, режим «БИТ», тот же канал «СВЯЗЬ». Маршрутизацию и запись делать не нужно. 3) Подберите «Количество» и «Макс. вырез»: где поёт вокал, там бит уступает место. «От / До частоты» ограничивают область выреза, «Чувствительность» — порог реакции, «Резкость» — точность узких полос. Связь работает между плагинами внутри одной программы FL Studio; сайдчейн-вход тоже поддерживается."),0,350,930,110,juce::Justification::topLeft,6); }
};
// ---------- Мастеринг ----------
struct MasterPage: juce::Component{
  VFProcessor& p; std::vector<std::unique_ptr<Knob>> ks; std::vector<std::unique_ptr<juce::SliderParameterAttachment>> at; std::vector<std::unique_ptr<Pill>> pres; Pill autoB,anB,applyB; float sS=-70,sM=-70,gr=0,ring=0; int fc=0;
  explicit MasterPage(VFProcessor& pr):p(pr){ auto& mp=masterPresets(); for(int i=0;i<(int)mp.size();++i){ auto c=std::make_unique<Pill>(); c->text=U(mp[(size_t)i].name); c->fs=10.5f; c->shOff=i*.5f; c->click=[this,i]{ p.applyMasterPreset(i); }; addAndMakeVisible(*c); pres.push_back(std::move(c)); }
    int a[]={iMTarget,iMComp,iMWidth,iMMono,iMSat,iMIn}; for(int i=0;i<6;++i) addKnob(*this,p,ks,at,a[i],i*104,44,98); int b[]={iMLow,iMMid,iMHigh,iMCeil}; for(int i=0;i<4;++i) addKnob(*this,p,ks,at,b[i],i*104,206,98);
    autoB.text=U("АВТО-ГРОМКОСТЬ"); autoB.fs=12.f; autoB.click=[this]{ p.setParam(iMAuto,p.P(iMAuto)>.5f?0.f:1.f); };
    anB.text=U("АНАЛИЗ ТРЕКА (15 с)"); anB.fs=12.f; anB.click=[this]{ if(!p.mAnalyzing.load()) p.startMasterAnalysis(); };
    applyB.text=U("ПРИМЕНИТЬ ТОН ПО АНАЛИЗУ"); applyB.fs=12.f; applyB.click=[this]{ p.applyAutoMaster(); };
    for(auto* c: {&autoB,&anB,&applyB}) addAndMakeVisible(*c); resized(); }
  void resized() override{ for(int i=0;i<(int)pres.size();++i) pres[(size_t)i]->setBounds(i*158,0,152,30); autoB.setBounds(640,250,300,34); anB.setBounds(640,292,300,34); applyB.setBounds(640,334,300,34); }
  void tick(){ autoB.on=p.P(iMAuto)>.5f; sS+=(p.mLufsS.load()-sS)*.15f; sM+=(p.mLufsM.load()-sM)*.25f; gr+=(p.mGr.load()-gr)*.2f; ring+=((p.mAnalyzing.load()?p.mProg.load():(p.mReady.load()?1.f:0.f))-ring)*.1f; anB.on=p.mAnalyzing.load(); applyB.on=p.mReady.load(); if(isShowing()&&++fc%2==0) repaint(); }
  void paint(Graphics& g) override{ using namespace UI;
    auto pr=juce::Rectangle<float>(640,44,300,196); g.setColour(panel); g.fillRoundedRectangle(pr,14); g.setColour(edge); g.drawRoundedRectangle(pr,14,1.f);
    g.setColour(mut); g.setFont(F(10.5f,true)); g.drawText(U("ГРОМКОСТЬ (LUFS)"),pr.getX()+16,pr.getY()+8,200,14,juce::Justification::left);
    g.setColour(txt); g.setFont(F(40.f,true)); g.drawText(sS>-69?juce::String(sS,1):"—",pr.getX(),pr.getY()+22,pr.getWidth(),50,juce::Justification::centred); g.setColour(mut); g.setFont(F(11.f)); g.drawText(U("краткосрочная (3 с), цель ")+juce::String(p.P(iMTarget),1),pr.getX(),pr.getY()+72,pr.getWidth(),14,juce::Justification::centred);
    auto bar=juce::Rectangle<float>(pr.getX()+16,pr.getY()+100,pr.getWidth()-32,12); g.setColour(juce::Colour(0xff040d08)); g.fillRoundedRectangle(bar,6); float fx=juce::jlimit(0.f,1.f,(sS+30.f)/25.f); g.setGradientFill(juce::ColourGradient(shim(0),bar.getX(),0,warn,bar.getRight(),0,false)); g.fillRoundedRectangle(bar.withWidth(bar.getWidth()*fx),6);
    float tx=bar.getX()+bar.getWidth()*juce::jlimit(0.f,1.f,(p.P(iMTarget)+30.f)/25.f); g.setColour(txt); g.drawLine(tx,bar.getY()-4,tx,bar.getBottom()+4,2.f);
    g.setColour(mut); g.setFont(F(11.5f)); g.drawText(U("моментальная ")+juce::String(sM>-69?sM:-70.f,1)+U("   ·   интегральная ")+juce::String(p.mLufsI.load()>-69?p.mLufsI.load():-70.f,1),pr.getX()+16,pr.getY()+124,pr.getWidth()-32,14,juce::Justification::left);
    g.drawText(U("сжатие лимитера: ")+juce::String(gr,1)+U(" дБ   ·   авто-усиление ")+juce::String(p.mAutoDb.load(),1)+U(" дБ"),pr.getX()+16,pr.getY()+146,pr.getWidth()-32,14,juce::Justification::left);
    g.drawText(p.mAnalyzing.load()?U("Анализ: ")+juce::String((int)(p.mProg.load()*100))+"%":(p.mReady.load()?U("Анализ готов: нажмите «Применить тон»"):U("Пустите трек и нажмите «Анализ»")),pr.getX()+16,pr.getY()+168,pr.getWidth()-32,14,juce::Justification::left);
    if((int)std::lround(p.P(iMode))!=2){ g.setColour(warn); g.setFont(F(12.5f,true)); g.drawText(U("Сейчас включён не режим «МАСТЕР»: переключите его вверху справа, чтобы цепочка работала"),0,448,930,18,juce::Justification::left); }
    g.setColour(mut); g.setFont(F(12.f)); g.drawFittedText(U("Поставьте плагин на мастер-канал, режим «МАСТЕР» (вверху справа). Цепочка: срез 25 Гц, тон (низ, середина, верх), клей-компрессор, ширина с моно-басом, насыщение, авто-громкость до цели LUFS и лимитер с запасом истинного пика. Потолок −1 дБ подходит для стриминга. Анализ тона — ориентировочный, опирается на средний спектр трека."),0,372,930,70,juce::Justification::topLeft,4); }
};
// ---------- Помощь ----------
struct HelpPage: juce::Component{
  juce::TextEditor te;
  HelpPage(){
    te.setMultiLine(true,true); te.setReadOnly(true); te.setScrollbarsShown(true); te.setCaretVisible(false);
    te.setColour(juce::TextEditor::backgroundColourId,juce::Colours::transparentBlack); te.setColour(juce::TextEditor::outlineColourId,juce::Colours::transparentBlack);
    te.setColour(juce::TextEditor::focusedOutlineColourId,juce::Colours::transparentBlack); te.setColour(juce::TextEditor::textColourId,UI::txt);
    te.setFont(UI::F(15.f)); te.setText(U(R"(БЫСТРЫЙ СТАРТ
1. Вставьте плагин на дорожку с вокалом в микшере FL Studio.
2. «СВЕДЕНИЕ» → «АВТО-СВЕДЕНИЕ ГОЛОСА», запустите проект и пропойте или проиграйте вокал 12 секунд. Плагин выберет пресет, выставит громкость, срез низа, тембр, компрессию, предзадержку и дилей под темп. Отчёт о решениях виден на вкладке «ГОЛОС».
3. Выберите роль дорожки на вкладке «ГОЛОС» или «ДАБЛЫ»: лид, дабл или бэк (дабл тише на 4 дБ, бэк на 7 дБ).
4. Или выберите пресет вручную: вкладка «ПРЕСЕТЫ» или кнопка «СПИСОК» в шапке (жанры, типы голоса, русские и зарубежные стили).
5. Для живого тюнинга откройте «ТЮНИНГ», задайте тональность и включите автотюн. Мастер-канал: режим «МАСТЕР».

РЕЖИМЫ (шапка, справа)
ВОКАЛ — полная цепочка сведения голоса. БИТ — вырез бита под вокал. МАСТЕР — финализация трека на мастер-канале.

ТЮНИНГ (автотюн и питч-коррекция)
Плагин находит высоту голоса и подтягивает каждую ноту к ближайшей ноте выбранного лада. Тоника и лад задаются кнопками; «Определить тональность по вокалу» подбирает их по спетым нотам. Клик по клавише включает или выключает ноту лада, колесо мыши над клавишей — подстройка этой ноты в центах. Скорость: 0 мс даёт жёсткий эффект «хард-тюн», 50–150 мс — естественную подстройку. «Вибрато» сохраняет естественное вибрато. «Строй A» — высота ноты Ля (440 Гц). Готовые пресеты: естественный, мягкий и быстрый поп, R&B, хард-тюн, трэп, деликатный, рэп-припев. Автотюн добавляет задержку около 120 мс, хост компенсирует её. Сдвиг выполняет библиотека Signalsmith Stretch (лицензия MIT). Графического редактора нот (как в Melodyne) пока нет: коррекция идёт в реальном времени.

ДАБЛЫ
Поставьте плагин на дорожку дабла (роль «ДАБЛ») и подайте лид через сайдчейн или через канал «СВЯЗЬ» (на дорожке лида — роль «ЛИД» и тот же канал). Включите «Выравнивание»: дубль подтягивается к лиду по времени сам, без записи. Задержка около 400 мс компенсируется хостом.

ВЫРЕЗ БИТА И СВЯЗЬ КАНАЛОВ
На дорожке вокала выберите канал «СВЯЗЬ» (1–8), на бите включите режим «БИТ» и выберите тот же канал. Сайдчейн и маршрутизацию настраивать не нужно. Связь работает между плагинами внутри одной программы и использует позицию воспроизведения проекта. Если связь не слышна, подайте вокал в сайдчейн (в FL Studio сайдчейн сторонних плагинов назначается в настройках обёртки плагина).

МАСТЕРИНГ
Режим «МАСТЕР» на мастер-канале: срез 25 Гц, тон (низ, середина, верх), клей-компрессор, ширина и моно-бас, насыщение, авто-громкость до выбранных LUFS и лимитер с запасом истинного пика. Пресеты: вокал + бит, стриминг (−14 LUFS), поп, трэп, клуб, акустика. «Анализ трека» оценивает средний спектр и предлагает коррекцию тона (ориентировочно). Измеритель громкости соответствует стандарту BS.1770.

ВКЛАДКА «СВЕДЕНИЕ»
ЧИСТКА: вход, фильтр низких, шумодав (−80 дБ = выключен), де-эссер. ДИНАМИКА: компрессор (порог, степень, атака, спад, усиление). ТЕМБР: тепло, муть, присутствие, воздух и насыщение. ДИСТОРШН: драйв, тип, тон, микс (драйв 0 — выключен). РЕВЕРБЕРАЦИЯ и ДИЛЕЙ: количество, размер, затухание, предзадержка, нота дилея по темпу проекта, «Прижим» убирает эффекты, пока поёт вокал.
Управление ручками: тяните вверх и вниз, колесо мыши — точнее, ОДИН КЛИК — ввести значение вручную (Enter — применить), ДВОЙНОЙ КЛИК — вернуть исходное.

КАЛЬКУЛЯТОР
Время дилея (Valhalla Delay), предзадержка и затухание реверберации (Valhalla VintageVerb) под темп проекта.

СОВЕТЫ НАЧИНАЮЩИМ
• Вокал должен приходить без клиппинга: пики не выше −6 дБ.
• Сначала авто-сведение, затем реверберация и дилей на слух.
• Если вокал «лезет» вперёд, уменьшите присутствие; если тусклый, добавьте воздух.
• Пресеты «в стиле…» дают направление, а не точную копию.
• Сравнивайте на одной громкости.)"));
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
  explicit VFEditor(VFProcessor& pr): AudioProcessorEditor(&pr),p(pr),presetsPg(pr),mixPg(pr),voicePg(pr),tunerPg(pr),doublesPg(pr),carvePg(pr),masterPg(pr),calcPg(pr){
    setLookAndFeel(&look);
    const char* tn[]={"ПРЕСЕТЫ","СВЕДЕНИЕ","ГОЛОС","ТЮНИНГ","ДАБЛЫ","ВЫРЕЗ БИТА","МАСТЕРИНГ","КАЛЬКУЛЯТОР","ПОМОЩЬ"};
    juce::Component* pages[]={&presetsPg,&mixPg,&voicePg,&tunerPg,&doublesPg,&carvePg,&masterPg,&calcPg,&helpPg};
    for(int i=0;i<NT;++i){ pg[i]=pages[i]; addChildComponent(*pg[i]); auto t=std::make_unique<Pill>(); t->text=U(tn[i]); t->fs=10.5f; t->shOff=i*.5f; t->click=[this,i]{ showTab(i); }; addAndMakeVisible(*t); tabs.push_back(std::move(t)); }
    prevB.text=juce::String(juce::CharPointer_UTF8("\xe2\x97\x80")); nextB.text=juce::String(juce::CharPointer_UTF8("\xe2\x96\xb6")); prevB.click=[this]{ step(-1); }; nextB.click=[this]{ step(1); };
    nameB.corner=18.f; nameB.fs=14.f; nameB.click=[this]{ showMenu(); }; listB.text=U("СПИСОК ▾"); listB.fs=12.f; listB.click=[this]{ showMenu(); };
    modeV.text=U("ВОКАЛ"); modeB.text=U("БИТ"); modeM.text=U("МАСТЕР"); modeV.fs=modeB.fs=modeM.fs=12.f; modeV.click=[this]{ p.setParam(iMode,0.f); }; modeB.click=[this]{ p.setParam(iMode,1.f); }; modeM.click=[this]{ p.setParam(iMode,2.f); };
    linkB.fs=11.f; linkB.click=[this]{ showLink(); };
    for(auto* c: {&prevB,&nextB,&nameB,&listB,&modeV,&modeB,&modeM,&linkB}) addAndMakeVisible(*c);
    pg[0]->setVisible(true); tabs[0]->on=true; setSize(1000,700); layoutAll(); startTimerHz(60); }
  ~VFEditor() override{ stopTimer(); setLookAndFeel(nullptr); }
  static constexpr int NT=9;
  VFProcessor& p; PresetsPage presetsPg; MixPage mixPg; VoicePage voicePg; TunerPage tunerPg; DoublesPage doublesPg; CarvePage carvePg; MasterPage masterPg; CalcPage calcPg; HelpPage helpPg;
  juce::Component* pg[NT]; std::vector<std::unique_ptr<Pill>> tabs; Pill prevB,nextB,nameB,listB,modeV,modeB,modeM,linkB; VFLook look;
  int cur=0,prevTab=-1,dir=1; float tabT=1.f,phase=0,mIn=0,mOut=0,mGr=0,flash=0; int frame=0;
  juce::Rectangle<int> content{20,152,960,540};
  void layoutAll(){ if((int)tabs.size()<NT) return; for(int i=0;i<NT;++i) tabs[(size_t)i]->setBounds(24+i*107,106,103,30);
    prevB.setBounds(268,18,36,36); nameB.setBounds(308,18,208,36); nextB.setBounds(520,18,36,36); listB.setBounds(560,18,84,36); modeV.setBounds(656,16,86,34); modeB.setBounds(746,16,86,34); modeM.setBounds(836,16,86,34); linkB.setBounds(656,58,266,26);
    for(int i=0;i<NT;++i) if(pg[i]->isVisible()&&(i==cur&&tabT>=1.f)) pg[i]->setBounds(content); }
  void step(int d){ int n=(int)presets().size(); int c=p.curPreset.load(); c=c<0?(d>0?0:n-1):(c+d+n)%n; p.applyPreset(c); flash=1.f; }
  void showMenu(){ juce::PopupMenu m; const char* cats[]={"ЖАНРЫ","ТИП ГОЛОСА","РУССКИЕ СТИЛИ","ЗАРУБЕЖНЫЕ СТИЛИ"}; auto& ps=presets();
    for(int c=0;c<4;++c){ m.addSectionHeader(U(cats[c])); for(int i=0;i<(int)ps.size();++i) if(ps[(size_t)i].cat==c) m.addItem(i+1,U(ps[(size_t)i].name),true,p.curPreset.load()==i); }
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&nameB).withMinimumWidth(240).withMaximumNumColumns(1),[this](int r){ if(r>0){ p.applyPreset(r-1); flash=1.f; } }); }
  void showLink(){ juce::PopupMenu m; m.addSectionHeader(U("КАНАЛ СВЯЗИ (вокал → бит, лид → дабл)")); int cu=(int)std::lround(p.P(iLink)); m.addItem(1,U("Выключено"),true,cu==0); for(int i=1;i<=8;++i) m.addItem(i+1,U("Канал ")+juce::String(i),true,cu==i);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&linkB).withMinimumWidth(220),[this](int r){ if(r>0) p.setParam(iLink,(float)(r-1)); }); }
  void showTab(int i){
    if(i==cur&&tabT>=1.f) return; if(prevTab>=0&&tabT<1.f){ pg[prevTab]->setVisible(false); pg[prevTab]->setAlpha(1.f); }
    prevTab=cur; dir=i>cur?1:-1; cur=i; tabT=0.f; for(int k=0;k<NT;++k) tabs[(size_t)k]->on=k==i;
    pg[cur]->setBounds(content.translated(60*dir,0)); pg[cur]->setAlpha(0.f); pg[cur]->setVisible(true); pg[cur]->toFront(false); }
  void timerCallback() override{
    phase+=.011f; UI::gPhase=phase; flash*=.92f; ++frame;
    if(tabT<1.f){ tabT=juce::jmin(1.f,tabT+.065f); float e=1.f-std::pow(1.f-tabT,3.f);
      pg[cur]->setBounds(content.translated((int)((1.f-e)*60*dir),0)); pg[cur]->setAlpha(e);
      if(prevTab>=0){ pg[prevTab]->setBounds(content.translated((int)(-e*60*dir),0)); pg[prevTab]->setAlpha(1.f-e); if(tabT>=1.f){ pg[prevTab]->setVisible(false); pg[prevTab]->setAlpha(1.f); prevTab=-1; } }
      if(tabT>=1.f){ pg[cur]->setBounds(content); pg[cur]->setAlpha(1.f); } }
    int md=(int)std::lround(p.P(iMode)); modeV.on=md==0; modeB.on=md==1; modeM.on=md==2; int ci=p.curPreset.load(); nameB.text=ci>=0?U(presets()[(size_t)ci].name):U("— выберите пресет —");
    int lk=(int)std::lround(p.P(iLink)); linkB.text=lk>0?U("СВЯЗЬ: канал ")+juce::String(lk)+(md==1?(p.linkOk.load()?U("  · вокал слышен"):U("  · вокал не слышен")):U("  · передача вокала")):U("СВЯЗЬ: выключена (нажмите)"); linkB.on=lk>0;
    presetsPg.tickCur(); mixPg.tick(); voicePg.tick(); tunerPg.tick(); doublesPg.tick(); carvePg.tick(); masterPg.tick(); calcPg.tick();
    if(p.resultReady.exchange(false)){ auto a=p.result; voicePg.setResult(a); if(p.autoMixPending.exchange(false)){ p.applyAutoMix(a,VFProcessor::makeRec(a,voicePg.ovr)); } }
    auto sm=[](float& m,float db,float lo){ float t=juce::jlimit(0.f,1.f,(db-lo)/-lo); m+=(t-m)*.35f; };
    sm(mIn,p.inDb.load(),-60.f); sm(mOut,p.outDb.load(),-60.f); mGr+=(juce::jlimit(0.f,1.f,p.grDb.load()/18.f)-mGr)*.3f;
    bool sh=(frame%4==0); tickAll(*this,sh); if(sh||tabT<1.f) repaint(); }
  void paint(Graphics& g) override{
    using namespace UI; auto b=getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(bg1,0,0,bg0,0,b.getHeight(),false)); g.fillAll();
    for(int k=0;k<3;++k){ float ph=phase*(.7f+.3f*k)+k*2.1f; float gx=b.getWidth()*(.5f+.42f*std::sin(ph)),gy=b.getHeight()*(.35f+.3f*std::cos(ph*.8f)); auto c=shim(k*1.7f,.85f);
      g.setGradientFill(juce::ColourGradient(c.withAlpha(.16f),gx,gy,c.withAlpha(0.f),gx+440.f,gy+320.f,true)); g.fillAll(); }
    g.setGradientFill(juce::ColourGradient(juce::Colours::black.withAlpha(0.f),0,b.getHeight()*.55f,juce::Colours::black.withAlpha(.55f),0,b.getHeight(),false)); g.fillAll();
    g.setColour(shim(0).withAlpha(.35f)); g.fillRect(0.f,148.f,b.getWidth(),1.f);
    g.setColour(mut); g.setFont(F(11.f,true)); float x=24; for(auto ch: juce::String("M U S I C")){ g.drawText(juce::String::charToString(ch),(int)x,16,14,14,juce::Justification::left); x+=8.f; }
    g.setColour(txt); g.setFont(F(26.f,true)); g.drawText("VOCAL",24,32,120,32,juce::Justification::left); g.setColour(shim(0)); g.drawText("FORGE",108,32,130,32,juce::Justification::left);
    g.setColour(mut); g.setFont(F(11.f)); g.drawText(U("студия вокала в один клик"),24,66,230,16,juce::Justification::left);
    int md=(int)std::lround(p.P(iMode)); bool sc=p.sideActive.load(); g.setColour(sc?mint:mut); g.setFont(F(11.5f));
    g.drawText(md==1?U("Режим «БИТ»: вырез под вокал (сайдчейн или связь)"):md==2?U("Режим «МАСТЕР»: финализация трека на мастер-канале"):(sc?U("Режим «ВОКАЛ»: бит подан на сайдчейн, авто-уровень доступен"):U("Режим «ВОКАЛ»: полная цепочка сведения")),268,60,380,16,juce::Justification::left);
    g.drawText(U("Темп: ")+juce::String(p.currentBpm(),2)+(p.hostBpm.load()>20.f&&p.P(iBpmAuto)>.5f?U(" уд/мин (проект)"):U(" уд/мин"))+curLatencyText(),268,78,380,16,juce::Justification::left);
    const char* ml[]={"IN","OUT","GR"}; float mv[]={mIn,mOut,mGr};
    for(int i=0;i<3;++i){ float mx=930.f+i*22.f; auto r=juce::Rectangle<float>(mx,18.f,14.f,64.f); g.setColour(juce::Colour(0xff030a06)); g.fillRoundedRectangle(r,4);
      float h=r.getHeight()*juce::jlimit(0.f,1.f,mv[i]); auto f=juce::Rectangle<float>(r.getX(),r.getBottom()-h,r.getWidth(),h);
      g.setGradientFill(juce::ColourGradient(i==2?warn:shim(i),0,r.getY(),shim(i+1.f).darker(.5f),0,r.getBottom(),false)); g.fillRoundedRectangle(f,4);
      g.setColour(mut); g.setFont(F(9.f,true)); g.drawText(ml[i],(int)mx-6,84,26,12,juce::Justification::centred); }
  }
  juce::String curLatencyText() const{ int l=p.getLatencySamples(); return l>0?U("  ·  задержка ")+juce::String(l*1000.0/std::max(1.0,p.getSampleRate()),0)+U(" мс"):juce::String(); }
  void resized() override{ layoutAll(); }
};
