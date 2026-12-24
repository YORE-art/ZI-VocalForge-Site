#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Core.h"
#include "BasicFx.h"
#include "TimelineMath.h"
#include <mutex>
#include <atomic>
#include <vector>
#include <memory>
#include <algorithm>
#include <cmath>
#include <limits>

using namespace juce;
namespace {
const Colour ink(0xffe6edf1), muted(0xffa4b7c1), teal(0xff76dcc7), bg(0xff111a23), panel(0xff20303d);
struct Clip {
 AudioBuffer<float> data;
 double rate=48000;
 String name;
 std::vector<float> peaks;
 void cachePeaks(){peaks.assign(1024,0.f);for(int i=0;i<1024;++i){int a=(int)(length()*i/1024),b=(int)(length()*(i+1)/1024);if(b>a)for(int c=0;c<data.getNumChannels();++c)peaks[(size_t)i]=std::max(peaks[(size_t)i],data.getMagnitude(c,a,b-a));}}
 int64_t length() const { return data.getNumSamples(); }
 void mix(AudioBuffer<float>& dest,int frames,int64_t from,double outputRate,float gain) const {
  if(data.getNumChannels()<1||length()<1)return;
  for(int i=0;i<frames;++i){
   double pos=double(from+i)*rate/outputRate;auto index=(int64_t)pos;
   if(pos<0||index>=length())continue;
   int j=(int)index,k=(int)std::min<int64_t>(index+1,length()-1);float f=float(pos-index);
   for(int c=0;c<2;++c){auto* x=data.getReadPointer(std::min(c,data.getNumChannels()-1));dest.addSample(c,i,gain*(x[j]+(x[k]-x[j])*f));}
  }
 }
};
struct MediaItem {
 std::shared_ptr<Clip> clip;
 double start=0, offset=0, duration=0;
 void mix(AudioBuffer<float>& dest,int frames,int64_t from,double outputRate,float gain,float pan)const{
  if(!clip||clip->length()<1||gain==0||duration<=0)return;
  auto& src=*clip; const float left=gain*(pan>0?1-pan:1), right=gain*(pan<0?1+pan:1);
  for(int j=0;j<frames;++j){double sample=0;if(!zi::sourceSample({start,offset,duration},double(from+j)/outputRate,src.rate,sample))continue;
   auto a=(int64_t)sample;if(sample<0||a>=src.length())continue;
   int x=(int)a,y=(int)std::min<int64_t>(a+1,src.length()-1);float frac=(float)(sample-a);
   for(int c=0;c<2;++c){auto* d=src.data.getReadPointer(std::min(c,src.data.getNumChannels()-1));dest.addSample(c,j,(c==0?left:right)*(d[x]+(d[y]-d[x])*frac));}
  }
 }
};
struct AudioLane {
 String name;std::vector<MediaItem> items;std::vector<std::unique_ptr<AudioPluginInstance>> fx;zi::BasicFx basic;
 float gain=.7f,pan=0;bool mute=false,solo=false;
 explicit AudioLane(String n):name(std::move(n)){}
 AudioLane(AudioLane&&)=default;AudioLane& operator=(AudioLane&&)=default;
 AudioLane(const AudioLane&)=delete;AudioLane& operator=(const AudioLane&)=delete;
};
class Engine final : public AudioIODeviceCallback, public MidiInputCallback {
public:
 AudioDeviceManager devices;
 AudioFormatManager files;
 AudioPluginFormatManager formats;
 KnownPluginList known;
 std::mutex guard;
 std::vector<std::unique_ptr<AudioPluginInstance>> vocalPlugins;
 std::unique_ptr<AudioPluginInstance> instrument;
 zi::Script script; String scriptText;
 zi::BasicFx basic;
 std::atomic<double> rate{48000}; int block=512;
 std::atomic<int64_t> position{0}, takeFrames{0};
 std::atomic<bool> running{false}, recording{false}, ready{false};
 std::atomic<bool> monitor{false}, armVocal{true}, armMidi{false}, stereoInput{false}, wet{false};
 std::atomic<float> vocalGain{.5f}, trackGain{.5f}, instrumentGain{.5f}, masterGain{.7f};
 std::atomic<float> levelV{0}, levelI{0}, levelOut{0}; std::atomic<int> drops{0}, latency{0};
 Clip vocalTake;
 std::vector<AudioLane> lanes;
 bool vocalMute=false,vocalSolo=false,midiMute=false,midiSolo=false;float vocalPan=0,midiPan=0;
 double cueSeconds=0,recordStart=0,vocalStart=0,midiStart=0;
 std::atomic<int> bufferSize{512};
 std::array<Clip,4> drumSamples;std::array<std::array<int,16>,4> steps{};std::array<float,4> drumVelocity{{1.f,1.f,1.f,1.f}};std::array<int64_t,4> drumStart{{-1,-1,-1,-1}};std::atomic<bool> drumsOn{false};
 zi::MidiTake<65536> midiTake;
 double midiRate=48000;
 MidiMessageCollector collector;
 MidiBuffer liveMidi, fxMidi, playbackMidi;
 AudioBuffer<float> vocal, dry, inst, mix,laneBuffer;
 TimeSliceThread disk{"ZI audio disk writer"};
 std::unique_ptr<AudioFormatWriter::ThreadedWriter> writer;
 File takeFile, projectDir;
 size_t midiPlaybackIndex=0;
 bool takeHadVocal=false,takeHadMidi=false,vocalTakeWet=false;
 Engine(){
  files.registerBasicFormats();lanes.emplace_back("Audio 1");
 #if JUCE_PLUGINHOST_VST3
  formats.addFormat(new VST3PluginFormat());
 #endif
  projectDir=File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("ZI Studio Takes");
  projectDir.createDirectory();disk.startThread();
  devices.initialise(2,2,nullptr,true);
  devices.addAudioCallback(this);devices.addMidiInputDeviceCallback({},this);
 }
 ~Engine() override {
  devices.removeMidiInputDeviceCallback({},this);devices.removeAudioCallback(this);
  writer.reset();for(auto& p:vocalPlugins)p->releaseResources();if(instrument)instrument->releaseResources();for(auto& lane:lanes)for(auto& p:lane.fx)p->releaseResources();
  disk.stopThread(5000);
 }
 void audioDeviceAboutToStart(AudioIODevice* d) override {
  std::lock_guard<std::mutex> g(guard);rate=d->getCurrentSampleRate();block=std::max(64,d->getCurrentBufferSizeSamples());bufferSize=d->getCurrentBufferSizeSamples();
  for(auto* b:{&vocal,&dry,&inst,&mix,&laneBuffer})b->setSize(2,block);
  collector.reset(rate.load());liveMidi.ensureSize(65536);fxMidi.ensureSize(65536);playbackMidi.ensureSize(65536);
  for(auto& p:vocalPlugins)p->prepareToPlay(rate.load(),block);
  if(instrument)instrument->prepareToPlay(rate.load(),block);
  for(auto& lane:lanes){lane.basic.prepare(rate.load());for(auto& p:lane.fx)p->prepareToPlay(rate.load(),block);}
  basic.prepare(rate.load());std::string err;script.compile(scriptText.toStdString(),rate.load(),err);
  ready=true;
 }
 void audioDeviceStopped() override {ready=false;running=false;monitor=false;}
 void handleIncomingMidiMessage(MidiInput*,const MidiMessage& m) override {collector.addMessageToQueue(m);}
 void audioDeviceIOCallbackWithContext(const float* const* inputs,int ni,float* const* outputs,int no,int n,const AudioIODeviceCallbackContext&) override {
  for(int c=0;c<no;++c)if(outputs[c])FloatVectorOperations::clear(outputs[c],n);
  std::unique_lock<std::mutex> g(guard,std::try_to_lock);
  if(!g.owns_lock()||!ready||n>block||n<=0){if(recording)++drops;return;}
  auto view=[n](AudioBuffer<float>& x){return AudioBuffer<float>(x.getArrayOfWritePointers(),2,n);};
  auto v=view(vocal),d=view(dry),i=view(inst),m=view(mix);v.clear();d.clear();i.clear();m.clear();
  const bool play=running.load(),rec=recording.load();auto pos=position.load();const bool renderTake=play&&(!rec||!takeHadVocal);const bool renderDry=renderTake&&!vocalTakeWet;
  if(ni>0&&inputs[0]){
   d.copyFrom(0,0,inputs[0],n);
   d.copyFrom(1,0,stereoInput.load()&&ni>1&&inputs[1]?inputs[1]:inputs[0],n);
   if(monitor||(rec&&takeHadVocal)){v.copyFrom(0,0,d,0,0,n);v.copyFrom(1,0,d,1,0,n);}
  }
  if(renderDry)vocalTake.mix(v,n,pos-(int64_t)std::llround(vocalStart*rate.load()),rate.load(),1.f);
  liveMidi.clear();collector.removeNextBlockOfMessages(liveMidi,n);
  fxMidi.clear();basic.process(v.getWritePointer(0),v.getWritePointer(1),n);
  script.process(v.getWritePointer(0),v.getWritePointer(1),n);
  int delay=0;for(auto& p:vocalPlugins){fxMidi.clear();p->processBlock(v,fxMidi);delay+=p->getLatencySamples();}latency=delay;
  playbackMidi.clear();playbackMidi.addEvents(liveMidi,0,n,0);
  if(play&&(!rec||!takeHadMidi)&&midiTake.count&&midiRate>0){
   while(midiPlaybackIndex<midiTake.count){
    const auto& e=midiTake.events[midiPlaybackIndex];auto f=(int64_t)std::llround(double(e.frame)*rate.load()/midiRate+midiStart*rate.load());
    if(f>=pos+n)break;if(f>=pos)playbackMidi.addEvent(e.bytes.data(),e.size,(int)(f-pos));++midiPlaybackIndex;
   }
  }
  if(instrument)instrument->processBlock(i,playbackMidi);
  if(rec){
   if(writer&&takeHadVocal&&!writer->write((wet? v:d).getArrayOfReadPointers(),n))++drops;
   if(takeHadMidi)for(const auto metadata:liveMidi){
    auto msg=metadata.getMessage();if(msg.getRawDataSize()<=3)midiTake.append(pos-(int64_t)std::llround(recordStart*rate.load())+metadata.samplePosition,msg.getRawData(),msg.getRawDataSize());
   }
   takeFrames=pos+n-(int64_t)std::llround(recordStart*rate.load());
  }
  bool hasSolo=vocalSolo||midiSolo;for(const auto& lane:lanes)hasSolo=hasSolo||lane.solo;
  const auto vg=(!vocalMute&&(!hasSolo||vocalSolo))?vocalGain.load():0.f, ig=(!midiMute&&(!hasSolo||midiSolo))?instrumentGain.load():0.f;
  if(monitor||renderDry){m.addFrom(0,0,v,0,0,n,vg*(vocalPan>0?1-vocalPan:1));m.addFrom(1,0,v,1,0,n,vg*(vocalPan<0?1+vocalPan:1));}
  m.addFrom(0,0,i,0,0,n,ig*(midiPan>0?1-midiPan:1));m.addFrom(1,0,i,1,0,n,ig*(midiPan<0?1+midiPan:1));
  if(play&&drumsOn&&!hasSolo){
   const auto stepFrames=std::max<int64_t>(1,(int64_t)std::llround(rate.load()*.125));
   for(int j=0;j<n;++j){
    const auto at=pos+j;
    if(at%stepFrames==0){const int step=zi::patternStep(at,stepFrames);for(size_t lane=0;lane<4;++lane)if(steps[lane][(size_t)step]){drumStart[lane]=at;drumVelocity[lane]=zi::stepVelocity(steps[lane][(size_t)step]);}}
    for(size_t lane=0;lane<4;++lane){const auto& clip=drumSamples[lane];auto start=drumStart[lane];if(start<0||clip.length()==0)continue;double src=double(at-start)*clip.rate/rate.load();auto ix=(int64_t)src;if(ix<0||ix>=clip.length()){drumStart[lane]=-1;continue;}int k=(int)std::min<int64_t>(ix+1,clip.length()-1);float frac=float(src-ix);for(int c=0;c<2;++c){auto* data=clip.data.getReadPointer(c);m.addSample(c,j,.4f*drumVelocity[lane]*(data[ix]+(data[k]-data[ix])*frac));}}
   }
  }
  if(play){
   for(auto& lane:lanes)if(!lane.mute&&(!hasSolo||lane.solo)){
    auto l=view(laneBuffer);l.clear();for(const auto& item:lane.items)item.mix(l,n,pos,rate.load(),1.f,0.f);
    lane.basic.process(l.getWritePointer(0),l.getWritePointer(1),n);
    for(auto& p:lane.fx){fxMidi.clear();p->processBlock(l,fxMidi);}
    m.addFrom(0,0,l,0,0,n,lane.gain*(lane.pan>0?1-lane.pan:1));m.addFrom(1,0,l,1,0,n,lane.gain*(lane.pan<0?1+lane.pan:1));
   }
   if(renderTake&&vocalTakeWet){v.clear();vocalTake.mix(v,n,pos-(int64_t)std::llround(vocalStart*rate.load()),rate.load(),1.f);m.addFrom(0,0,v,0,0,n,vg*(vocalPan>0?1-vocalPan:1));m.addFrom(1,0,v,1,0,n,vg*(vocalPan<0?1+vocalPan:1));}
   position=pos+n;
  }
  m.applyGain(masterGain);levelV=zi::stereoPeak(d.getReadPointer(0),d.getReadPointer(1),n);
  levelI=zi::stereoPeak(i.getReadPointer(0),i.getReadPointer(1),n);levelOut=zi::stereoPeak(m.getReadPointer(0),m.getReadPointer(1),n);
  for(int c=0;c<std::min(no,2);++c)if(outputs[c])for(int j=0;j<n;++j){float x=m.getSample(c,j);outputs[c][j]=std::isfinite(x)?std::clamp(x,-1.f,1.f):0.f;}
 }
 String loadClip(const File& f,Clip& dest){
  if(recording||running)return "Stop transport first.";
  std::unique_ptr<AudioFormatReader> reader(files.createReaderFor(f));
  if(!reader||reader->lengthInSamples<=0||reader->sampleRate<=0)return "Unsupported audio file.";
  if(reader->lengthInSamples>20000000||reader->numChannels<1)return "This preview supports up to 20 million samples per clip.";
  Clip next;next.name=f.getFileName();next.rate=reader->sampleRate;next.data.setSize(2,(int)reader->lengthInSamples);
  if(!reader->read(&next.data,0,next.data.getNumSamples(),0,true,reader->numChannels>1))return "Could not read audio.";
  if(reader->numChannels==1)next.data.copyFrom(1,0,next.data,0,0,next.data.getNumSamples());
  next.cachePeaks();std::lock_guard<std::mutex> g(guard);dest=std::move(next);return {};
 }
 String startRecord(){
  if(!ready||running||recording)return "Connect an audio device and stop transport first.";
  if(!armVocal&&!armMidi)return "Arm Vocal and/or MIDI first.";
  if(armVocal){auto* dev=devices.getCurrentAudioDevice();if(!dev||dev->getActiveInputChannels().countNumberOfSetBits()<1)return "No active audio input.";if(stereoInput&&dev->getActiveInputChannels().countNumberOfSetBits()<2)return "Select two real input channels or choose centred mono.";}
  std::unique_ptr<AudioFormatWriter::ThreadedWriter> next;
  File f;
  if(armVocal){
   f=projectDir.getNonexistentChildFile("Vocal", ".wav",false);
   auto out=f.createOutputStream();if(!out)return "Cannot create take file.";
   WavAudioFormat wav;auto* w=wav.createWriterFor(out.get(),rate.load(),2,24,{},0);
   if(!w)return "Cannot create WAV writer.";out.release();
   next=std::make_unique<AudioFormatWriter::ThreadedWriter>(w,disk,262144);
  }
  std::lock_guard<std::mutex> g(guard);
  takeHadVocal=armVocal;takeHadMidi=armMidi;takeFile=f;writer=std::move(next);
  recordStart=cueSeconds;if(takeHadMidi){midiTake.clear();midiRate=rate.load();midiStart=recordStart;}
  drops=0;takeFrames=0;position=(int64_t)std::llround(recordStart*rate.load());midiPlaybackIndex=0;drumStart.fill(-1);recording=true;running=true;return {};
 }
 String stop(){
  std::unique_ptr<AudioFormatWriter::ThreadedWriter> w;bool was=false,hasV=false,hasM=false;File f;
  {std::lock_guard<std::mutex> g(guard);was=recording.exchange(false);running=false;position=(int64_t)std::llround(cueSeconds*rate.load());midiPlaybackIndex=0;drumStart.fill(-1);w=std::move(writer);hasV=takeHadVocal;hasM=takeHadMidi;f=takeFile;
   if(instrument){MidiBuffer off;for(int c=1;c<=16;++c)off.addEvent(MidiMessage::allNotesOff(c),0);inst.clear();instrument->processBlock(inst,off);}
  }
  w.reset();
  if(!was)return "Stopped.";
  String s="Recording stopped.";
  if(hasV&&f.existsAsFile()){auto er=loadClip(f,vocalTake);if(er.isEmpty()){vocalTakeWet=wet.load();vocalStart=recordStart;}s+=" "+f.getFileName()+(er.isEmpty()?" saved.":" "+er);}
  if(hasM&&midiTake.count){
   auto path=projectDir.getNonexistentChildFile("MIDI",".mid",false);auto out=path.createOutputStream();
   if(out){MidiMessageSequence seq;seq.addEvent(MidiMessage::tempoMetaEvent(500000),0);
    for(size_t k=0;k<midiTake.count;++k){const auto& e=midiTake.events[k];MidiMessage msg(e.bytes.data(),e.size,zi::midiTicks(e.frame,midiRate,120));seq.addEvent(msg);}
    seq.updateMatchedPairs();MidiFile mf;mf.setTicksPerQuarterNote(960);mf.addTrack(seq);if(mf.writeTo(*out))s+=" "+path.getFileName()+" saved.";else s+=" MIDI write failed.";
   }else s+=" Cannot open MIDI file.";
  }
  if(drops||midiTake.overflow)s+=" WARNING: dropped blocks/events; check take.";
  return s;
 }
 String play(){if(!ready||recording)return "Stop recording or select audio device.";std::lock_guard<std::mutex> g(guard);position=(int64_t)std::llround(cueSeconds*rate.load());midiPlaybackIndex=0;drumStart.fill(-1);running=true;return "Playing from cursor.";}
 bool idle()const{return !running&&!recording;}
 void seek(double sec){if(!idle())return;std::lock_guard<std::mutex> g(guard);cueSeconds=std::max(0.,sec);position=(int64_t)std::llround(cueSeconds*rate.load());}
 String importAudio(int lane,const File& f,double sec){
  if(!idle()||lane<0||lane>=(int)lanes.size())return "Select an audio track and stop transport.";
  Clip c;auto result=loadClip(f,c);if(result.isNotEmpty())return result;
  auto item=std::make_shared<Clip>(std::move(c)); std::lock_guard<std::mutex> g(guard);
  lanes[(size_t)lane].items.push_back({item,std::max(0.,sec),0,double(item->length())/item->rate});return {};
 }
 String compileScript(String text){if(running||recording)return "Stop transport before applying script.";zi::Script next;std::string err;if(!next.compile(text.toStdString(),rate.load(),err))return String(err);std::lock_guard<std::mutex> g(guard);script=next;scriptText=text;return {};}
 String addPlugin(const File& f,bool synth,int lane=-1){
  if(running||recording)return "Stop transport before loading plugins.";
  OwnedArray<PluginDescription> types;
  for(int i=0;i<formats.getNumFormats();++i){auto* format=formats.getFormat(i);if(format->fileMightContainThisPluginType(f.getFullPathName()))known.scanAndAddFile(f.getFullPathName(),false,types,*format);}
  if(types.isEmpty())return "No VST3 plugin found. Choose the top-level .vst3 bundle.";
  PluginDescription* choice=nullptr;for(auto* d:types)if(d->isInstrument==synth){choice=d;break;}
  if(!choice)return synth?"No instrument in this bundle.":"No effect in this bundle.";
  String error;auto p=formats.createPluginInstance(*choice,rate.load(),block,error);
  if(!p)return error.isNotEmpty()?error:"Plugin could not be instantiated.";
  auto layout=p->getBusesLayout();
  for(int b=0;b<layout.inputBuses.size();++b)layout.inputBuses.set(b,b==0&&!synth?AudioChannelSet::stereo():AudioChannelSet::disabled());
  for(int b=0;b<layout.outputBuses.size();++b)layout.outputBuses.set(b,b==0?AudioChannelSet::stereo():AudioChannelSet::disabled());
  if(!p->setBusesLayout(layout)||p->getTotalNumInputChannels()!=(synth?0:2)||p->getTotalNumOutputChannels()!=2)return "Only stereo effects and 2-output instruments supported in this preview.";
  p->setRateAndBufferSizeDetails(rate.load(),block);p->prepareToPlay(rate.load(),block);
  {std::lock_guard<std::mutex> g(guard);if(synth){if(instrument)instrument->releaseResources();instrument=std::move(p);}else if(lane>=0&&lane<(int)lanes.size())lanes[(size_t)lane].fx.push_back(std::move(p));else vocalPlugins.push_back(std::move(p));}
  return {};
 }
};
class EditorWindow final : public DocumentWindow {
public:
 EditorWindow(String title,AudioProcessorEditor* editor):DocumentWindow(title,panel,DocumentWindow::closeButton){
  setUsingNativeTitleBar(true);setContentOwned(editor,true);setResizable(false,false);centreWithSize(getWidth(),getHeight());setVisible(true);
 }
 void closeButtonPressed() override {setVisible(false);}
};
class DeviceWindow final:public DocumentWindow {
public:
 explicit DeviceWindow(AudioDeviceManager& d):DocumentWindow("Audio and MIDI settings",panel,DocumentWindow::closeButton){
  setUsingNativeTitleBar(true);auto* selector=new AudioDeviceSelectorComponent(d,1,2,2,2,true,false,true,false);
  selector->setSize(520,510);setContentOwned(selector,true);centreWithSize(getWidth(),getHeight());setVisible(true);
 }
 void closeButtonPressed()override{setVisible(false);}
};
class PatternGrid final:public Component {
 Engine& e;int lastLane=-1,lastStep=-1;bool erasing=false,painting=false;bool dragged=false;int currentLane=-1,currentStep=-1;
 bool hit(int x,int y,int& lane,int& step)const{lane=y/44;step=x*16/std::max(1,getWidth());return x>=0&&y>=0&&lane>=0&&lane<4&&step>=0&&step<16&&x<getWidth();}
 void set(int l,int st,int value){std::lock_guard<std::mutex> g(e.guard);e.steps[(size_t)l][(size_t)st]=value;}
 void paintRange(int lane,int step){if(lastLane==lane&&lastStep>=0){for(int j=std::min(lastStep,step);j<=std::max(lastStep,step);++j){if(j==lastStep)continue;set(lane,j,erasing?0:1);}}else set(lane,step,erasing?0:1);lastLane=lane;lastStep=step;repaint();}
public:
 explicit PatternGrid(Engine& engine):e(engine){}
 void paint(Graphics& g)override{g.fillAll(bg);int w=getWidth();int active=e.running?(int)((e.position.load()/std::max<int64_t>(1,(int64_t)std::llround(e.rate.load()*.125)))%16):-1;
  for(int l=0;l<4;++l)for(int st=0;st<16;++st){double x=double(st)*w/16,rr=double(st+1)*w/16;Rectangle<float> r((float)x+3,(float)(l*44+4),(float)(rr-x)-6,36.f);int v=e.steps[(size_t)l][(size_t)st];Colour c=v==2?Colour(0xff9bf3d4):v==1?Colour(0xff419f99):((st/4)%2?Colour(0xff2b3949):Colour(0xff243342));g.setColour(c);g.fillRoundedRectangle(r,4);if(st==active){g.setColour(Colours::white);g.drawRoundedRectangle(r,4,1.5f);}g.setColour(v?bg:muted);g.setFont(12.f);g.drawText(v==2?"A":String(st+1),r,Justification::centred);}
 }
 void mouseDown(const MouseEvent& ev)override{int l,st;if(!hit(ev.x,ev.y,l,st))return;painting=true;dragged=false;erasing=ev.mods.isRightButtonDown();lastLane=l;lastStep=st;currentLane=l;currentStep=st;if(erasing)set(l,st,0);else{std::lock_guard<std::mutex> g(e.guard);auto& v=e.steps[(size_t)l][(size_t)st];v=(v==0?1:2);}repaint();}
 void mouseDrag(const MouseEvent& ev)override{if(!painting)return;int l,st;if(!hit(ev.x,ev.y,l,st))return;if(l==lastLane&&st==lastStep)return;if(!dragged&&!erasing){set(currentLane,currentStep,1);dragged=true;}paintRange(l,st);}
 void mouseUp(const MouseEvent&)override{painting=false;lastLane=-1;lastStep=-1;}
};
class PatternPanel final: public Component,private Timer {
 Engine& e;PatternGrid grid;std::array<TextButton,4> sampleButtons;ToggleButton active{"Enable pattern playback"};Label info;
 std::unique_ptr<FileChooser> picker;
public:
 explicit PatternPanel(Engine& engine):e(engine),grid(engine){
  setSize(930,280);addAndMakeVisible(active);addAndMakeVisible(info);addAndMakeVisible(grid);active.setToggleState(e.drumsOn,dontSendNotification);active.onClick=[this]{e.drumsOn=active.getToggleState();};info.setText("Left: normal / accent  |  Drag to paint  |  Right: erase / drag erase",dontSendNotification);
  const char* names[]{"Kick","Snare","Hat","Percussion"};
  for(size_t lane=0;lane<4;++lane){auto& b=sampleButtons[lane];addAndMakeVisible(b);b.setButtonText(e.drumSamples[lane].name.isEmpty()?String(names[lane])+" / Load":e.drumSamples[lane].name);
   b.onClick=[this,lane]{if(e.running){info.setText("Stop transport to change a sample.",dontSendNotification);return;}picker=std::make_unique<FileChooser>("Choose an authorised sample",File{},"*.wav;*.aiff;*.flac");picker->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[this,lane](const FileChooser& ch){auto f=ch.getResult();if(f.existsAsFile()){auto er=e.loadClip(f,e.drumSamples[lane]);if(er.isEmpty())sampleButtons[lane].setButtonText(f.getFileName());info.setText(er.isEmpty()?"Sample loaded. Left: normal / accent; right: erase.":er,dontSendNotification);}});};
  }startTimerHz(20);
 }
 void timerCallback()override{for(auto& b:sampleButtons)b.setEnabled(!e.running);grid.repaint();}
 void paint(Graphics& g)override{g.fillAll(bg);}
 void resized()override{active.setBounds(12,10,220,27);info.setBounds(240,10,getWidth()-250,27);for(int l=0;l<4;++l)sampleButtons[(size_t)l].setBounds(12,56+l*44,155,32);grid.setBounds(174,50,getWidth()-185,176);}
};
class PatternWindow final:public DocumentWindow {
public:
 explicit PatternWindow(Engine& e):DocumentWindow("ZI Pattern Rack",panel,DocumentWindow::closeButton){setUsingNativeTitleBar(true);setContentOwned(new PatternPanel(e),true);centreWithSize(getWidth(),getHeight());setVisible(true);}
 void closeButtonPressed()override{setVisible(false);}
};
#include "ArrangeUI.h"
class App final:public JUCEApplication {
 struct Window final:DocumentWindow {
  Window():DocumentWindow("ZI Studio - 0.2 arrangement preview",bg,DocumentWindow::allButtons){setUsingNativeTitleBar(true);setContentOwned(new Studio(),true);setResizable(true,true);setResizeLimits(1050,700,2400,1600);centreWithSize(1360,860);setVisible(true);}
  void closeButtonPressed()override{JUCEApplication::getInstance()->systemRequestedQuit();}
 };
 std::unique_ptr<Window> win;
public:
 const String getApplicationName()override{return "ZI Studio";}const String getApplicationVersion()override{return "0.2";}bool moreThanOneInstanceAllowed()override{return false;}
 void initialise(const String&)override{LookAndFeel::getDefaultLookAndFeel().setColour(TextButton::buttonColourId,panel);LookAndFeel::getDefaultLookAndFeel().setColour(TextButton::textColourOffId,ink);LookAndFeel::getDefaultLookAndFeel().setColour(Label::textColourId,ink);win=std::make_unique<Window>();}
 void shutdown()override{win.reset();}void systemRequestedQuit()override{quit();}void anotherInstanceStarted(const String&)override{}
};
}
START_JUCE_APPLICATION(App)
