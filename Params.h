#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <utility>
#include <cstring>

inline juce::String U(const char* s){ return juce::String::fromUTF8(s); }

enum PI{iIn,iHpf,iGate,iDeess,iThr,iRat,iAtk,iRel,iMk,iLow,iMud,iPres,iAir,iSat,iRevMix,iRevSize,iRevPre,
        iDelMix,iDelFb,iDelNote,iDuck,iOut,iRider,iOver,iBpm,
        iDisDrive,iDisTone,iDisMix,iDisType,iBpmAuto,iMode,iCvAmt,iCvMax,iCvLo,iCvHi,iCvSens,iCvAtk,iCvRel,iCvSharp,iAlOn,iAlAmt,
        iTOn,iTAmt,iTSpeed,iTVib,iTMix,iTForm,iTMask,iTRoot,iTScale,iTRef,iTO0,iTO11=iTO0+11,
        iRevDecay,iRole,iLink,iMTarget,iMAuto,iMComp,iMWidth,iMMono,iMSat,iMLow,iMMid,iMHigh,iMCeil,iMIn,iCount};

struct PDef{ const char* id; const char* name; float mn, mx, def; const char* unit; float skew; };
inline const std::vector<PDef>& pdefs(){
  static const char* oid[12]={"tO0","tO1","tO2","tO3","tO4","tO5","tO6","tO7","tO8","tO9","tO10","tO11"};
  static const char* onm[12]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
  static const std::vector<PDef> d=[]{ std::vector<PDef> v={
   {"inGain","Вход",-12,12,0,"дБ",1},       {"hpf","HPF",20,300,80,"Гц",.5f},
   {"gate","Шумодав",-80,-30,-80,"дБ",1},   {"deess","Де-эссер",0,1,.3f,"",1},
   {"cThr","Порог",-40,0,-18,"дБ",1},       {"cRat","Степень",1,10,3,":1",.6f},
   {"cAtk","Атака",1,80,12,"мс",.5f},       {"cRel","Спад",20,500,120,"мс",.5f},
   {"cMk","Усиление",0,12,3,"дБ",1},        {"eqLow","Тепло",-6,6,0,"дБ",1},
   {"eqMud","Муть",-10,4,-2,"дБ",1},        {"eqPres","Присутств.",-6,8,2,"дБ",1},
   {"eqAir","Воздух",-4,10,2,"дБ",1},       {"sat","Насыщ.",0,1,.15f,"",1},
   {"revMix","Реверб",0,1,.15f,"",1},       {"revSize","Размер",0,1,.5f,"",1},
   {"revPre","Предзадержка",0,120,25,"мс",1},{"delMix","Дилей",0,1,.1f,"",1},
   {"delFb","Обр. связь",0,.9f,.3f,"",1},   {"delNote","Нота",0,5,1,"",1},
   {"duck","Прижим",0,1,.5f,"",1},          {"outGain","Выход",-12,12,0,"дБ",1},
   {"rider","Авто-уровень",0,1,0,"",1},     {"over","Над битом",-6,12,3,"дБ",1},
   {"bpm","Темп",40,220,120,"уд/мин",1},
   {"disDrive","Драйв",0,1,0,"",1},{"disTone","Тон",500,16000,8000,"Гц",.4f},{"disMix","Микс",0,1,.5f,"",1},{"disType","Тип",0,3,0,"",1},
   {"bpmAuto","Темп из проекта",0,1,1,"",1},{"mode","Режим",0,2,0,"",1},
   {"cvAmt","Количество",0,1,.6f,"",1},{"cvMax","Макс. вырез",0,18,9,"дБ",1},{"cvLo","От частоты",40,2000,120,"Гц",.4f},{"cvHi","До частоты",2000,18000,9000,"Гц",.4f},
   {"cvSens","Чувствит.",-70,-20,-48,"дБ",1},{"cvAtk","Атака",1,100,12,"мс",.5f},{"cvRel","Спад",20,600,140,"мс",.5f},{"cvSharp","Резкость",0,1,.5f,"",1},
   {"alOn","Выравнивание",0,1,0,"",1},{"alAmt","Сила",0,1,1,"",1},
   {"tOn","Автотюн",0,1,0,"",1},{"tAmt","Коррекция",0,1,1,"",1},{"tSpeed","Скорость",0,400,25,"мс",.5f},{"tVib","Вибрато",0,1,.6f,"",1},{"tMix","Микс",0,1,1,"",1},
   {"tForm","Форманты",0,1,1,"",1},{"tMask","Маска",0,4095,0xAB5,"",1},{"tRoot","Тоника",0,11,0,"",1},{"tScale","Лад",0,9,1,"",1},{"tRef","Строй A",430,450,440,"Гц",1}};
   for(int i=0;i<12;++i) v.push_back({oid[i],onm[i],-50,50,0,"цент",1});
   v.push_back({"revDecay","Затухание",.2f,10,1.8f,"с",.5f}); v.push_back({"role","Роль",0,2,0,"",1}); v.push_back({"link","Связь",0,8,0,"",1});
   v.push_back({"mTarget","Громкость",-20,-5,-14,"LUFS",1}); v.push_back({"mAuto","Авто",0,1,1,"",1}); v.push_back({"mComp","Клей",0,1,.3f,"",1}); v.push_back({"mWidth","Ширина",0,2,1,"",1});
   v.push_back({"mMono","Моно-бас",20,300,120,"Гц",.5f}); v.push_back({"mSat","Насыщение",0,1,.1f,"",1}); v.push_back({"mLow","Низ",-6,6,0,"дБ",1}); v.push_back({"mMid","Середина",-4,4,0,"дБ",1});
   v.push_back({"mHigh","Верх",-6,6,0,"дБ",1}); v.push_back({"mCeil","Потолок",-3,-.1f,-1,"дБ",1}); v.push_back({"mIn","Вход",-12,12,0,"дБ",1});
   return v; }();
  return d;
}
inline int pidx(const char* id){ auto& d=pdefs(); for(int i=0;i<(int)d.size();++i) if(!std::strcmp(d[i].id,id)) return i; return -1; }
inline bool isStepParam(const char* id){ for(auto s: {"delNote","disType","bpmAuto","mode","alOn","rider","tOn","tForm","tMask","tRoot","tScale","role","link","mAuto"}) if(!std::strcmp(id,s)) return true; return false; }

