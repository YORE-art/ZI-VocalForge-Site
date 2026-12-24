#pragma once
#include <array>
struct ParamSpec { double min,max,step,def; const char* name; const char* choices; };
inline constexpr ParamSpec specs[] = {
  {0,0,0,0,"",""},
  {30, 500, 1, 88, "Cross Low (Hz)", ""}, // 1
  {600, 12000, 1, 2500, "Cross High (Hz)", ""}, // 2
  {-18, 18, 0.1, 0, "Input (dB)", ""}, // 3
  {0, 100, 1, 65, "Band wet (%)", ""}, // 4
  {-24, 12, 0.1, 0, "Output (dB)", ""}, // 5
  {0, 18, 0.1, 6, "Max upward gain (dB)", ""}, // 6
  {0, 18, 0.1, 6, "Knee (dB)", ""}, // 7
  {-72, 0, 0.1, -36, "LOW Up threshold (dB)", ""}, // 8
  {1, 12, 0.1, 1, "LOW Up ratio", ""}, // 9
  {-72, 0, 0.1, -20, "LOW Down threshold (dB)", ""}, // 10
  {1, 20, 0.1, 3, "LOW Down ratio", ""}, // 11
  {0.1, 100, 0.1, 8, "LOW Attack (ms)", ""}, // 12
  {5, 1000, 0.01, 110, "LOW Release (ms)", ""}, // 13
  {0, 100, 1, 0, "LOW Saturation (%)", ""}, // 14
  {-18, 18, 0.1, 0, "LOW Trim (dB)", ""}, // 15
  {0, 200, 1, 100, "LOW Width (%)", ""}, // 16
  {-72, 0, 0.1, -36, "MID Up threshold (dB)", ""}, // 17
  {1, 12, 0.1, 1, "MID Up ratio", ""}, // 18
  {-72, 0, 0.1, -21, "MID Down threshold (dB)", ""}, // 19
  {1, 20, 0.1, 2.4, "MID Down ratio", ""}, // 20
  {0.1, 100, 0.1, 12, "MID Attack (ms)", ""}, // 21
  {5, 1000, 0.01, 120, "MID Release (ms)", ""}, // 22
  {0, 100, 1, 0, "MID Saturation (%)", ""}, // 23
  {-18, 18, 0.1, 0, "MID Trim (dB)", ""}, // 24
  {0, 200, 1, 100, "MID Width (%)", ""}, // 25
  {-72, 0, 0.1, -40, "HIGH Up threshold (dB)", ""}, // 26
  {1, 12, 0.1, 2.5, "HIGH Up ratio", ""}, // 27
  {-72, 0, 0.1, -22, "HIGH Down threshold (dB)", ""}, // 28
  {1, 20, 0.1, 3, "HIGH Down ratio", ""}, // 29
  {0.1, 100, 0.1, 5, "HIGH Attack (ms)", ""}, // 30
  {5, 1000, 0.01, 85, "HIGH Release (ms)", ""}, // 31
  {0, 100, 1, 0, "HIGH Saturation (%)", ""}, // 32
  {-18, 18, 0.1, 0, "HIGH Trim (dB)", ""}, // 33
  {0, 200, 1, 100, "HIGH Width (%)", ""}, // 34
  {-48, 0, 0.01, -29.5, "MASTER threshold (dB)", ""}, // 35
  {1, 20, 0.1, 1.5, "MASTER ratio", ""}, // 36
  {0.1, 100, 0.1, 15, "MASTER attack (ms)", ""}, // 37
  {5, 1000, 0.01, 120, "MASTER release (ms)", ""}, // 38
  {0, 100, 1, 0, "MASTER saturation (%)", ""}, // 39
  {0, 100, 1, 100, "MASTER wet (%)", ""}, // 40
  {0, 5, 1, 0, "Band listen", "All,Low,Mid,High,Body,Presence"}, // 41
  {0, 1, 1, 0, "LOW Curve mode", "Thresholds,Custom nodes"}, // 42
  {-36, 18, 0.1, 6, "LOW Node -54 dB gain", ""}, // 43
  {-36, 18, 0.1, 0, "LOW Node -36 dB gain", ""}, // 44
  {-36, 18, 0.1, -1.3, "LOW Node -18 dB gain", ""}, // 45
  {-36, 18, 0.1, -13.3, "LOW Node 0 dB gain", ""}, // 46
  {0, 1, 1, 0, "MID Curve mode", "Thresholds,Custom nodes"}, // 47
  {-36, 18, 0.1, 0, "MID Node -54 dB gain", ""}, // 48
  {-36, 18, 0.1, 0, "MID Node -36 dB gain", ""}, // 49
  {-36, 18, 0.1, 0, "MID Node -18 dB gain", ""}, // 50
  {-36, 18, 0.1, -7.5, "MID Node 0 dB gain", ""}, // 51
  {0, 1, 1, 0, "HIGH Curve mode", "Thresholds,Custom nodes"}, // 52
  {-36, 18, 0.1, 6, "HIGH Node -54 dB gain", ""}, // 53
  {-36, 18, 0.1, 0, "HIGH Node -36 dB gain", ""}, // 54
  {-36, 18, 0.1, -4.5, "HIGH Node -18 dB gain", ""}, // 55
  {-36, 18, 0.1, -18, "HIGH Node 0 dB gain", ""}, // 56
  {0, 1, 1, 0, "MASTER Curve mode", "Thresholds,Custom nodes"}, // 57
  {-36, 18, 0.1, 0, "MASTER Node -54 dB gain", ""}, // 58
  {-36, 18, 0.1, 0, "MASTER Node -36 dB gain", ""}, // 59
  {-36, 18, 0.1, 0, "MASTER Node -18 dB gain", ""}, // 60
  {-36, 18, 0.1, -4, "MASTER Node 0 dB gain", ""}, // 61
  {0, 9, 1, 0, "VIEW / Page", "Global,Low,Mid,High,Master,Quality,Simple,Engine,Body,Presence"}, // 62
  {0, 1, 1, 0, "Engine mode", "Live,Studio"}, // 63
  {0, 10, 0.1, 3, "Studio lookahead (ms)", ""}, // 64
  {0, 3, 1, 0, "Studio oversampling", "1x,2x,4x,8x"}, // 65
  {0, 1, 1, 0, "Legacy Tone EQ (inactive)", "Off,On"}, // 66
  {-6, 6, 0.1, 0, "Legacy Warmth 150 Hz (inactive)", ""}, // 67
  {-6, 6, 0.1, 0, "Legacy Body 350 Hz (inactive)", ""}, // 68
  {-6, 6, 0.1, 0, "Legacy Presence 3000 Hz (inactive)", ""}, // 69
  {-6, 6, 0.1, 0, "Legacy Air 12000 Hz (inactive)", ""}, // 70
  {0, 100, 1, 100, "Overall Amount (%)", ""}, // 71
  {0, 4, 1, 0, "Dynamic Macro style", "Manual / Legacy,Smooth,Density,Clarity,Natural"}, // 72
  {0, 100, 1, 50, "Dynamic Macro intensity (%)", ""}, // 73
  {0, 1, 1, 1, "Dynamics algorithm", "Classic,Adaptive"}, // 74
  {0, 4, 0.01, 0, "Manual macro makeup cap (dB)", ""}, // 75
  {0, 1, 0.01, 0, "Manual master relief", ""}, // 76
  {0, 1, 1, 0, "Calibration enabled", "Off,On"}, // 77
  {-24, 12, 0.1, 0, "Calibration input gain (dB)", ""}, // 78
  {0, 3, 0.1, 0, "Calibration low peak control (dB)", ""}, // 79
  {0, 3, 0.1, 0, "Calibration high peak control (dB)", ""}, // 80
  {0, 2, 0.1, 0, "Calibration master peak control (dB)", ""}, // 81
  {0.25, 1, 0.01, 1, "Calibration upward protection", ""}, // 82
  {0, 1, 1, 1, "Sound Engine 2", "Legacy,Enhanced"}, // 83
  {0, 100, 1, 0, "Dynamic de-harsh (%)", ""}, // 84
  {0, 100, 1, 0, "Spectral balance (%)", ""}, // 85
  {0, 1, 1, 0, "Auto gain match", "Off,On"}, // 86
  {-6, -0.5, 0.1, -1, "Legacy Peak ceiling (dBFS) (inactive)", ""}, // 87
  {0, 2, 1, 0, "Audition", "Processed,Matched dry,Delta"}, // 88
  {-48, 48, 0.1, 0, "Calibration master threshold offset (dB)", ""}, // 89 (host ID p92)
  {-24, 12, 0.1, 0, "Simple output gain (dB)", ""}, // 90 (p93)
  {0, 4, 1, 0, "Simple profile", "Smooth,Density,Clarity,Natural,Vocal Density"}, // 91 (p94)
  {0, 1, 1, 0, "Advanced band count", "3 bands,5 bands"}, // 92
  {0, 1, 1, 0, "Simple band count", "3 bands,5 bands"}, // 93
  {-72, 0, 0.1, -35, "BODY Up threshold (dB)", ""},
  {1, 12, 0.1, 1.8, "BODY Up ratio", ""},
  {-72, 0, 0.1, -23, "BODY Down threshold (dB)", ""},
  {1, 20, 0.1, 2, "BODY Down ratio", ""},
  {0.1, 100, 0.1, 15, "BODY Attack (ms)", ""},
  {5, 1000, 0.01, 155, "BODY Release (ms)", ""},
  {0, 100, 1, 0, "BODY Saturation (%)", ""},
  {-18, 18, 0.1, 0, "BODY Trim (dB)", ""},
  {0, 200, 1, 100, "BODY Width (%)", ""},
  {0, 1, 1, 0, "BODY Curve mode", "Thresholds,Custom nodes"},
  {-36, 18, 0.1, 0, "BODY Node -54 dB gain", ""},
  {-36, 18, 0.1, 0, "BODY Node -36 dB gain", ""},
  {-36, 18, 0.1, 0, "BODY Node -18 dB gain", ""},
  {-36, 18, 0.1, 0, "BODY Node 0 dB gain", ""},
  {-72, 0, 0.1, -44, "PRESENCE Up threshold (dB)", ""},
  {1, 12, 0.1, 1, "PRESENCE Up ratio", ""},
  {-72, 0, 0.1, -26, "PRESENCE Down threshold (dB)", ""},
  {1, 20, 0.1, 2.5, "PRESENCE Down ratio", ""},
  {0.1, 100, 0.1, 5, "PRESENCE Attack (ms)", ""},
  {5, 1000, 0.01, 100, "PRESENCE Release (ms)", ""},
  {0, 100, 1, 0, "PRESENCE Saturation (%)", ""},
  {-18, 18, 0.1, 0, "PRESENCE Trim (dB)", ""},
  {0, 200, 1, 100, "PRESENCE Width (%)", ""},
  {0, 1, 1, 0, "PRESENCE Curve mode", "Thresholds,Custom nodes"},
  {-36, 18, 0.1, 0, "PRESENCE Node -54 dB gain", ""},
  {-36, 18, 0.1, 0, "PRESENCE Node -36 dB gain", ""},
  {-36, 18, 0.1, 0, "PRESENCE Node -18 dB gain", ""},
  {-36, 18, 0.1, 0, "PRESENCE Node 0 dB gain", ""},
  {-18, 18, 0.1, 0, "Simple 3-band Low threshold offset (dB)", ""},
  {-18, 18, 0.1, 0, "Simple 3-band Mid threshold offset (dB)", ""},
  {-18, 18, 0.1, 0, "Simple 3-band High threshold offset (dB)", ""},
  {-18, 18, 0.1, 0, "Simple 5-band Low threshold offset (dB)", ""},
  {-18, 18, 0.1, 0, "Simple 5-band Mid threshold offset (dB)", ""},
  {-18, 18, 0.1, 0, "Simple 5-band High threshold offset (dB)", ""},
  {-18, 18, 0.1, 0, "Simple 5-band Body threshold offset (dB)", ""},
  {-18, 18, 0.1, 0, "Simple 5-band Presence threshold offset (dB)", ""},
  {0, 1, 1, 0, "Curve engine", "Legacy,Contour"}, // 130
  {-18, 18, 0.1, 5, "LOW Pre gain (dB)", ""},
  {0, 100, 0.01, 10, "LOW Sustain (ms)", ""},
  {0, 1000, 0.01, 0, "LOW Release 2 (ms)", ""},
  {-12, 12, 0.1, 5.4, "LOW Soft saturation ceiling (dB)", ""},
  {1, 8, 1, 2, "LOW Attack / Release 2 shape", ""},
  {1, 8, 1, 3, "LOW Release shape", ""},
  {-18, 18, 0.1, 6.4, "MID Pre gain (dB)", ""},
  {0, 100, 0.01, 3.31, "MID Sustain (ms)", ""},
  {0, 1000, 0.01, 0, "MID Release 2 (ms)", ""},
  {-12, 12, 0.1, 0, "MID Soft saturation ceiling (dB)", ""},
  {1, 8, 1, 2, "MID Attack / Release 2 shape", ""},
  {1, 8, 1, 3, "MID Release shape", ""},
  {-18, 18, 0.1, 6.9, "HIGH Pre gain (dB)", ""},
  {0, 100, 0.01, 2.18, "HIGH Sustain (ms)", ""},
  {0, 1000, 0.01, 0, "HIGH Release 2 (ms)", ""},
  {-12, 12, 0.1, 0, "HIGH Soft saturation ceiling (dB)", ""},
  {1, 8, 1, 2, "HIGH Attack / Release 2 shape", ""},
  {1, 8, 1, 3, "HIGH Release shape", ""},
  {-18, 18, 0.1, 0, "MASTER Pre gain (dB)", ""},
  {0, 100, 0.01, 3.2, "MASTER Sustain (ms)", ""},
  {0, 1000, 0.01, 60.16, "MASTER Release 2 (ms)", ""},
  {-12, 12, 0.1, 0, "MASTER Soft saturation ceiling (dB)", ""},
  {1, 8, 1, 2, "MASTER Attack / Release 2 shape", ""},
  {1, 8, 1, 3, "MASTER Release shape", ""},
  {0, 200, 1, 20, "Low cut (Hz)", ""}, // 155
  {-18, 18, 0.1, 0, "MASTER post gain (dB)", ""}, // 156

  {0, 1, 1, 1, "Low crossover slope", "12 dB/oct,24 dB/oct"}, // 157
  {0, 1, 1, 1, "High crossover slope", "12 dB/oct,24 dB/oct"},
  {0, 1, 1, 0, "Crossover phase", "Minimum phase,Linear phase"},
  {0, 200, 1, 100, "MASTER Width (%)", ""},
  {0, 3, 1, 0, "LOW Processing", "On,Comp off,Muted,Off"},
  {0, 1, 1, 0, "LOW Detector", "Peak,RMS"},
  {0, 1, 1, 0, "LOW Saturation type", "Type A,Type B"},
  {0, 1, 1, 0, "LOW Contour shape", "Reference curve,Editable curve"},
  {0, 3, 1, 0, "MID Processing", "On,Comp off,Muted,Off"},
  {0, 1, 1, 0, "MID Detector", "Peak,RMS"},
  {0, 1, 1, 0, "MID Saturation type", "Type A,Type B"},
  {0, 1, 1, 0, "MID Contour shape", "Reference curve,Editable curve"},
  {0, 3, 1, 0, "HIGH Processing", "On,Comp off,Muted,Off"},
  {0, 1, 1, 0, "HIGH Detector", "Peak,RMS"},
  {0, 1, 1, 0, "HIGH Saturation type", "Type A,Type B"},
  {0, 1, 1, 0, "HIGH Contour shape", "Reference curve,Editable curve"},
  {0, 3, 1, 0, "MASTER Processing", "On,Comp off,Muted,Off"},
  {0, 1, 1, 0, "MASTER Detector", "Peak,RMS"},
  {0, 1, 1, 0, "MASTER Saturation type", "Type A,Type B"},
  {0, 1, 1, 0, "MASTER Contour shape", "Reference curve,Editable curve"},
  {-72, 12, 0.1, -72, "LOW Curve point 1 input (dB)", ""},
  {-48, 48, 0.1, 0, "LOW Curve point 1 gain offset (dB)", ""},
  {-72, 12, 0.1, -54, "LOW Curve point 2 input (dB)", ""},
  {-48, 48, 0.1, 0, "LOW Curve point 2 gain offset (dB)", ""},
  {-72, 12, 0.1, -36, "LOW Curve point 3 input (dB)", ""},
  {-48, 48, 0.1, 0, "LOW Curve point 3 gain offset (dB)", ""},
  {-72, 12, 0.1, -18, "LOW Curve point 4 input (dB)", ""},
  {-48, 48, 0.1, 0, "LOW Curve point 4 gain offset (dB)", ""},
  {-72, 12, 0.1, -6, "LOW Curve point 5 input (dB)", ""},
  {-48, 48, 0.1, 0, "LOW Curve point 5 gain offset (dB)", ""},
  {-72, 12, 0.1, 0, "LOW Curve point 6 input (dB)", ""},
  {-48, 48, 0.1, 0, "LOW Curve point 6 gain offset (dB)", ""},
  {-72, 12, 0.1, 6, "LOW Curve point 7 input (dB)", ""},
  {-48, 48, 0.1, 0, "LOW Curve point 7 gain offset (dB)", ""},
  {-72, 12, 0.1, 12, "LOW Curve point 8 input (dB)", ""},
  {-48, 48, 0.1, 0, "LOW Curve point 8 gain offset (dB)", ""},
  {-72, 12, 0.1, -72, "MID Curve point 1 input (dB)", ""},
  {-48, 48, 0.1, 0, "MID Curve point 1 gain offset (dB)", ""},
  {-72, 12, 0.1, -54, "MID Curve point 2 input (dB)", ""},
  {-48, 48, 0.1, 0, "MID Curve point 2 gain offset (dB)", ""},
  {-72, 12, 0.1, -36, "MID Curve point 3 input (dB)", ""},
  {-48, 48, 0.1, 0, "MID Curve point 3 gain offset (dB)", ""},
  {-72, 12, 0.1, -18, "MID Curve point 4 input (dB)", ""},
  {-48, 48, 0.1, 0, "MID Curve point 4 gain offset (dB)", ""},
  {-72, 12, 0.1, -6, "MID Curve point 5 input (dB)", ""},
  {-48, 48, 0.1, 0, "MID Curve point 5 gain offset (dB)", ""},
  {-72, 12, 0.1, 0, "MID Curve point 6 input (dB)", ""},
  {-48, 48, 0.1, 0, "MID Curve point 6 gain offset (dB)", ""},
  {-72, 12, 0.1, 6, "MID Curve point 7 input (dB)", ""},
  {-48, 48, 0.1, 0, "MID Curve point 7 gain offset (dB)", ""},
  {-72, 12, 0.1, 12, "MID Curve point 8 input (dB)", ""},
  {-48, 48, 0.1, 0, "MID Curve point 8 gain offset (dB)", ""},
  {-72, 12, 0.1, -72, "HIGH Curve point 1 input (dB)", ""},
  {-48, 48, 0.1, 0, "HIGH Curve point 1 gain offset (dB)", ""},
  {-72, 12, 0.1, -54, "HIGH Curve point 2 input (dB)", ""},
  {-48, 48, 0.1, 0, "HIGH Curve point 2 gain offset (dB)", ""},
  {-72, 12, 0.1, -36, "HIGH Curve point 3 input (dB)", ""},
  {-48, 48, 0.1, 0, "HIGH Curve point 3 gain offset (dB)", ""},
  {-72, 12, 0.1, -18, "HIGH Curve point 4 input (dB)", ""},
  {-48, 48, 0.1, 0, "HIGH Curve point 4 gain offset (dB)", ""},
  {-72, 12, 0.1, -6, "HIGH Curve point 5 input (dB)", ""},
  {-48, 48, 0.1, 0, "HIGH Curve point 5 gain offset (dB)", ""},
  {-72, 12, 0.1, 0, "HIGH Curve point 6 input (dB)", ""},
  {-48, 48, 0.1, 0, "HIGH Curve point 6 gain offset (dB)", ""},
  {-72, 12, 0.1, 6, "HIGH Curve point 7 input (dB)", ""},
  {-48, 48, 0.1, 0, "HIGH Curve point 7 gain offset (dB)", ""},
  {-72, 12, 0.1, 12, "HIGH Curve point 8 input (dB)", ""},
  {-48, 48, 0.1, 0, "HIGH Curve point 8 gain offset (dB)", ""},
  {-72, 12, 0.1, -72, "MASTER Curve point 1 input (dB)", ""},
  {-48, 48, 0.1, 0, "MASTER Curve point 1 gain offset (dB)", ""},
  {-72, 12, 0.1, -54, "MASTER Curve point 2 input (dB)", ""},
  {-48, 48, 0.1, 0, "MASTER Curve point 2 gain offset (dB)", ""},
  {-72, 12, 0.1, -36, "MASTER Curve point 3 input (dB)", ""},
  {-48, 48, 0.1, 0, "MASTER Curve point 3 gain offset (dB)", ""},
  {-72, 12, 0.1, -18, "MASTER Curve point 4 input (dB)", ""},
  {-48, 48, 0.1, 0, "MASTER Curve point 4 gain offset (dB)", ""},
  {-72, 12, 0.1, -6, "MASTER Curve point 5 input (dB)", ""},
  {-48, 48, 0.1, 0, "MASTER Curve point 5 gain offset (dB)", ""},
  {-72, 12, 0.1, 0, "MASTER Curve point 6 input (dB)", ""},
  {-48, 48, 0.1, 0, "MASTER Curve point 6 gain offset (dB)", ""},
  {-72, 12, 0.1, 6, "MASTER Curve point 7 input (dB)", ""},
  {-48, 48, 0.1, 0, "MASTER Curve point 7 gain offset (dB)", ""},
  {-72, 12, 0.1, 12, "MASTER Curve point 8 input (dB)", ""},
  {-48, 48, 0.1, 0, "MASTER Curve point 8 gain offset (dB)", ""},
};
inline constexpr int paramCount=240;
using Params=std::array<double,paramCount+1>;
inline Params defaults(){Params p{};for(int i=1;i<=paramCount;++i)p[i]=specs[i].def;return p;}
