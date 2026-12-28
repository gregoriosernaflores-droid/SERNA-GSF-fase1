#pragma once
// Orden de parametros. Los primeros NumSound se guardan en cada preset de fabrica.
enum Id { compOn, sustain, attack, release, compMix, compOut,
          odOn, drive, tone, odLevel, odMix,
          chOn, rate, depth, chMix, width,
          dlOn, dlTime, feedback, dlMix, sync, stereo,
          rvOn, room, decay, damp, rvMix,
          ampOn, model, gain, bass, mid, treble, presence, master,
          eqBass, eqMid, eqTreble, eqPres, NumSound,
          input = NumSound, output, dryWet, gate, bypass, NumParams };

enum Kind { Knob, Switch, List };
struct Info { const char* id; const char* name; Kind kind; float min, max, def; };

inline const Info info[NumParams] = {
 {"compOn","Compressor ON",Switch,0,1,1},{"sustain","Sustain",Knob,0,10,4},{"attack","Attack",Knob,0,10,5},{"release","Release",Knob,0,10,5},{"compMix","Comp Mix",Knob,0,10,8},{"compOut","Comp Output",Knob,-12,12,0},
 {"odOn","Overdrive ON",Switch,0,1,0},{"drive","Drive",Knob,0,10,3},{"tone","Tone",Knob,0,10,5},{"odLevel","OD Level",Knob,0,10,5},{"odMix","OD Mix",Knob,0,10,10},
 {"chOn","Chorus ON",Switch,0,1,1},{"rate","Rate",Knob,0,10,2},{"depth","Depth",Knob,0,10,3},{"chMix","Chorus Mix",Knob,0,10,3},{"width","Width",Knob,0,10,7},
 {"dlOn","Delay ON",Switch,0,1,1},{"time","Time ms",Knob,50,1000,320},{"feedback","Feedback",Knob,0,10,3},{"dlMix","Delay Mix",Knob,0,10,2},{"sync","Sync BPM",List,0,3,0},{"stereo","Stereo",Switch,0,1,1},
 {"rvOn","Reverb ON",Switch,0,1,1},{"room","Room",Knob,0,10,4},{"decay","Decay",Knob,0,10,4},{"damp","Damp",Knob,0,10,5},{"rvMix","Reverb Mix",Knob,0,10,2},
 {"ampOn","Amp ON",Switch,0,1,1},{"model","Modelo",List,0,4,0},{"gain","Gain",Knob,0,10,2},{"bass","Bass",Knob,0,10,5},{"mid","Mid",Knob,0,10,5},{"treble","Treble",Knob,0,10,6},{"presence","Presence",Knob,0,10,5},{"master","Master",Knob,0,10,5},
 {"eqBass","EQ Bass",Knob,-12,12,0},{"eqMid","EQ Mid",Knob,-12,12,0},{"eqTreble","EQ Treble",Knob,-12,12,0},{"eqPres","EQ Presence",Knob,-12,12,0},
 {"input","Input dB",Knob,-24,24,0},{"output","Output dB",Knob,-24,12,0},{"dryWet","Dry/Wet %",Knob,0,100,100},{"gate","Noise Gate",Knob,0,10,0},{"bypass","Bypass",Switch,0,1,0}
};