struct Preset{ const char* name; int cat; std::vector<std::pair<const char*,float>> o; };
// cat: 0 жанры, 1 голос, 2 RU стили, 3 EN стили
inline const std::vector<Preset>& presets(){
  static const std::vector<Preset> p={
   {"Поп / Чарты",0,{{"hpf",90},{"deess",.45f},{"cThr",-20},{"cRat",3.5f},{"cAtk",8},{"cRel",100},{"cMk",4},{"eqMud",-3},{"eqPres",3},{"eqAir",4},{"sat",.15f},{"revMix",.14f},{"revSize",.45f},{"revPre",25},{"delMix",.1f},{"delFb",.25f},{"delNote",1}}},
   {"Трэп / Хип-хоп",0,{{"hpf",100},{"deess",.5f},{"cThr",-22},{"cRat",4},{"cAtk",5},{"cRel",80},{"cMk",5},{"eqLow",1},{"eqMud",-3},{"eqPres",3},{"eqAir",3},{"sat",.25f},{"revMix",.1f},{"revSize",.35f},{"revPre",15},{"delMix",.18f},{"delFb",.35f},{"delNote",2}}},
   {"R&B / Soul",0,{{"hpf",80},{"deess",.35f},{"cThr",-18},{"cRat",3},{"cAtk",15},{"cRel",150},{"cMk",3},{"eqLow",1.5f},{"eqMud",-2},{"eqPres",1.5f},{"eqAir",3},{"sat",.2f},{"revMix",.22f},{"revSize",.6f},{"revPre",30},{"delMix",.12f},{"delFb",.3f},{"delNote",2}}},
   {"Рок",0,{{"hpf",90},{"deess",.3f},{"cThr",-16},{"cRat",4},{"cAtk",10},{"cRel",90},{"cMk",4},{"eqMud",-2},{"eqPres",4},{"eqAir",1},{"sat",.35f},{"revMix",.12f},{"revSize",.5f},{"revPre",20},{"delMix",.06f},{"delFb",.2f},{"delNote",1}}},
   {"Инди / Lo-fi",0,{{"hpf",110},{"deess",.25f},{"cThr",-15},{"cRat",2.5f},{"cAtk",20},{"cRel",180},{"cMk",2},{"eqLow",2},{"eqMud",-1},{"eqPres",0},{"eqAir",-1},{"sat",.4f},{"revMix",.25f},{"revSize",.6f},{"revPre",35},{"delMix",.15f},{"delFb",.4f},{"delNote",2}}},
   {"EDM / Dance",0,{{"hpf",120},{"deess",.5f},{"cThr",-24},{"cRat",5},{"cAtk",4},{"cRel",60},{"cMk",6},{"eqMud",-4},{"eqPres",4},{"eqAir",5},{"sat",.15f},{"revMix",.2f},{"revSize",.55f},{"revPre",20},{"delMix",.2f},{"delFb",.4f},{"delNote",1}}},
   {"Акустика / Фолк",0,{{"hpf",80},{"deess",.3f},{"cThr",-14},{"cRat",2.5f},{"cAtk",18},{"cRel",160},{"cMk",2},{"eqLow",1},{"eqMud",-1},{"eqPres",1},{"eqAir",2},{"sat",.1f},{"revMix",.2f},{"revSize",.55f},{"revPre",30},{"delMix",.05f},{"delFb",.2f},{"delNote",1}}},
   {"Эстрада / Рус-поп",0,{{"hpf",85},{"deess",.4f},{"cThr",-19},{"cRat",3.5f},{"cAtk",10},{"cRel",110},{"cMk",4},{"eqMud",-3},{"eqPres",3},{"eqAir",3.5f},{"sat",.12f},{"revMix",.18f},{"revSize",.5f},{"revPre",28},{"delMix",.1f},{"delFb",.25f},{"delNote",2}}},
   {"Низкий мужской",1,{{"hpf",70},{"deess",.25f},{"cThr",-18},{"cRat",3},{"cAtk",15},{"cRel",140},{"cMk",3},{"eqLow",-1},{"eqMud",-4},{"eqPres",3},{"eqAir",3},{"sat",.15f}}},
   {"Мужской тенор",1,{{"hpf",90},{"deess",.45f},{"cThr",-18},{"cRat",3},{"cAtk",12},{"cRel",120},{"cMk",3},{"eqMud",-2},{"eqPres",2},{"eqAir",2},{"sat",.15f}}},
   {"Низкий женский",1,{{"hpf",90},{"deess",.35f},{"cThr",-18},{"cRat",3},{"cAtk",12},{"cRel",120},{"cMk",3},{"eqMud",-3},{"eqPres",2},{"eqAir",3},{"sat",.12f}}},
   {"Высокий женский",1,{{"hpf",110},{"deess",.55f},{"cThr",-18},{"cRat",3},{"cAtk",10},{"cRel",110},{"cMk",3},{"eqMud",-1},{"eqPres",1},{"eqAir",2},{"sat",.1f}}},
   {"Речитатив / Рэп",1,{{"hpf",100},{"deess",.5f},{"cThr",-24},{"cRat",4.5f},{"cAtk",4},{"cRel",70},{"cMk",5},{"eqMud",-3},{"eqPres",4},{"eqAir",2},{"sat",.25f},{"revMix",.06f},{"delMix",.08f}}},
   {"Бэк-вокал",1,{{"hpf",150},{"deess",.5f},{"cThr",-26},{"cRat",5},{"cAtk",3},{"cRel",60},{"cMk",5},{"eqMud",-4},{"eqPres",0},{"eqAir",1},{"revMix",.3f},{"revSize",.65f},{"revPre",40},{"delMix",.15f}}},
   {"Скриптонит-стайл",2,{{"hpf",90},{"deess",.5f},{"cThr",-24},{"cRat",4.5f},{"cAtk",5},{"cRel",70},{"cMk",6},{"eqLow",2},{"eqMud",-2},{"eqPres",2},{"eqAir",1},{"sat",.35f},{"revMix",.1f},{"revSize",.4f},{"delMix",.15f},{"delNote",2},{"delFb",.35f}}},
   {"Монеточка-стайл",2,{{"hpf",110},{"deess",.4f},{"cThr",-16},{"cRat",3},{"cAtk",12},{"cRel",120},{"cMk",3},{"eqMud",-2},{"eqPres",3},{"eqAir",4},{"sat",.2f},{"revMix",.15f},{"revSize",.4f},{"delMix",.08f}}},
   {"Zivert-стайл",2,{{"hpf",100},{"deess",.5f},{"cThr",-21},{"cRat",4},{"cAtk",6},{"cRel",90},{"cMk",5},{"eqMud",-3},{"eqPres",3.5f},{"eqAir",5},{"sat",.1f},{"revMix",.16f},{"revSize",.5f},{"delMix",.12f},{"delNote",1},{"delFb",.3f}}},
   {"Макс Корж-стайл",2,{{"hpf",85},{"deess",.35f},{"cThr",-17},{"cRat",3},{"cAtk",14},{"cRel",130},{"cMk",3},{"eqLow",1},{"eqMud",-2},{"eqPres",2},{"eqAir",3},{"sat",.2f},{"revMix",.22f},{"revSize",.6f},{"revPre",30},{"delMix",.1f},{"delNote",1}}},
   {"Баста-стайл",2,{{"hpf",80},{"deess",.4f},{"cThr",-20},{"cRat",3.5f},{"cAtk",10},{"cRel",100},{"cMk",4},{"eqLow",1.5f},{"eqMud",-3},{"eqPres",3},{"eqAir",2},{"sat",.2f},{"revMix",.12f},{"revSize",.45f},{"delMix",.06f}}},
   {"Billie Eilish-стайл",3,{{"hpf",100},{"deess",.3f},{"cThr",-24},{"cRat",4},{"cAtk",12},{"cRel",140},{"cMk",6},{"eqLow",1.5f},{"eqMud",-2},{"eqPres",0},{"eqAir",1.5f},{"sat",.3f},{"revMix",.12f},{"revSize",.35f},{"revPre",10},{"delMix",.05f}}},
   {"The Weeknd-стайл",3,{{"hpf",90},{"deess",.4f},{"cThr",-19},{"cRat",3.5f},{"cAtk",10},{"cRel",120},{"cMk",4},{"eqMud",-2},{"eqPres",3},{"eqAir",4},{"sat",.2f},{"revMix",.28f},{"revSize",.7f},{"revPre",35},{"delMix",.22f},{"delNote",2},{"delFb",.4f}}},
   {"Drake-стайл",3,{{"hpf",90},{"deess",.45f},{"cThr",-21},{"cRat",4},{"cAtk",8},{"cRel",90},{"cMk",4.5f},{"eqLow",.5f},{"eqMud",-3},{"eqPres",2.5f},{"eqAir",2},{"sat",.15f},{"revMix",.12f},{"revSize",.45f},{"delMix",.12f},{"delNote",2}}},
   {"Dua Lipa-стайл",3,{{"hpf",100},{"deess",.5f},{"cThr",-22},{"cRat",4},{"cAtk",6},{"cRel",80},{"cMk",5},{"eqMud",-3},{"eqPres",3.5f},{"eqAir",4.5f},{"sat",.15f},{"revMix",.1f},{"revSize",.4f},{"delMix",.1f},{"delNote",1}}},
   {"Post Malone-стайл",3,{{"hpf",90},{"deess",.45f},{"cThr",-22},{"cRat",4},{"cAtk",7},{"cRel",90},{"cMk",5},{"eqLow",1.5f},{"eqMud",-2},{"eqPres",2},{"eqAir",2},{"sat",.35f},{"revMix",.2f},{"revSize",.5f},{"delMix",.18f},{"delNote",2},{"delFb",.35f}}}
   ,{"Моргенштерн-стайл",2,{{"hpf",100},{"deess",.55f},{"cThr",-25},{"cRat",5},{"cAtk",4},{"cRel",65},{"cMk",6},{"eqLow",1.5f},{"eqMud",-3},{"eqPres",3.5f},{"eqAir",3},{"sat",.4f},{"revMix",.1f},{"revSize",.35f},{"revPre",12},{"delMix",.16f},{"delFb",.3f},{"delNote",2}}},
   {"Jah Khalib-стайл",2,{{"hpf",80},{"deess",.4f},{"cThr",-19},{"cRat",3.5f},{"cAtk",12},{"cRel",120},{"cMk",4},{"eqLow",2},{"eqMud",-2.5f},{"eqPres",2},{"eqAir",2.5f},{"sat",.25f},{"revMix",.2f},{"revSize",.55f},{"revPre",28},{"delMix",.12f},{"delFb",.3f},{"delNote",2}}},
   {"Элджей-стайл",2,{{"hpf",100},{"deess",.45f},{"cThr",-21},{"cRat",4},{"cAtk",8},{"cRel",100},{"cMk",5},{"eqLow",1},{"eqMud",-3},{"eqPres",2},{"eqAir",4.5f},{"sat",.2f},{"revMix",.26f},{"revSize",.7f},{"revPre",30},{"delMix",.22f},{"delFb",.42f},{"delNote",2}}},
   {"Ariana Grande-стайл",3,{{"hpf",110},{"deess",.55f},{"cThr",-20},{"cRat",3.5f},{"cAtk",7},{"cRel",90},{"cMk",4},{"eqMud",-3},{"eqPres",2.5f},{"eqAir",5.5f},{"sat",.08f},{"revMix",.2f},{"revSize",.55f},{"revPre",25},{"delMix",.1f},{"delFb",.25f},{"delNote",1}}},
   {"Ed Sheeran-стайл",3,{{"hpf",85},{"deess",.35f},{"cThr",-16},{"cRat",3},{"cAtk",15},{"cRel",140},{"cMk",3},{"eqLow",1},{"eqMud",-1.5f},{"eqPres",2},{"eqAir",2},{"sat",.12f},{"revMix",.14f},{"revSize",.4f},{"revPre",18},{"delMix",.06f},{"delFb",.2f},{"delNote",1}}},
   {"Travis Scott-стайл",3,{{"hpf",95},{"deess",.5f},{"cThr",-23},{"cRat",4.5f},{"cAtk",5},{"cRel",80},{"cMk",5.5f},{"eqLow",1.5f},{"eqMud",-3},{"eqPres",1.5f},{"eqAir",2},{"sat",.38f},{"revMix",.3f},{"revSize",.8f},{"revPre",40},{"delMix",.26f},{"delFb",.45f},{"delNote",2}}}
  };
  return p;
}
