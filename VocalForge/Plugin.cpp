#include <juce_audio_utils/juce_audio_utils.h>
#include "Dsp.h"
#include "Calibration.h"
#include <atomic>
#include <memory>
#include <vector>
using namespace juce;
static String pid(int i){return "p"+String(i>=89?i+3:i);}
static AudioProcessorValueTreeState::ParameterLayout layout(){
 AudioProcessorValueTreeState::ParameterLayout a;
 for(int i=1;i<=paramCount;++i){auto s=specs[i];ParameterID id{pid(i),1};
 if(i==66)a.add(std::make_unique<AudioParameterBool>(id,s.name,s.def!=0));
 else if(*s.choices)a.add(std::make_unique<AudioParameterChoice>(id,s.name,StringArray::fromTokens(s.choices,",",""),int(s.def)));
 else a.add(std::make_unique<AudioParameterFloat>(id,s.name,NormalisableRange<float>(float(s.min),float(s.max),float(s.step)),float(s.def)));
 }return a;
}
class Processor final:public AudioProcessor {
 std::unique_ptr<vf::Engine> engine=std::make_unique<vf::Engine>();
 std::array<std::atomic<float>*,paramCount+1> raw{};
 vf::CalibrationAnalyzer analyzer;double calibrationRate=48000;bool capturing=false;Params captureSettings{},requestedSettings{};
 std::atomic<int> outputCommand{0}; int outputSamples=0;double scanPeak=0;Params scanSettings{};bool scanning=false;
 Params outputRequested{};
 vf::BandAnalyzer bandAnalyzer;bool bandCapturing=false;Params bandCapture{},bandRequested{};
 public:
 AudioProcessorValueTreeState state{*this,nullptr,"VocalForge",layout()};
 std::array<std::atomic<float>,6> levels{},gains{};
 vf::CalibrationExchange calibration;
 vf::BandExchange bandScan;
 static bool sameBandSettings(Params a,Params b){if((a[62]==6)!=(b[62]==6))return false;a[62]=b[62]=0;return a==b;}
 void cancelBands(){bandScan.state.store(0);bandScan.command.store(2);}
 void startBands(){cancelCalibration();cancelOutputScan();bandRequested=vf::activeSource(values());bandScan.progress.store(0);bandScan.state.store(1);bandScan.command.store(1);}
 bool canApplyBands()const{return bandScan.state.load()==2&&sameBandSettings(bandRequested,vf::activeSource(values()));}
 void resetSimpleBands(){cancelBands();auto v=values();bool five=v[93]>.5;for(int b:{0,1,2,4,5})if(b<3||five)set(vf::simpleBandOffset(five,b),0);}
 void applyBands(){if(!canApplyBands())return;auto r=bandScan.read();auto v=values(),q=vf::activeSource(v);bool simple=v[62]==6,five=q[92]>.5;for(int b:{0,1,2,4,5})if((b<3||five)&&r.apply[b]){int i=vf::bandBase(b);if(simple){int id=vf::simpleBandOffset(five,b);set(id,std::clamp(v[id]+r.shift[b],-18.,18.));}else{if(!vf::contour(q))set(i,q[i]+r.shift[b]);set(i+2,q[i+2]+r.shift[b]);}}bandScan.state.store(0);}
 std::atomic<int> outputScanState{0},outputProgress{0}; // 0 idle, 1 running, 2 ready, 3 invalid
 std::atomic<float> suggestedOutput{0};
 void startOutputScan(){cancelBands();outputRequested=vf::activeSource(values());outputProgress.store(0);outputScanState.store(1);outputCommand.store(1);}
 void cancelOutputScan(){outputScanState.store(0);outputCommand.store(2);}
 bool canApplyOutput()const{return outputScanState.load()==2&&outputRequested==vf::activeSource(values());}
 void applyOutputScan(){if(canApplyOutput())set(90,suggestedOutput.load());outputScanState.store(0);}
 void applySimpleSettings(){auto before=values(),manual=vf::applySimple(before);for(int i=1;i<=paramCount;++i)if(i!=62&&before[i]!=manual[i])set(i,manual[i]);set(62,0);}

 std::atomic<float> inputPeak{0},outputPeak{0},deharshGR{0},autoMatch{0};
 void startCalibration(){cancelBands();requestedSettings=vf::activeSource(values());calibration.progress.store(0);calibration.state.store(vf::CalibrationExchange::Waiting);calibration.command.store(1);}
 void cancelCalibration(){calibration.state.store(vf::CalibrationExchange::Idle);calibration.command.store(2);}
 static bool sameCalibrationSettings(Params a,Params b){for(int i=1;i<=paramCount;++i)if(i!=62&&i!=5&&i!=77&&i!=78&&i!=79&&i!=80&&i!=81&&i!=82&&i!=89&&i!=90&&i!=91&&i!=73&&i!=72&&i!=93&&a[i]!=b[i])return false;return true;}
 bool canApply()const{return calibration.state.load()==vf::CalibrationExchange::Ready&&sameCalibrationSettings(requestedSettings,vf::activeSource(values()));}
 void applyCalibration(){auto r=calibration.read();if(!r.valid||!canApply())return;set(89,r.offset);set(77,1);}