// Modelos: 0 American Clean, 1 American Bright, 2 Modern Clean, 3 Modern Crunch, 4 Chicha Vintage
struct Preset { const char* name; float v[NumSound]; };
//   compresor        | overdrive      | chorus        | delay                 | reverb       | amp                  | eq global
inline const Preset presets[] = {
 {"Cumbia Sureña Limpia",       {1,4,5,5,8,0, 0,3,5,5,10, 1,2,3,3,7,   1,320,3,2,0,1,   1,4,4,5,2,   1,0,2,5,5,6,5,5,     0,0,1,1}},
 {"CLEAN FENDER",               {1,3,5,5,7,0, 0,3,5,5,10, 0,2,3,2,7,   0,300,2,1,0,1,   1,4,4,4,2.5f,1,0,2,5,4,6,6,5,     0,0,0,1}},
 {"CLEAN IBANEZ",               {1,4,3,4,7,0, 0,3,5,5,10, 0,2,3,2,7,   0,300,2,1,0,1,   1,3,3,5,1.5f,1,2,2,5,6,5,6,5,   0,0,0,0}},
 {"CLEAN CHICHA",               {1,4,5,5,8,0, 0,3,5,5,10, 1,3,5,4.5f,8, 1,360,3.5f,3,0,1, 1,4,4,5,2,  1,4,2,4,6,6,5,5,     0,1,0,0}},
 {"CLEAN CUMBIA SUREÑA",        {1,5,4,4,8,0, 0,3,5,5,10, 1,2,2.5f,2.5f,6, 1,180,1.5f,1.5f,0,0, 1,3,3,5,1.5f, 1,1,2,4,5,7,6,5, -1,0,2,2}},
 {"CLEAN SOLO",                 {1,6,5,6,9,0, 0,3,5,5,10, 1,2,3,2.5f,7, 1,380,3.5f,3,1,1, 1,5,5,5,2.5f, 1,0,3,5,6,5,5,5,    0,1,0,0}},
 {"CLEAN VINTAGE",              {1,3,5,5,6,0, 0,3,5,5,10, 0,2,3,2,6,   1,130,1,2,0,0,   1,5,4,6,2.5f, 1,4,3,5,6,4,3,5,    0,0,-2,-1}},
 {"CLEAN ESTÉREO",              {1,4,5,5,7,0, 0,3,5,5,10, 1,1.5f,4,5,10, 1,420,3,2.5f,0,1, 1,6,5,4,3,   1,0,2,5,5,6,5,5,     0,0,1,1}},
 {"Chicha Clásica",             {1,4,5,5,8,0, 1,1.5f,5,6,4, 1,4,5,4,7,  1,330,4,3.5f,0,0, 1,5,5,5,2.5f, 1,4,3,4,7,6,5,5,     0,1,0,0}},
 {"Cumbia Sureña Profesional",  {1,5,4,5,8,0, 0,3,5,5,10, 1,2,3,3,8,   1,360,3,2.5f,2,1, 1,4,4,5,2,   1,1,2,5,5,6,6,5,     0,0,1,1}},
 {"Fender Cumbia",              {1,4,4,5,8,0, 0,3,5,5,10, 1,2,2,2,6,   1,300,2.5f,2,0,1, 1,4,4,4,2.5f, 1,1,2.5f,5,4,6,6,5, 0,0,1,0}},
 {"Ibanez Chichera",            {1,5,4,5,8,0, 1,2,6,5,5,   1,3.5f,5,4,8, 1,340,3.5f,3,0,1, 1,4,4,5,2,  1,3,3,4,7,6,5,5,     0,1,0,0}},
 {"Guitarra Rítmica",           {1,5,3,3,9,0, 0,3,5,5,10, 0,2,2,2,6,   0,200,1,1,0,0,   1,3,3,5,1.2f, 1,0,2,4,5,6,6,5,    -1,0,1,1}},
 {"Rasgueo Brillante",          {1,5,3,3,8,0, 0,3,5,5,10, 1,2,2,2,7,   0,200,1,1,0,0,   1,3,3,4,1.5f, 1,1,2,4,4,7,7,5,    -2,0,3,2}},
 {"Punteo Romántico",           {1,6,5,6,9,0, 0,3,5,5,10, 1,2,4,3.5f,8, 1,420,4,3.5f,0,1, 1,6,6,5,3,   1,0,2,5,6,5,4,5,     0,1,-1,0}},
 {"Solo Potente",               {1,6,4,5,9,0, 1,5.5f,6,5,8, 0,2,3,2,7,  1,380,3.5f,2.5f,1,1, 1,4,4,5,2, 1,3,4,5,7,6,5,5,     0,2,0,0}},
 {"Chicha Vintage",             {1,4,5,5,7,0, 1,2,4,5,4,   1,4.5f,6,4,6, 1,140,2.5f,3,0,0, 1,5,5,6,3,  1,4,3.5f,4,7,5,4,5,  0,1,-1,-1}},
 {"Cumbia Tropical",            {1,4,4,4,8,0, 0,3,5,5,10, 1,3,4,4,9,   1,250,2.5f,2.5f,3,1, 1,4,4,4,2.5f, 1,2,2,5,5,6,6,5,  1,0,1,1}},
 {"Guitarra Cristalina",        {1,3,5,5,7,0, 0,3,5,5,10, 1,1.5f,2,2.5f,8, 1,300,2,1.5f,0,1, 1,5,5,3,2.5f, 1,1,1.5f,4,4,7,7,5, -1,-1,3,3}}
};
inline constexpr int NumPresets = (int) (sizeof(presets) / sizeof(presets[0]));