 Processor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){for(int i=1;i<=paramCount;++i)raw[i]=state.getRawParameterValue(pid(i));auto v=vf::contourPreset();for(int i=1;i<=paramCount;++i)if(v[i]!=specs[i].def)set(i,v[i]);}
 Params values()const{Params p{};for(int i=1;i<=paramCount;++i)p[i]=raw[i]->load();return p;}
 void set(int i,double v){if(auto* p=state.getParameter(pid(i))){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(float(v)));p->endChangeGesture();}}
 const String getName()const override{return "ZI VocalForge";}
 bool acceptsMidi()const override{return false;}bool producesMidi()const override{return false;}bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return .02;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}const String getProgramName(int)override{return "Vocal Density";}void changeProgramName(int,const String&)override{}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{auto c=l.getMainOutputChannelSet();return (c==AudioChannelSet::mono()||c==AudioChannelSet::stereo())&&l.getMainInputChannelSet()==c;}
 void prepareToPlay(double sr,int)override{calibrationRate=sr;capturing=false;bandCapturing=false;if(bandScan.state.load()==1)bandScan.state.store(0);if(calibration.state.load()==vf::CalibrationExchange::Running)calibration.state.store(vf::CalibrationExchange::Idle);engine->prepare(sr);engine->set(vf::activeSource(values()),true);setLatencySamples(engine->latency());}
 void releaseResources()override{}
 void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{
  ScopedNoDenormals no;bool stopped=true;if(auto* h=getPlayHead())if(auto pos=h->getPosition())stopped=!pos->getIsPlaying()&&!pos->getIsRecording();
  auto q=vf::activeSource(values());engine->set(q,stopped);if(getLatencySamples()!=engine->latency())setLatencySamples(engine->latency());
  auto* l=b.getWritePointer(0);auto* r=b.getNumChannels()>1?b.getWritePointer(1):nullptr;
  int command=calibration.command.exchange(0);if(command==1){captureSettings=q;analyzer.start(calibrationRate,q);capturing=true;calibration.state.store(vf::CalibrationExchange::Running);}else if(command==2){capturing=false;calibration.state.store(vf::CalibrationExchange::Idle);}
  if(capturing&&!sameCalibrationSettings(captureSettings,q)){capturing=false;calibration.publish({});}
  int oc=outputCommand.exchange(0);if(oc==1){scanning=true;outputSamples=0;scanPeak=0;scanSettings=q;}else if(oc==2)scanning=false;
  if(scanning&&(q!=scanSettings||int(q[62])!=6)){scanning=false;outputScanState.store(3);}
  int bc=bandScan.command.exchange(0);if(bc==1){bandCapture=q;bandAnalyzer.start(calibrationRate,q);bandCapturing=true;}else if(bc==2)bandCapturing=false;
  if(bandCapturing&&!sameBandSettings(bandCapture,q)){bandCapturing=false;bandScan.publish({});}
  double ip=0,op=0;
  for(int n=0;n<b.getNumSamples();++n){auto x=engine->run({l[n],r?r[n]:l[n]});if(capturing&&!analyzer.complete())analyzer.push(*engine);if(bandCapturing&&!bandAnalyzer.complete())bandAnalyzer.push(*engine);l[n]=float(x.l);if(r)r[n]=float(x.r);ip=std::max(ip,engine->inPeak);op=std::max(op,engine->outPeak);}
  if(scanning){scanPeak=std::max(scanPeak,op);outputSamples+=b.getNumSamples();outputProgress.store(std::min(100,int(100*outputSamples/(8*calibrationRate))));if(outputSamples>=8*calibrationRate){scanning=false;if(scanPeak>vf::amp(-55)){suggestedOutput.store(float(vf::outputRecommendation(scanPeak,q[5])));outputScanState.store(2);}else outputScanState.store(3);}}
  if(capturing){calibration.progress.store(analyzer.progress());if(analyzer.complete()){capturing=false;calibration.publish(analyzer.result());}}
  if(bandCapturing){bandScan.progress.store(bandAnalyzer.progress());if(bandAnalyzer.complete()){bandCapturing=false;bandScan.publish(bandAnalyzer.result());}}
  float decay=float(std::exp(-b.getNumSamples()/(calibrationRate*.35)));
  inputPeak.store(std::max(float(ip),inputPeak.load()*decay));outputPeak.store(std::max(float(op),outputPeak.load()*decay));
  deharshGR.store(float(engine->harshGR));autoMatch.store(float(engine->matching));
  for(int i=0;i<6;++i){levels[i].store(float(engine->stages[i].level));gains[i].store(float(engine->stages[i].gdb));}
 }
 bool hasEditor()const override{return true;}AudioProcessorEditor* createEditor()override;
 void getStateInformation(MemoryBlock& b)override{auto snapshot=state.copyState();snapshot.setProperty("independentModes",true,nullptr);if(auto xml=snapshot.createXml())copyXmlToBinary(*xml,b);}
 void setStateInformation(const void* d,int n)override{if(auto xml=getXmlFromBinary(d,n))if(xml->hasTagName(state.state.getType())){auto tree=ValueTree::fromXml(*xml);for(int i=89;i<=91;++i){auto obsolete=tree.getChildWithProperty("id","p"+String(i));if(obsolete.isValid())tree.removeChild(obsolete,nullptr);}if(!tree.getChildWithProperty("id",pid(89)).isValid()){auto old=tree.getChildWithProperty("id",pid(77));if(old.isValid())old.setProperty("value",0,nullptr);}for(int i=72;i<=paramCount;++i)if(!tree.getChildWithProperty("id",pid(i)).isValid()){ValueTree v("PARAM");v.setProperty("id",pid(i),nullptr);v.setProperty("value",i==74?0.:specs[i].def,nullptr);tree.addChild(v,-1,nullptr);}bool oldBank=!tree.hasProperty("independentModes");state.replaceState(tree);if(oldBank){auto v=values();if(v[72]>0){auto m=vf::commitMacro(v);for(int i=1;i<=76;++i)if(i!=62&&i!=73&&v[i]!=m[i])set(i,m[i]);set(91,v[72]-1);set(72,0);}set(90,v[5]);}state.state.setProperty("independentModes",true,nullptr);}}
};

static const char* helpFor(int id){
 if(id==157||id==158)return "Minimum-phase crossover rolloff. 12 or 24 dB/octave. Linear phase uses a complementary symmetric FIR instead.";
 if(id==159)return "Studio mode: optional linear-phase crossover, adds 512 samples. Stop transport to apply; minimum-phase has no extra FIR delay.";
 if(id==160)return "Master stereo width: zero mono, 100% original, 200% wide.";
 if(id>=161&&id<=176){switch((id-161)%4){case 0:return "On: full band processing. Comp off: gain, saturation and width only. Muted: silence. Off: phase-matched unprocessed band.";case 1:return "Peak detection or RMS averaging with the Sustain time window.";case 2:return "Two independent soft saturation shapes; A preserves Vocal Density's original sound.";case 3:return "Reference contour or draggable custom contour points.";} }
 if(id>=177)return "Contour node input position or gain offset.";
 if(id==130)return "Contour dynamics engine or earlier VocalForge dynamics.";
 if(id==155)return "Low-cut filter before the frequency split; zero disables it.";
 if(id==156)return "Independent post-compression master gain.";
 if(id>=131&&id<=154){switch((id-131)%6){
 case 0:return "Gain before the detector and dynamic curve.";
 case 1:return "Peak-detector persistence window in milliseconds.";
 case 2:return "Secondary recovery envelope; zero disables it.";
 case 3:return "Ceiling of the per-stage soft saturator, not a final output limiter.";
 case 4:return "Envelope shape control for attack and secondary recovery.";
 case 5:return "Primary recovery shape control.";
 }}
 
 if(id>=94&&id<=121){int offset=(id-94)%14;return helpFor(offset<9?17+offset:47+offset-9);}
 switch(id){
case 1: return "Frequency separating Low and Mid. Higher values move more bass into the Low band.";
case 2: return "Frequency separating Mid and High. Lower values move more vocal presence into High.";
case 3: return "Manual input trim before dynamics. Calibration never changes this setting.";
case 4: return "Blend of three-band dynamics with dry, phase-matched audio.";
case 5: return "Final output gain. No built-in output limiter; keep final hardware/export peaks below 0 dBFS.";
case 6: return "Maximum added gain from upward compression. Lower to avoid lifting background noise.";
case 7: return "Soft knee width. Higher values make the transition into compression gentler.";
case 8: return "Upward threshold. Quiet signals below it receive lift; higher affects more sound.";
case 9: return "Upward ratio. Higher lifts quiet detail more, including background noise.";
case 10: return "Downward threshold. Peaks above it are reduced; lower means more compression.";
case 11: return "Downward ratio. Higher means stronger peak control.";
case 12: return "Attack time. Shorter reacts faster; longer preserves transients.";
case 13: return "Release time. Shorter recovers faster; longer smooths changes.";
case 14: return "Harmonic saturation amount for this band. Higher adds colour and peak rounding.";
case 15: return "Level trim for this band after compression.";
case 16: return "Stereo width of this band. 100% unchanged; 0% mono; above 100% wider.";
case 17: return "Upward threshold. Quiet signals below it receive lift; higher affects more sound.";
case 18: return "Upward ratio. Higher lifts quiet detail more, including background noise.";
case 19: return "Downward threshold. Peaks above it are reduced; lower means more compression.";
case 20: return "Downward ratio. Higher means stronger peak control.";
case 21: return "Attack time. Shorter reacts faster; longer preserves transients.";
case 22: return "Release time. Shorter recovers faster; longer smooths changes.";
case 23: return "Harmonic saturation amount for this band. Higher adds colour and peak rounding.";
case 24: return "Level trim for this band after compression.";
case 25: return "Stereo width of this band. 100% unchanged; 0% mono; above 100% wider.";
case 26: return "Upward threshold. Quiet signals below it receive lift; higher affects more sound.";
case 27: return "Upward ratio. Higher lifts quiet detail more, including background noise.";
case 28: return "Downward threshold. Peaks above it are reduced; lower means more compression.";
case 29: return "Downward ratio. Higher means stronger peak control.";
case 30: return "Attack time. Shorter reacts faster; longer preserves transients.";
case 31: return "Release time. Shorter recovers faster; longer smooths changes.";
case 32: return "Harmonic saturation amount for this band. Higher adds colour and peak rounding.";
case 33: return "Level trim for this band after compression.";
case 34: return "Stereo width of this band. 100% unchanged; 0% mono; above 100% wider.";
case 35: return "Base Master threshold. Calibration adds a fixed offset; see the calibration page for the effective threshold.";
case 36: return "Master compression ratio. Higher values restrain loud peaks more.";
case 37: return "Master attack. Shorter catches peaks sooner; longer lets transients through.";
case 38: return "Master release. Shorter recovers faster; longer is smoother.";
case 39: return "Master saturation. Adds gentle harmonic colour; higher can sound denser.";
case 40: return "Blend of full-band processing with the dry master signal.";
case 41: return "Audition one frequency band or listen to the full mix.";
case 42: return "Thresholds uses ratios; Custom nodes lets you draw gain at four input levels.";
case 43: return "Gain at -54 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 44: return "Gain at -36 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 45: return "Gain at -18 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 46: return "Gain at 0 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 47: return "Thresholds uses ratios; Custom nodes lets you draw gain at four input levels.";
case 48: return "Gain at -54 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 49: return "Gain at -36 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 50: return "Gain at -18 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 51: return "Gain at 0 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 52: return "Thresholds uses ratios; Custom nodes lets you draw gain at four input levels.";
case 53: return "Gain at -54 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 54: return "Gain at -36 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 55: return "Gain at -18 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 56: return "Gain at 0 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 57: return "Thresholds uses ratios; Custom nodes lets you draw gain at four input levels.";
case 58: return "Gain at -54 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 59: return "Gain at -36 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 60: return "Gain at -18 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 61: return "Gain at 0 dB input. Raise to lift that level; lower to attenuate. Double-click resets.";
case 62: return "Switch between detailed views and the one-knob Simple view.";
case 63: return "Live is zero-latency. Studio adds lookahead and optional oversampling.";
case 64: return "Studio preview time in milliseconds. More lookahead adds delay; stop transport to apply.";
case 65: return "Saturation oversampling reduces aliasing. Higher settings use more CPU; Studio only.";
case 71: return "Overall dynamics strength. 0% dry dynamics, 100% full preset. Output gain stays independent.";
case 90: return "Independent Simple output trim. Output analysis changes only this knob.";
case 91: return "Select the Simple dynamics profile independently of Advanced.";
case 72: return "Choose an independent dynamics profile. Manual / Legacy uses your current manual settings.";
case 73: return "Dynamic intensity changes thresholds, ratios, saturation and makeup, not wet/dry mix.";
case 75: return "Maximum automatic makeup gain retained from the macro; zero disables it.";
case 76: return "Strength of adaptive master relief as bands compress; zero disables it.";
case 83: return "Enhanced adds gentler saturation, spectral balance and dynamic de-harsh. Legacy disables those enhancements.";
case 84: return "Dynamically reduces excessive 3.65 and 7.1 kHz energy. No static treble cut; macro intensity also scales this.";
case 85: return "Bounded attenuation of dominant low or high bands. Keeps the original crossovers.";
case 86: return "Slow RMS gain matching to phase-aligned dry input, bounded to +/-6 dB. Not LUFS normalization.";
case 88: return "Compare processed, approximately level-matched dry, or processed-minus-dry difference. No automatic output limiting.";
case 74: return "Classic keeps the original dynamics; Adaptive uses dual detection, program-dependent gain, quiet-signal protection and coupled bands. Same PDC.";
default:return "";}}
static const char* helpButton(const String& t){
 if(t=="SAVE PRESET")return "Save the current settings to a named VocalForge preset file.";
 if(t=="LOAD PRESET")return "Recall a saved VocalForge preset file.";
 if(t=="PRESET FOLDER")return "Open the saved preset folder to rename, share or delete your preset files.";
if(t=="GLOBAL")return "Overall gain, crossovers, band audition and presets.";
if(t=="LOW")return "Adjust the low-frequency dynamics and colour.";
if(t=="BODY")return "88–350 Hz: vocal weight and warmth.";
if(t=="PRES.")return "2.5–6.5 kHz: articulation and presence.";
if(t=="MID")return "Adjust the mid-frequency dynamics and vocal body.";
if(t=="HIGH")return "Adjust the high-frequency dynamics and detail.";
if(t=="MASTER")return "Adjust full-band compression and saturation.";
if(t=="ENGINE")return "Sound Engine 2, output meter, de-harsh, spectral balance, level match and audition.";
if(t=="QUALITY")return "Live/Studio performance, oversampling and dynamics algorithm.";
if(t=="SIMPLE")return "Switch to independent Simple processing; Advanced settings are retained.";
if(t=="ADVANCED")return "Show detailed controls without changing the sound.";
if(t=="EDIT MANUAL")return "Keep the current macro-generated settings and make them editable. This replaces the previous manual settings.";
if(t=="SOLO")return "Listen to this band only. Click again to return to the full mix.";
if(t=="ALL BANDS")return "Return to the complete mix.";
if(t=="PRESETS")return "Load a starting point for your use case. Engine quality is preserved.";
return "";
}
struct HelpLabel final : Label {};
class Editor final:public AudioProcessorEditor,private Timer,public TooltipClient{
 Processor& p;LookAndFeel_V4 laf;std::unique_ptr<TooltipWindow> tooltips; int page=0,mode=-1,style=-1,lastAdvanced=0;bool five=false,reference=false; bool calOpen=false,calWanted=false; Rectangle<int> graph{24,144,370,310};
 std::vector<std::pair<int,Slider*>> macroReadouts;std::vector<std::unique_ptr<Slider>> knobs;std::vector<std::unique_ptr<Label>> labels;
 std::vector<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>> ka;
 std::vector<std::unique_ptr<TextButton>> btns;std::vector<std::unique_ptr<ComboBox>> combos;
 std::vector<std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>> ca;

 TextButton* bandDetect=nullptr; TextButton* calibrateBtn=nullptr; TextButton* calStart=nullptr; TextButton* calApply=nullptr; TextButton* calBypass=nullptr;
 ComboBox* lowSlope=nullptr;ComboBox* highSlope=nullptr;Label* outputLabel=nullptr; TextButton* soloBanner=nullptr; TextButton* bandSolo=nullptr; int node=-1; std::unique_ptr<FileChooser> presetChooser;
 Colour bg=Colour(0xff101920),panel=Colour(0xff1a2934),accent=Colour(0xff53d4be),fg=Colour(0xffe7f2f5);
 static int stageForPage(int pg){return pg==8?4:pg==9?5:pg>=1&&pg<=4?pg-1:-1;}
 bool isFive()const{return vf::activeSource(p.values())[92]>.5;}
 void toggleBands(){auto id=page==6?93:92;bool enable=p.values()[id]<.5;p.cancelCalibration();p.cancelOutputScan();p.cancelBands();if(!enable&&page!=6){if(p.values()[41]>3)p.set(41,0);if(page>=8)p.set(62,0);}p.set(id,enable?1:0);}
 void addKnob(int id,String name,Rectangle<int> r,bool big=false){
  auto s=std::make_unique<Slider>();s->setTooltip(helpFor(id));s->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);if(id==73||id==71)s->setTextValueSuffix(" %");s->setTextBoxStyle(Slider::TextBoxBelow,false,big?150:110,24);s->setDoubleClickReturnValue(true,reference?vf::contourPreset()[id]:specs[id].def);s->setColour(Slider::rotarySliderFillColourId,accent);s->setColour(Slider::textBoxTextColourId,fg);
  auto l=std::make_unique<HelpLabel>();l->setTooltip(helpFor(id));l->setText(name,dontSendNotification);l->setJustificationType(Justification::centred);l->setColour(Label::textColourId,fg);l->setFont(Font(13.5f));l->setBounds(r.removeFromTop(26));r.removeFromTop(3);s->setBounds(r);addAndMakeVisible(*l);addAndMakeVisible(*s);if(style>0&&page!=6&&(id==4||id==6||id==7||id==71||(id>=8&&id<=40)||(id>=42&&id<=61)||id==75||id==76)){s->setRange(specs[id].min,specs[id].max,specs[id].step);s->setValue(vf::effective(p.values())[id],dontSendNotification);s->setEnabled(false);macroReadouts.emplace_back(id,s.get());}else ka.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,pid(id),*s));labels.push_back(std::move(l));knobs.push_back(std::move(s));
 }
 TextButton* button(String text,Rectangle<int> r,std::function<void()> cb,bool selected=false){auto b=std::make_unique<TextButton>(text);b->setTooltip(helpButton(text));b->setBounds(r);b->setColour(TextButton::buttonColourId,selected?Colour(0xff256e68):panel);b->onClick=std::move(cb);addAndMakeVisible(*b);auto* result=b.get();btns.push_back(std::move(b));return result;}
 ComboBox* combo(int id,Rectangle<int> r){auto c=std::make_unique<ComboBox>();c->setTooltip(helpFor(id));auto strings=StringArray::fromTokens(specs[id].choices,",","");for(int k=0;k<strings.size();++k)c->addItem(strings[k],k+1);if(id==41&&!five){c->setItemEnabled(5,false);c->setItemEnabled(6,false);}c->setBounds(r);addAndMakeVisible(*c);ca.push_back(std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,pid(id),*c));auto* result=c.get();combos.push_back(std::move(c));return result;}
 void addPresets(Rectangle<int> r){
  auto* factory=button("LOAD VOCAL DENSITY",r,[this]{
   const auto vals=vf::contourPreset();
   p.cancelCalibration();p.cancelOutputScan();p.cancelBands();
   if(page==6){
    p.set(91,vals[91]);p.set(93,vals[93]);
    for(int i=122;i<=129;++i)p.set(i,vals[i]);
   }else{
    // Reset the Advanced sound to the same Contour reference. Keep the
    // independent Simple bank and the user's shared latency/quality settings.
    for(int i=1;i<=paramCount;++i)
     if(i!=62&&i!=63&&i!=64&&i!=65&&i!=159&&i!=73&&i!=90&&i!=91&&i!=93&&!(i>=122&&i<=129))p.set(i,vals[i]);
   }
   // Explicit factory recall clears the shared adaptive master correction.
   p.set(77,0);p.set(89,0);
  });
  factory->setTooltip("Restore the Vocal Density factory sound in this mode. Preserve Simple intensity/output and shared quality; clear master calibration.");
 }
 File presetFolder() const {return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("ZI Audio").getChildFile("VocalForge").getChildFile("Presets");}
 void userPreset(bool save){
  auto folder=presetFolder();folder.createDirectory();
  presetChooser=std::make_unique<FileChooser>(save?"Save VocalForge preset":"Load VocalForge preset",save?folder.getChildFile("My Vocal.vfpreset"):folder,"*.vfpreset");
  auto safe=Component::SafePointer<Editor>(this);
  int flags=FileBrowserComponent::canSelectFiles|(save?(FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting):FileBrowserComponent::openMode);
  presetChooser->launchAsync(flags,[safe,save](const FileChooser& chooser){
   if(safe==nullptr)return;auto file=chooser.getResult();if(file==File{})return;
   if(save){
    file=file.withFileExtension("vfpreset");auto snapshot=safe->p.state.copyState();snapshot.setProperty("independentModes",true,nullptr);for(int i=77;i<=82;++i){auto item=snapshot.getChildWithProperty("id",pid(i));if(item.isValid())item.setProperty("value",specs[i].def,nullptr);}for(int i=122;i<=129;++i){auto item=snapshot.getChildWithProperty("id",pid(i));if(item.isValid())item.setProperty("value",0,nullptr);}auto offset=snapshot.getChildWithProperty("id",pid(89));if(offset.isValid())offset.setProperty("value",0,nullptr);auto audition=snapshot.getChildWithProperty("id",pid(88));if(audition.isValid())audition.setProperty("value",0,nullptr);auto xml=snapshot.createXml();
    if(!xml||!xml->writeTo(file))AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Preset","Could not save preset.");
   }else{
    auto xml=XmlDocument::parse(file);
    if(xml&&xml->hasTagName(safe->p.state.state.getType())){
     auto tree=ValueTree::fromXml(*xml);Params vals=safe->p.values();bool valid=true;
     for(int i=1;i<=paramCount;++i){auto item=tree.getChildWithProperty("id",pid(i));if(!item.isValid()||!item.hasProperty("value")){if(i>=72){vals[i]=i==74?0.:specs[i].def;continue;}valid=false;break;}double v=double(item.getProperty("value"));if(!std::isfinite(v)||v<specs[i].min-0.01||v>specs[i].max+0.01){valid=false;break;}vals[i]=v;}
     if(valid){if(safe->page==6){safe->p.set(93,vals[93]);safe->p.set(73,vals[73]);safe->p.set(90,tree.hasProperty("independentModes")?vals[90]:vals[5]);safe->p.set(91,tree.hasProperty("independentModes")?vals[91]:std::max(0.,vals[72]-1));}else{if(!tree.hasProperty("independentModes")&&vals[72]>0)vals=vf::commitMacro(vals);for(int i=1;i<=88;++i)if(i!=62&&i!=72&&i!=73&&!(i>=66&&i<=70)&&i!=87&&(i<77||(i>=83&&i<88)))safe->p.set(i,vals[i]);safe->p.set(92,vals[92]);for(int i=94;i<=121;++i)safe->p.set(i,vals[i]);for(int i=130;i<=paramCount;++i)safe->p.set(i,vals[i]);}return;}
    }
    AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Preset","Not a valid VocalForge preset.");
   }
  });
 }
 void addOutput(){
  auto l=std::make_unique<HelpLabel>();l->setText("OUTPUT GAIN",dontSendNotification);l->setTooltip(helpFor(5));l->setColour(Label::textColourId,accent);l->setJustificationType(Justification::centredRight);l->setBounds(720,7,118,42);outputLabel=l.get();addAndMakeVisible(*l);labels.push_back(std::move(l));
  auto s=std::make_unique<Slider>();s->setTooltip(helpFor(5));s->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s->setTextBoxStyle(Slider::TextBoxRight,false,60,24);s->setDoubleClickReturnValue(true,specs[page==6?90:5].def);s->setTextValueSuffix(" dB");s->setColour(Slider::rotarySliderFillColourId,accent);s->setColour(Slider::textBoxTextColourId,fg);s->setBounds(844,4,132,50);addAndMakeVisible(*s);ka.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,pid(page==6?90:5),*s));knobs.push_back(std::move(s));
 }
 void refreshSolo(){
  const auto solo=page==6?0:static_cast<int>(p.values()[41]);
  const char* names[]={"","LOW","MID","HIGH","BODY","PRESENCE"};
  const auto active=solo>=1&&solo<=(five?5:3);
  const auto warning=Colour(0xff9a5c19);
  if(soloBanner){
   soloBanner->setVisible(active);
   if(active){
    soloBanner->setButtonText(String(names[solo])+" BAND SOLO  |  CANCEL");
    soloBanner->setColour(TextButton::buttonColourId,warning);
   }
  }
  if(bandSolo){
   const bool selected=active&&stageForPage(page)>=0&&solo==vf::soloForBand(stageForPage(page));
   bandSolo->setButtonText(selected?"SOLO ACTIVE  |  CANCEL":"SOLO");
   bandSolo->setColour(TextButton::buttonColourId,selected?warning:panel);
  }
 }
 void build(){
  lowSlope=highSlope=nullptr;bandDetect=nullptr;calibrateBtn=calStart=calApply=calBypass=nullptr;outputLabel=nullptr;soloBanner=nullptr;bandSolo=nullptr;macroReadouts.clear();ka.clear();ca.clear();knobs.clear();labels.clear();btns.clear();combos.clear();style=0;five=isFive();reference=vf::contour(vf::activeSource(p.values()));
  if(page!=6)lastAdvanced=page;
  button("SIMPLE",{298,10,120,37},[this]{p.cancelCalibration();p.cancelBands();if(page!=6)p.set(62,6);},page==6);
  button("ADVANCED",{428,10,128,37},[this]{p.cancelOutputScan();p.cancelBands();if(page==6)p.set(62,lastAdvanced);},page!=6);
  calibrateBtn=button(page==6?"MATCH OUTPUT":"DETECT MASTER",{566,10,144,37},[this]{
   if(page==6){if(p.canApplyOutput())p.applyOutputScan();else if(p.outputScanState.load()==1)p.cancelOutputScan();else p.startOutputScan();}
   else {auto st=p.calibration.state.load();if(p.canApply())p.applyCalibration();else if(st==vf::CalibrationExchange::Running||st==vf::CalibrationExchange::Waiting)p.cancelCalibration();else p.startCalibration();}
  });
  calibrateBtn->setTooltip(page==6?"Measure 8 seconds of processed output; apply only a static output trim to target -3 dBFS peak.":"Measure 8 seconds before Master; apply only its threshold.");
  soloBanner=button("",{750,68,226,34},[this]{p.set(41,0);refreshSolo();});
  soloBanner->setTooltip("A frequency band is being auditioned. Click to cancel Solo.");
  addOutput();
  bandDetect=button("DETECT BANDS",{24,535,160,36},[this]{if(p.canApplyBands())p.applyBands();else if(p.bandScan.state.load()==1)p.cancelBands();else p.startBands();});
  bandDetect->setTooltip("Measure each raw band for 8 seconds; apply only shifts to its upward and downward thresholds, not EQ or output gain.");
  if(page==6)button("RESET MATCH",{192,535,125,36},[this]{p.resetSimpleBands();})->setTooltip("Clear this Simple band count's stored threshold offsets.");
  if(page==6){
   if(five)button("USE 3 BANDS",{24,90,145,36},[this]{toggleBands();});
   addPresets({365,90,270,36});
   addKnob(73,"INTENSITY",{325,145,350,295},true);
   button("APPLY TO ADVANCED",{390,451,220,35},[this]{p.cancelOutputScan();p.applySimpleSettings();},true);
   button("SAVE PRESET",{678,451,145,35},[this]{userPreset(true);});
   button("LOAD PRESET",{831,451,145,35},[this]{userPreset(false);});
   refreshSolo();refreshCalibration();return;
  }
  calBypass=button("CAL OFF",{850,595,126,32},[this]{p.set(77,p.values()[77]>.5?0:1);});
  button("SAVE PRESET",{24,595,126,32},[this]{userPreset(true);});button("LOAD PRESET",{158,595,126,32},[this]{userPreset(false);});button("PRESET FOLDER",{292,595,140,32},[this]{auto f=presetFolder();f.createDirectory();f.revealToUser();});
  const char* pageNames[]={"GLOBAL","LOW","BODY","MID","PRES.","HIGH","MASTER","QUALITY","ENGINE"};
  const int pageIds[]={0,1,8,2,9,3,4,5,7};int col=0;
  for(int j=0;j<9;++j){int pg=pageIds[j];if(!five&&(pg==8||pg==9))continue;int w=five?67:82;button(pageNames[j],{24+(col++)*w,68,w-3,34},[this,pg]{p.set(62,pg);},pg==page);}
  if(five)button("USE 3 BANDS",{635,68,105,34},[this]{toggleBands();});
  auto cell=[&](int id,String name,int n){addKnob(id,name,{438+(n%3)*180,158+(n/3)*124,168,113});};
  if(page==0){
   if(reference){const int ids[]={1,2,155,3,4,35,71};const char* names[]={"Low crossover","High crossover","Low cut (Hz)","Input","Band mix","Master threshold","Amount"};for(int i=0;i<7;++i)cell(ids[i],names[i],i);}
   else{const int ids[]={1,2,3,4,6,7,35,71};const char* names[]={"Low crossover","High crossover","Input","Band mix","Up gain limit","Soft knee","Master threshold","Amount"};for(int i=0;i<8;++i)if(!five||i>=2)cell(ids[i],names[i],i);}
   combo(41,{24,470,150,30});addPresets({185,470,209,30});
  }else if(page==7){
   combo(83,{438,151,538,34});
   addKnob(84,"De-harsh",{438,200,260,116});addKnob(85,"Spectral balance",{716,200,260,116});
   combo(86,{438,354,538,34});combo(88,{438,443,538,34});
  }else if(page==5){
   combo(63,{24,164,170,34});combo(65,{216,164,178,34});if(!reference)combo(74,{24,233,370,34});addKnob(64,reference?"LMH Delay (ms)":"Lookahead (ms)",{24,280,370,174},true);
   cell(35,"Master threshold",0);if(!reference){cell(75,"Makeup cap (dB)",1);cell(76,"Master relief",2);}
   else{cell(37,"Master Attack (ms)",1);cell(40,"Master mix (%)",2);lowSlope=combo(157,{438,310,168,34});highSlope=combo(158,{618,310,168,34});combo(159,{798,310,168,34});bool slopes=p.values()[159]<.5||p.values()[63]<.5;lowSlope->setEnabled(slopes);highSlope->setEnabled(slopes);}
  }else{
   int b=stageForPage(page),mid=vf::bandCurve(b),base=vf::bandBase(b);mode=int(vf::effective(p.values())[mid]);if(style==0&&!reference)combo(mid,{438,113,260,32});if(b!=3)bandSolo=button("SOLO",reference?Rectangle<int>{843,113,133,32}:Rectangle<int>{716,113,260,32},[this]{int solo=vf::soloForBand(stageForPage(page));p.set(41,p.values()[41]==solo?0:solo);refreshSolo();});else button("ALL BANDS",reference?Rectangle<int>{843,113,133,32}:Rectangle<int>{716,113,260,32},[this]{p.set(41,0);});
   if(reference&&b<4){
    int ctrl=vf::contourControl(b);
    combo(ctrl,{438,113,128,32});combo(ctrl+1,{573,113,128,32});combo(ctrl+2,{708,113,128,32});
    combo(ctrl+3,{24,470,180,30});
    button("RESET CURVE",{211,470,183,30},[this,b]{for(int n=0;n<8;++n){int i=vf::contourNode(b,n);p.set(i,specs[i].def);p.set(i+1,0);}p.set(vf::contourControl(b)+3,0);})->setTooltip("Restore the original factory contour for this stage; other controls stay unchanged.");
    int j=vf::contourBase(b);auto c4=[&](int id,String name,int n){addKnob(id,name,{438+(n%4)*135,158+(n/4)*124,130,113});};
    c4(j,"Pre gain",0);c4(b==3?156:base+7,"Post gain",1);c4(b==3?35:base+2,"Curve knee",2);c4(b==3?160:base+8,"Width",3);
    c4(b==3?37:base+4,"Attack",4);c4(b==3?38:base+5,"Release",5);c4(j+1,"Sustain",6);c4(j+2,"Release 2",7);
    c4(b==3?39:base+6,"Sat. threshold",8);c4(j+3,"Sat. ceiling",9);c4(j+4,"Attack shape",10);c4(j+5,"Release shape",11);
   }else{
   if(mode){for(int i=0;i<4;++i)cell(mid+1+i,"Node "+String(-54+18*i)+" dB",i);}
   else if(b!=3){cell(base,"Up threshold",0);cell(base+1,"Up ratio",1);cell(base+2,"Down threshold",2);cell(base+3,"Down ratio",3);}
   else {cell(35,"Threshold",0);cell(36,"Ratio",1);}
   if(b!=3){cell(base+4,"Attack",4);cell(base+5,"Release",5);cell(base+6,"Saturation",6);cell(base+7,"Trim",7);cell(base+8,"Width",8);}
   else {cell(37,"Attack",4);cell(38,"Release",5);cell(39,"Saturation",6);cell(40,"Master mix",7);}
   }
  }
  refreshSolo();
 }
 void refreshCalibration(){
  auto state=p.calibration.state.load();bool busy=state==vf::CalibrationExchange::Running||state==vf::CalibrationExchange::Waiting;
  bool enabled=p.values()[77]>.5;
  if(calibrateBtn){
   if(page==6){int st=p.outputScanState.load();calibrateBtn->setButtonText(p.canApplyOutput()?"APPLY OUTPUT":st==1?"CANCEL "+String(p.outputProgress.load())+"%":"MATCH OUTPUT");}
   else calibrateBtn->setButtonText(p.canApply()?"APPLY MASTER":busy?"CANCEL "+String(p.calibration.progress.load())+"%":"DETECT MASTER");
   calibrateBtn->setColour(TextButton::buttonColourId,(page==6?p.canApplyOutput():p.canApply())?Colour(0xff256e68):panel);
  }
  if(bandDetect){int st=p.bandScan.state.load();bandDetect->setButtonText(p.canApplyBands()?"APPLY BANDS":st==1?"CANCEL "+String(p.bandScan.progress.load())+"%":"DETECT BANDS");bandDetect->setColour(TextButton::buttonColourId,p.canApplyBands()?Colour(0xff256e68):panel);}
  if(calBypass){auto v=p.values();calBypass->setButtonText(enabled?"CAL ON":"CAL OFF");calBypass->setEnabled(enabled||v[89]!=0);}

 }
 void timerCallback()override{int wanted=int(p.values()[62]);if(wanted>=8&&p.values()[92]<.5){wanted=0;p.set(62,0);}if(wanted!=page||calWanted!=calOpen||five!=isFive()||reference!=vf::contour(vf::activeSource(p.values()))){page=wanted;calOpen=calWanted;build();}else if(!calOpen&&stageForPage(page)>=0&&int(vf::effective(p.values())[vf::bandCurve(stageForPage(page))])!=mode)build();auto q=vf::effective(p.values());if(lowSlope&&highSlope){bool slopes=q[159]<.5||q[63]<.5;lowSlope->setEnabled(slopes);highSlope->setEnabled(slopes);}for(auto& r:macroReadouts)r.second->setValue(q[r.first],dontSendNotification);refreshSolo();refreshCalibration();if(outputLabel){bool over=p.outputPeak.load()>=1.f;outputLabel->setText(over?"OUTPUT CLIP":"OUTPUT GAIN",dontSendNotification);outputLabel->setColour(Label::textColourId,over?Colour(0xffff7474):accent);}repaint();}
 Point<float> point(double x,double y)const{return {float(graph.getX()+graph.getWidth()*std::clamp((x+72)/(reference?84.:72.),0.,1.)),float(graph.getBottom()-graph.getHeight()*std::clamp((y+72)/(reference?84.:72.),0.,1.))};}
 public:
 void refreshForTest(){timerCallback();}
 explicit Editor(Processor& proc):AudioProcessorEditor(proc),p(proc){setLookAndFeel(&laf);setSize(1000,640);tooltips=std::make_unique<TooltipWindow>(this,500);page=int(p.values()[62]);if(page>=8&&p.values()[92]<.5){page=0;p.set(62,0);}build();startTimerHz(25);}
 ~Editor()override{stopTimer();tooltips.reset();ka.clear();ca.clear();setLookAndFeel(nullptr);}
 void paint(Graphics& g)override{g.fillAll(bg);g.setColour(panel);g.fillRect(0,0,getWidth(),57);g.setColour(fg);g.setFont(24);g.drawText("VocalForge",24,4,245,30,Justification::centredLeft);g.setFont(11);g.drawText("ZI AUDIO  /  0.21",25,34,245,16,Justification::centredLeft);if(!calOpen&&page!=6){g.drawText("PDC "+String(p.getLatencySamples())+" smp  |  "+String(p.getSampleRate()>0?1000.*p.getLatencySamples()/p.getSampleRate():0.,2)+" ms",448,595,182,32,Justification::centredLeft);}
  {g.setFont(12.5f);g.setColour(accent);int st=p.bandScan.state.load(),x=page==6?330:198;
   String message="Measure pre-compression band energy; thresholds only";
   if(st==1)message="Sing or play representative audio for 8 seconds...";
   else if(p.canApplyBands()){auto r=p.bandScan.read();const char* names[]={"Low","Mid","High","","Body","Pres."};message="";for(int b:{0,4,1,5,2})if(b<3||five){if(message.isNotEmpty())message+="   |   ";message+=String(names[b])+" "+String(r.rms[b],0)+" dB"+(r.apply[b]?" ("+String(r.shift[b]>0?"+":"")+String(r.shift[b],1)+")":" (skip)");}}
   else if(st==2||st==3)message="Re-detect: insufficient audio, clipping, or settings changed";
   g.drawFittedText(message,x,536,976-x,34,Justification::centredLeft,2);
  }
  if(page==6){g.setFont(14);g.setColour(accent);g.drawText(five?"LEGACY FIVE-BAND":reference?"THREE-BAND CONTOUR":"LEGACY SESSION",365,61,270,25,Justification::centred);if(five){g.setFont(12);g.drawText("88 / 350 / 2500 / 6500 Hz",24,130,220,25,Justification::centredLeft);g.setFont(14);}else if(reference){g.setFont(12);g.drawText("200 / 3000 Hz",24,130,220,25,Justification::centredLeft);g.setFont(14);}
   g.setColour(p.outputPeak.load()>=1.f?Colour(0xffff7474):fg);
   g.drawText("OUT  "+String(vf::db(p.outputPeak.load()),1)+" dBFS"+(p.outputPeak.load()>=1.f?"   |   CLIP":""),24,482,320,28,Justification::centredLeft);
   g.setColour(accent);g.drawText(p.canApplyOutput()?"Suggested output "+String(p.suggestedOutput.load(),1)+" dB":p.outputScanState.load()==3?"Analyze again: insufficient audio or settings changed":"8-second output check | static trim only",24,595,952,25,Justification::centredLeft);return;}
  g.setColour(panel);g.fillRoundedRectangle(24,118,370,340,8);{g.setFont(12);g.setColour(accent);auto r=p.calibration.read();g.drawText(p.canApply()?"Master "+String(r.threshold,1)+" dBFS":p.values()[77]>.5?"Master cal "+String(p.values()[89],1)+" dB":p.calibration.state.load()==vf::CalibrationExchange::Insufficient?"Analyze again":"",635,595,207,32,Justification::centredRight);}
  if(page==0){const char* n[]={"LOW","MID","HIGH","MASTER","BODY","PRESENCE"};const int order[]={0,4,1,5,2,3};int count=five?6:4;
   if(five){g.setColour(accent);g.setFont(12);g.drawText("88 / 350 / 2500 / 6500 Hz",438,158,348,45,Justification::centred);}
   for(int j=0;j<count;++j){int i=five?order[j]:j,y=five?130+j*52:155+j*71;g.setColour(fg);if(i!=3&&p.values()[41]==vf::soloForBand(i))g.setColour(Colour(0xffffbd72));g.drawText(n[i],38,y,175,22,Justification::centredLeft);g.drawText(String(p.gains[i].load(),1)+" dB",260,y,110,22,Justification::centredRight);g.setColour(bg);g.fillRect(38,y+24,340,8);g.setColour(accent);float v=std::clamp(p.gains[i].load()/18.f,-1.f,1.f);g.fillRect(208+std::min(v,0.f)*170,float(y+24),std::abs(v)*170,8.f);}}
  else if(page==7){
   g.setColour(fg);g.setFont(16);g.drawText("SIGNAL MONITOR",38,128,340,30,Justification::centredLeft);
   auto meter=[&](String label,double db,int y,bool gainReduction){
    g.setColour(fg);g.setFont(14);g.drawText(label,38,y,170,24,Justification::centredLeft);
    g.drawText(String(db,1)+(gainReduction?" dB":" dBFS"),218,y,162,24,Justification::centredRight);
    g.setColour(bg);g.fillRect(38,y+26,340,8);
    g.setColour(!gainReduction&&db>=0?Colour(0xffff7474):gainReduction&&db>.2?Colour(0xffffbd72):accent);
    g.fillRect(38.f,float(y+26),340.f*float(gainReduction?std::clamp(db/12.,0.,1.):std::clamp((db+60.)/60.,0.,1.)),8.f);
   };
   meter("INPUT PEAK",vf::db(p.inputPeak.load()),170,false);meter("OUTPUT PEAK",vf::db(p.outputPeak.load()),230,false);
   meter("MASTER GR",std::max(0.f,-p.gains[3].load()),290,true);meter("DE-HARSH",p.deharshGR.load(),350,true);
   g.setColour(accent);g.drawText("AUTO GAIN   "+String(p.autoMatch.load(),1)+" dB",38,412,340,30,Justification::centredLeft);
   g.setColour(fg);g.drawText("SOUND ENGINE",438,119,538,30,Justification::centredLeft);
   g.drawText("GAIN MATCH",438,324,538,26,Justification::centredLeft);
   g.drawText("AUDITION",438,413,538,26,Justification::centredLeft);
  }
  else if(page==5){g.setColour(fg);g.drawText("DYNAMICS CONTROLS",438,119,538,30,Justification::centredLeft);g.drawText("ENGINE MODE",24,126,180,30,Justification::centred);g.drawText("OVERSAMPLING",216,126,178,30,Justification::centred);g.drawText(reference?"CONTOUR ENGINE":"DYNAMICS ALGORITHM",24,202,370,29,Justification::centred);g.drawText("Stop transport to apply new latency",24,470,370,34,Justification::centred);if(reference){g.drawText("LOW SLOPE",438,280,168,25,Justification::centred);g.drawText("HIGH SLOPE",618,280,168,25,Justification::centred);g.drawText("CROSSOVER PHASE",798,280,168,25,Justification::centred);g.setFont(13);g.drawFittedText("Studio PDC = LMH delay + Master attack + oversampling + optional FIR (512 samples). Live uses minimum phase, no lookahead. Slope controls apply to minimum phase.",438,364,538,72,Justification::centredLeft,3);}}
  else{auto q=vf::effective(p.values());int band=stageForPage(page);g.setColour(Colour(0xff344653));for(int i=0;i<=4;++i){float x=graph.getX()+graph.getWidth()*i/4.f,y=graph.getY()+graph.getHeight()*i/4.f;g.drawVerticalLine(int(x),float(graph.getY()),float(graph.getBottom()));g.drawHorizontalLine(int(y),float(graph.getX()),float(graph.getRight()));}
  Path curve;for(int i=0;i<=(reference?168:144);++i){double x=-72+i*.5;auto pt=point(x,x+(q[74]>.5?vf::adaptiveCurve(q,band,x):vf::gain(q,band,x)));if(i==0)curve.startNewSubPath(pt);else curve.lineTo(pt);}g.setColour(accent);g.strokePath(curve,PathStrokeType(2.5f));
  auto cur=point(p.levels[band].load(),p.levels[band].load()+p.gains[band].load());g.fillEllipse(cur.x-4,cur.y-4,8,8);
  if(reference&&q[vf::contourControl(band)+3]>.5)for(int i=0;i<8;++i){double x=vf::nodeX(q,band,i);auto pt=point(x,x+vf::gain(q,band,x));g.setColour(Colour(0xffffbd72));g.fillEllipse(pt.x-4,pt.y-4,8,8);}
  if(mode&&!reference)for(int i=0;i<4;++i){double x=-54+i*18;auto pt=point(x,x+q[vf::bandCurve(band)+1+i]);g.drawEllipse(pt.x-6,pt.y-6,12,12,2);}
  g.setColour(fg);g.drawText("INPUT  /  OUTPUT     "+String(p.gains[band].load(),1)+" dB",24,reference?118:467,370,26,Justification::centred);}
 }
 String getTooltip() override {if(!calOpen&&stageForPage(page)>=0&&graph.contains(getMouseXYRelative()))return reference?"Select Editable curve to drag points. Double-click a point to restore its reference position and gain.":mode?"Nominal curve. Drag nodes; double-click resets. Adaptive gain also depends on signal history.":"Nominal input/output curve. Adaptive gain also depends on signal history and band activity.";return {};}
 void mouseDown(const MouseEvent& e)override{
  node=-1;if(calOpen||stageForPage(page)<0||style>0)return;auto q=p.values();int b=stageForPage(page);
  if(reference){if(q[vf::contourControl(b)+3]<.5)return;for(int i=0;i<8;++i){double x=vf::nodeX(q,b,i);if(e.position.getDistanceFrom(point(x,x+vf::gain(q,b,x)))<15){node=i;break;}}if(node>=0&&e.getNumberOfClicks()>1){int id=vf::contourNode(b,node);p.set(id,specs[id].def);p.set(id+1,0);node=-1;}return;}
  if(!mode)return;for(int i=0;i<4;++i){double x=-54+i*18;if(e.position.getDistanceFrom(point(x,x+q[vf::bandCurve(b)+1+i]))<15){node=i;break;}}if(node>=0&&e.getNumberOfClicks()>1){int id=vf::bandCurve(b)+1+node;p.set(id,specs[id].def);node=-1;}
 }
 void mouseDrag(const MouseEvent& e)override{
  if(calOpen||node<0||stageForPage(page)<0||style>0)return;int b=stageForPage(page);
  if(reference){auto q=p.values();int id=vf::contourNode(b,node);double y=-72+84.*(graph.getBottom()-e.position.y)/graph.getHeight();if(node>0&&node<7){double x=-72+84.*(e.position.x-graph.getX())/graph.getWidth();const double anchors[]={-72,-54,-36,-18,-6,0,6,12};x=std::clamp(x,(anchors[node-1]+anchors[node])*.5+.1,(anchors[node]+anchors[node+1])*.5-.1);p.set(id,x);q[id]=x;}double actual=vf::nodeX(q,b,node);p.set(id+1,std::clamp(y-actual-vf::contourGain(q,b,actual),-48.,48.));return;}
  double x=-54+node*18,y=-72+72*(graph.getBottom()-e.position.y)/graph.getHeight();p.set(vf::bandCurve(b)+1+node,std::clamp(y-x,-36.,18.));
 }
 void mouseUp(const MouseEvent&)override{node=-1;}
};
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
void vocalForgeRefreshEditorForTest(AudioProcessorEditor* editor){if(auto* e=dynamic_cast<Editor*>(editor))e->refreshForTest();}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor();}
