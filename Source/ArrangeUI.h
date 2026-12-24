#pragma once
// Included by Main.cpp after the engine and auxiliary windows.
class Arrangement final : public Component, public FileDragAndDropTarget {
 Engine& e;
 int dragLane=-1,dragItem=-1,dragKind=0,dragX=0;double oldStart=0,oldOffset=0,oldDuration=0;
 int xAt(double sec)const{return header+(int)std::lround((sec-viewStart)*pxPerSec);}
 double at(int x)const{return std::max(0.,viewStart+(x-header)/pxPerSec);}
 Rectangle<int> region(int row,double start,double duration)const{return {xAt(start),ruler+row*rowH+7,std::max(2,(int)std::lround(duration*pxPerSec)),rowH-14};}
 const Colour wave=Colour(0xff79d4c3), violet=Colour(0xffa99ce8), blue=Colour(0xff7caddd);
 void drawClip(Graphics& g,Rectangle<int> r,Colour c,String label,const Clip* clip=nullptr,double offset=0,double duration=0,bool sel=false){
  auto visible=r.getIntersection(Rectangle<int>(header,0,getWidth()-header,getHeight()));if(visible.isEmpty())return;
  g.setColour(c.withAlpha(sel?.36f:.22f));g.fillRect(r);g.setColour(c.withAlpha(sel?1.f:.65f));g.drawRect(r,sel?2:1);
  g.setColour(c.withAlpha(.95f));g.fillRect(r.removeFromTop(3));
  if(clip&&!clip->peaks.empty()&&duration>0&&clip->length()>0){
   auto span=double(clip->length())/clip->rate;int cy=r.getCentreY()+7;float amplitude=(float)(r.getHeight()/2-12);
   g.setColour(c.withAlpha(.9f));for(int x=std::max(header,r.getX()+1);x<std::min(getWidth(),r.getRight()-1);++x){
    auto f=(offset+duration*(x-r.getX())/std::max(1,r.getWidth()))/span;
    int ix=std::clamp((int)(f*clip->peaks.size()),0,(int)clip->peaks.size()-1);
    auto h=std::max(1.f,amplitude*std::min(1.f,clip->peaks[(size_t)ix]));g.drawVerticalLine(x,cy-h,cy+h);
   }
  }
  g.setColour(ink);g.setFont(12.f);g.drawText(label,r.reduced(7,2).removeFromTop(17),Justification::centredLeft,true);
 }
public:
 static constexpr int header=222,ruler=34,rowH=76;
 int selected=0,selectedItem=-1;double pxPerSec=54,viewStart=0;
 std::function<void()> changed;std::function<void(String)> status;
 explicit Arrangement(Engine& engine):e(engine){setWantsKeyboardFocus(true);}
 int rows()const{return 2+(int)e.lanes.size();}
 void notify(){if(changed)changed();repaint();}
 String name(int row)const{return row==0?String("Vocal"):row==1?String("MIDI instrument"):row>=2&&row<rows()?e.lanes[(size_t)row-2].name:String();}
 bool isMuted(int row)const{return row==0?e.vocalMute:row==1?e.midiMute:e.lanes[(size_t)row-2].mute;}
 bool soloed(int row)const{return row==0?e.vocalSolo:row==1?e.midiSolo:e.lanes[(size_t)row-2].solo;}
 void setMute(int row,bool val){std::lock_guard<std::mutex> g(e.guard);if(row==0)e.vocalMute=val;else if(row==1)e.midiMute=val;else e.lanes[(size_t)row-2].mute=val;}
 void setSolo(int row,bool val){std::lock_guard<std::mutex> g(e.guard);if(row==0)e.vocalSolo=val;else if(row==1)e.midiSolo=val;else e.lanes[(size_t)row-2].solo=val;}
 void addTrack(){if(!e.idle())return;{std::lock_guard<std::mutex> g(e.guard);e.lanes.emplace_back(String("Audio ")+String((int)e.lanes.size()+1));e.lanes.back().basic.prepare(e.rate.load());selected=rows()-1;selectedItem=-1;}notify();}
 void deleteTrack(){if(!e.idle()||selected<2)return;{std::lock_guard<std::mutex> g(e.guard);for(auto& p:e.lanes[(size_t)selected-2].fx)p->releaseResources();e.lanes.erase(e.lanes.begin()+selected-2);selected=std::min(selected,rows()-1);selectedItem=-1;}notify();}
 void removeItem(){if(!e.idle()||selected<2||selectedItem<0)return;{std::lock_guard<std::mutex> g(e.guard);auto& a=e.lanes[(size_t)selected-2].items;if(selectedItem<(int)a.size())a.erase(a.begin()+selectedItem);selectedItem=-1;}notify();}
 void duplicateItem(){if(!e.idle()||selected<2||selectedItem<0)return;{std::lock_guard<std::mutex> g(e.guard);auto& a=e.lanes[(size_t)selected-2].items;if(selectedItem<(int)a.size()){auto c=a[(size_t)selectedItem];c.start+=c.duration;a.push_back(c);selectedItem=(int)a.size()-1;}}notify();}
 void splitItem(){if(!e.idle()||selected<2||selectedItem<0)return;{std::lock_guard<std::mutex> g(e.guard);auto& a=e.lanes[(size_t)selected-2].items;if(selectedItem>=(int)a.size())return;auto& c=a[(size_t)selectedItem];zi::ItemTime head{c.start,c.offset,c.duration},tailTime;if(!zi::splitItemTime(head,tailTime,e.cueSeconds))return;auto tail=c;tail.start=tailTime.start;tail.offset=tailTime.offset;tail.duration=tailTime.duration;c.duration=head.duration;a.push_back(tail);selectedItem=(int)a.size()-1;}notify();}
 void importFile(int row,const File& f,double time){if(row<2){if(e.lanes.empty())addTrack();row=2;}auto result=e.importAudio(row-2,f,time);if(result.isEmpty()){selected=row;selectedItem=(int)e.lanes[(size_t)row-2].items.size()-1;}if(status)status(result.isEmpty()?"Audio imported. Drag clip to move; drag edges to trim.":result);notify();}
 bool isInterestedInFileDrag(const StringArray& f)override{return f.size()>0&&e.idle();}
 void filesDropped(const StringArray& files,int x,int y)override{if(!e.idle())return;int row=std::clamp((y-ruler)/rowH,0,rows()-1);double sec=at(x);for(const auto& f:files){if(row<2){addTrack();row=selected;}importFile(row,File(f),sec);if(selectedItem>=0&&selected>=2)sec+=e.lanes[(size_t)selected-2].items[(size_t)selectedItem].duration;}}
 void paint(Graphics& g)override{
  g.fillAll(Colour(0xff131c27));g.setColour(Colour(0xff1d2836));g.fillRect(0,0,getWidth(),ruler);g.fillRect(0,ruler,header,getHeight()-ruler);
  g.setFont(12.f);g.setColour(muted);g.drawText("TRACKS",12,0,header-16,ruler,Justification::centredLeft);
  
  for(int row=0;row<rows();++row){
   int y=ruler+row*rowH;g.setColour(row==selected?Colour(0xff25394a):row%2?Colour(0xff1b2835):Colour(0xff18232f));g.fillRect(0,y,header,rowH-1);
   g.setColour(row%2?Colour(0xff17212d):Colour(0xff141e29));g.fillRect(header,y,getWidth()-header,rowH-1);
   if(row==selected){g.setColour(teal);g.fillRect(0,y,3,rowH-1);}
   Colour c=row==0?wave:row==1?violet:blue;g.setColour(c);g.fillRect(12,y+11,4,18);
   g.setColour(ink);g.setFont(15.f);g.drawText(name(row),24,y+6,header-35,25,Justification::centredLeft,true);
   g.setFont(11.f);g.setColour(muted);g.drawText(row==0?"Mic / stereo input":row==1?"MIDI / VST3":String("Audio playback"),24,y+30,128,19,Justification::centredLeft,true);
   auto chip=[&](int x,String text,bool on,Colour col){g.setColour(on?col:Colour(0xff293a4c));g.fillRoundedRectangle((float)x,(float)(y+49),28,21,3);g.setColour(on?bg:ink);g.drawText(text,x,y+49,28,21,Justification::centred);};
   chip(24,"M",isMuted(row),Colours::orange);chip(58,"S",soloed(row),teal);
   if(row<2)chip(92,"R",row==0?e.armVocal.load():e.armMidi.load(),Colour(0xfff27873));
   if(row==0)chip(126,"IN",e.monitor,teal);
  }
  // Draw timeline only inside its region.
  Graphics::ScopedSaveState save(g);g.reduceClipRegion(Rectangle<int>(header,0,getWidth()-header,getHeight()));
  const double step=pxPerSec>=70?.5:2.;int k=(int)std::floor(viewStart/step);for(;xAt(k*step)<getWidth();++k){double t=k*step;int x=xAt(t);bool bar=std::abs(std::fmod(t,2.0))<.001;g.setColour(bar?Colour(0xff35485b):Colour(0xff263342));g.drawVerticalLine(x,(float)ruler,(float)getHeight());if(bar){g.setColour(muted);g.setFont(11.f);g.drawText(String((int)std::round(t/2)+1),x+4,0,50,ruler,Justification::centredLeft);}}
  if(e.recording&&e.takeHadVocal){drawClip(g,region(0,e.recordStart,double(e.takeFrames.load())/e.rate.load()),Colour(0xffef7878),"Recording...");}
  else if(e.vocalTake.length()>0)drawClip(g,region(0,e.vocalStart,double(e.vocalTake.length())/e.vocalTake.rate),wave,e.vocalTake.name,&e.vocalTake,0,double(e.vocalTake.length())/e.vocalTake.rate,selected==0);
  if(e.recording&&e.takeHadMidi)drawClip(g,region(1,e.recordStart,double(e.takeFrames.load())/e.rate.load()),Colour(0xffef7878),"MIDI recording...");
  else if(!e.recording&&e.midiTake.count){double d=double(e.midiTake.events[e.midiTake.count-1].frame)/e.midiRate+.15;auto r=region(1,e.midiStart,d);drawClip(g,r,violet,"MIDI take",nullptr,0,0,selected==1);g.setColour(violet);for(size_t n=0;n<e.midiTake.count;++n){const auto& v=e.midiTake.events[n];if(v.size>=3&&(v.bytes[0]&0xf0)==0x90&&v.bytes[2]>0){int x=xAt(e.midiStart+double(v.frame)/e.midiRate);int y=r.getY()+22+(127-v.bytes[1])*std::max(1,r.getHeight()-29)/128;g.fillRect(x,y,5,2);}}}
  for(size_t n=0;n<e.lanes.size();++n)for(size_t j=0;j<e.lanes[n].items.size();++j){auto& a=e.lanes[n].items[j];drawClip(g,region((int)n+2,a.start,a.duration),blue,a.clip->name,a.clip.get(),a.offset,a.duration,selected==(int)n+2&&selectedItem==(int)j);}
  int x=xAt(double(e.position.load())/e.rate.load());g.setColour(Colour(0xfff5bc65));g.drawVerticalLine(x,0,(float)getHeight());g.fillRect(x-3,0,7,5);
 }
 void mouseDown(const MouseEvent& ev)override{
  if(ev.mods.isRightButtonDown())return;grabKeyboardFocus();int x=ev.x,y=ev.y;dragLane=-1;dragItem=-1;dragKind=0;
  if(y<ruler){if(x>=header)e.seek(at(x));notify();return;}
  int row=(y-ruler)/rowH;if(row<0||row>=rows())return;selected=row;selectedItem=-1;
  if(x<header){int yy=(y-ruler)%rowH;if(yy>=48){if(x>=24&&x<52)setMute(row,!isMuted(row));else if(x>=58&&x<86)setSolo(row,!soloed(row));else if(x>=92&&x<120&&row<2&&e.idle()){if(row==0)e.armVocal=!e.armVocal.load();else e.armMidi=!e.armMidi.load();}else if(x>=126&&x<154&&row==0){e.monitor=!e.monitor.load();if(status&&e.monitor)status("Input monitor on. Use headphones and disable duplicate monitoring.");}}notify();return;}
  if(row>=2){auto& items=e.lanes[(size_t)row-2].items;for(int j=(int)items.size()-1;j>=0;--j){auto& c=items[(size_t)j];auto r=region(row,c.start,c.duration);if(r.contains(x,y)){selectedItem=j;if(e.idle()){dragLane=row-2;dragItem=j;dragX=x;oldStart=c.start;oldOffset=c.offset;oldDuration=c.duration;dragKind=x-r.getX()<6?2:r.getRight()-x<6?3:1;}notify();return;}}}
  e.seek(at(x));notify();
 }
 void mouseDrag(const MouseEvent& ev)override{
  if(dragLane<0||dragItem<0||!e.idle())return;
  double delta=(ev.x-dragX)/pxPerSec;{std::lock_guard<std::mutex> g(e.guard);auto& c=e.lanes[(size_t)dragLane].items[(size_t)dragItem];double span=double(c.clip->length())/c.clip->rate;
   if(dragKind==1)c.start=std::max(0.,oldStart+delta);
   if(dragKind==2){double d=std::clamp(delta,std::max(-oldStart,-oldOffset),oldDuration-.015);c.start=oldStart+d;c.offset=oldOffset+d;c.duration=oldDuration-d;}
   if(dragKind==3)c.duration=std::clamp(oldDuration+delta,.015,std::max(.015,span-oldOffset));
  }repaint();
 }
 void mouseUp(const MouseEvent&)override{dragLane=-1;dragItem=-1;dragKind=0;}
};
class Studio final : public Component,private Timer {
 std::unique_ptr<Engine> en=std::make_unique<Engine>();
 Arrangement arrange{*en};Viewport viewport;
 Label title,stats,status,pluginsLabel,scriptLabel,eqLabel,compLabel,selectedLabel,zoomLabel,scrollLabel;
 TextButton addTrackBtn{"+ Track"},deleteTrackBtn{"Remove track"},splitBtn{"Split"},duplicateBtn{"Duplicate"},deleteClipBtn{"Delete clip"},fxBtn{"FX / DSP"},rewindBtn{"|<"},renameBtn{"Rename"};
 ToggleButton muteBtn{"Mute"},soloBtn{"Solo"};
 Slider selectedGain,selectedPan,zoom,scroll;
 TextEditor trackName;
 bool showFx=false;
 TextButton device{"Audio / MIDI"},import{"Import local WAV"},folder{"Takes folder"},playBtn{"Play"},stopBtn{"Stop"},recordBtn{"Record"},patternBtn{"Pattern Rack"},addFx{"Add VST3 FX"},addSynth{"Load VST3 instrument"},vf{"Add VocalForge"},openFx{"Open editor"},removeFx{"Remove FX"},applyScript{"Apply script"};
 ToggleButton armV{"Arm vocal"},armM{"Arm MIDI"},monitor{"Monitor (headphones)"},stereo{"Stereo input"},wet{"Record post-FX"},eqOn{"EQ"},compOn{"Compressor"};
 ComboBox pluginSelect;
 Slider vocalF,backF,midiF,masterF,low,mid,high,thresh,ratio,attack,release,makeup;
 TextEditor scriptText;
 std::unique_ptr<FileChooser> chooser;
 std::unique_ptr<EditorWindow> editor;
 std::unique_ptr<DeviceWindow> deviceWindow;std::unique_ptr<PatternWindow> patternWindow;
 std::array<Label,12> sliderLabels;
 String lastStatus;
 const File bundled=File::getSpecialLocation(File::currentExecutableFile).getParentDirectory().getChildFile("VST3").getChildFile("ZI VocalForge.vst3");
 void tell(String text){status.setText(text,dontSendNotification);}
 void updateSelection(){
  auto row=arrange.selected;selectedLabel.setText(arrange.name(row),dontSendNotification);
  if(!trackName.hasKeyboardFocus(true))trackName.setText(arrange.name(row),false);
  float gain=row==0?en->vocalGain.load():row==1?en->instrumentGain.load():en->lanes[(size_t)row-2].gain;
  float pan=row==0?en->vocalPan:row==1?en->midiPan:en->lanes[(size_t)row-2].pan;
  selectedGain.setValue(gain,dontSendNotification);selectedPan.setValue(pan,dontSendNotification);
  muteBtn.setToggleState(arrange.isMuted(row),dontSendNotification);soloBtn.setToggleState(arrange.soloed(row),dontSendNotification);
  armV.setToggleState(en->armVocal.load(),dontSendNotification);armM.setToggleState(en->armMidi.load(),dontSendNotification);
  refreshPlugins();refreshBasic();resized();
 }
 std::vector<std::unique_ptr<AudioPluginInstance>>& selectedFx(){return arrange.selected>=2?en->lanes[(size_t)arrange.selected-2].fx:en->vocalPlugins;}
 zi::BasicFx& selectedBasic(){return arrange.selected>=2?en->lanes[(size_t)arrange.selected-2].basic:en->basic;}
 void refreshBasic(){
  if(arrange.selected==1){pluginsLabel.setText("FX / MIDI instrument",dontSendNotification);return;}
  pluginsLabel.setText("FX / "+arrange.name(arrange.selected),dontSendNotification);
  auto& x=selectedBasic();eqOn.setToggleState(x.eqOn,dontSendNotification);compOn.setToggleState(x.compOn,dontSendNotification);
  low.setValue(x.low,dontSendNotification);mid.setValue(x.mid,dontSendNotification);high.setValue(x.high,dontSendNotification);thresh.setValue(x.threshold,dontSendNotification);ratio.setValue(x.ratio,dontSendNotification);attack.setValue(x.attack,dontSendNotification);release.setValue(x.release,dontSendNotification);makeup.setValue(x.makeup,dontSendNotification);
 }
 void toggleFx(){showFx=!showFx;fxBtn.setButtonText(showFx?"Hide FX / DSP":"FX / DSP");for(Component* c:std::array<Component*,16>{&pluginsLabel,&scriptLabel,&eqLabel,&compLabel,&addFx,&addSynth,&vf,&openFx,&removeFx,&applyScript,&eqOn,&compOn,&pluginSelect,&scriptText,&stereo,&wet})c->setVisible(showFx);
  for(auto* s:{&low,&mid,&high,&thresh,&ratio,&attack,&release,&makeup})s->setVisible(showFx);for(int i=4;i<12;++i)sliderLabels[(size_t)i].setVisible(showFx);resized();
 }
 void slider(Slider& s,Label& l,String name,double min,double max,double value,double step){
  s.setRange(min,max,step);s.setValue(value,dontSendNotification);s.setSliderStyle(Slider::LinearHorizontal);s.setTextBoxStyle(Slider::TextBoxRight,false,60,22);
  l.setText(name,dontSendNotification);l.setColour(Label::textColourId,muted);addAndMakeVisible(l);addAndMakeVisible(s);
 }
 void refreshPlugins(){
  int old=pluginSelect.getSelectedId();pluginSelect.clear(dontSendNotification);
  if(arrange.selected==1){if(en->instrument)pluginSelect.addItem("MIDI: "+en->instrument->getName(),1000);}
  else {auto& fx=selectedFx();for(size_t i=0;i<fx.size();++i)pluginSelect.addItem(fx[i]->getName(),(int)i+1);}
  bool found=false;for(int n=0;n<pluginSelect.getNumItems();++n)if(pluginSelect.getItemId(n)==old)found=true;if(found)pluginSelect.setSelectedId(old,dontSendNotification);else if(pluginSelect.getNumItems())pluginSelect.setSelectedItemIndex(pluginSelect.getNumItems()-1,dontSendNotification);
 }
 void loadPlugin(File f,bool synth){editor.reset();if(synth){arrange.selected=1;arrange.selectedItem=-1;}else if(arrange.selected==1){tell("Select Vocal or an audio track for an effect.");return;}auto err=en->addPlugin(f,synth,arrange.selected>=2?arrange.selected-2:-1);updateSelection();tell(err.isEmpty()?"Plugin loaded.":err);}
 void choosePlugin(bool synth){
  if(en->running||en->recording){tell("Stop transport first.");return;}
  chooser=std::make_unique<FileChooser>("Choose an installed VST3 bundle",File("C:\\Program Files\\Common Files\\VST3"),"*.vst3");
  chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles|FileBrowserComponent::canSelectDirectories,[this,synth](const FileChooser& c){auto f=c.getResult();if(f.exists())loadPlugin(f,synth);});
 }
 void syncFx(){
  if(en->running||en->recording||arrange.selected==1)return;std::lock_guard<std::mutex> g(en->guard);
  auto& x=selectedBasic();x.eqOn=eqOn.getToggleState();x.compOn=compOn.getToggleState();x.low=(float)low.getValue();x.mid=(float)mid.getValue();x.high=(float)high.getValue();x.threshold=(float)thresh.getValue();x.ratio=(float)ratio.getValue();x.attack=(float)attack.getValue();x.release=(float)release.getValue();x.makeup=(float)makeup.getValue();x.update();
 }
public:
 Studio(){
  setWantsKeyboardFocus(true);
  for(auto* l:{&title,&stats,&status,&pluginsLabel,&scriptLabel,&eqLabel,&compLabel}){addAndMakeVisible(*l);l->setColour(Label::textColourId,ink);}
  title.setText("ZI STUDIO",dontSendNotification);title.setFont(Font(25.f,Font::bold));stats.setJustificationType(Justification::centredRight);status.setColour(Label::textColourId,teal);
  for(auto* b:{&device,&import,&folder,&playBtn,&stopBtn,&recordBtn,&patternBtn,&addFx,&addSynth,&vf,&openFx,&removeFx,&applyScript})addAndMakeVisible(*b);
  for(auto* b:{&armV,&armM,&monitor,&stereo,&wet,&eqOn,&compOn})addAndMakeVisible(*b);
  armV.setToggleState(true,dontSendNotification);armM.setToggleState(false,dontSendNotification);
  armV.onClick=[this]{en->armVocal=armV.getToggleState();};armM.onClick=[this]{en->armMidi=armM.getToggleState();};
  monitor.onClick=[this]{en->monitor=monitor.getToggleState();};stereo.onClick=[this]{en->stereoInput=stereo.getToggleState();};wet.onClick=[this]{en->wet=wet.getToggleState();};
  addAndMakeVisible(viewport);viewport.setViewedComponent(&arrange,false);viewport.setScrollBarsShown(true,false);
  arrange.changed=[this]{updateSelection();};arrange.status=[this](String text){tell(text);};
  for(auto* b:{&addTrackBtn,&deleteTrackBtn,&splitBtn,&duplicateBtn,&deleteClipBtn,&fxBtn,&rewindBtn,&renameBtn})addAndMakeVisible(*b);
  for(auto* b:{&muteBtn,&soloBtn})addAndMakeVisible(*b);
  for(auto* l:{&selectedLabel,&zoomLabel,&scrollLabel}){addAndMakeVisible(*l);l->setColour(Label::textColourId,muted);}
  selectedLabel.setFont(Font(16.f,Font::bold));zoomLabel.setText("Zoom",dontSendNotification);scrollLabel.setText("View",dontSendNotification);
  addAndMakeVisible(trackName);addAndMakeVisible(selectedGain);addAndMakeVisible(selectedPan);addAndMakeVisible(zoom);addAndMakeVisible(scroll);
  selectedGain.setRange(0,1.5,.01);selectedGain.setTextBoxStyle(Slider::TextBoxRight,false,48,20);
  selectedPan.setRange(-1,1,.01);selectedPan.setTextBoxStyle(Slider::TextBoxRight,false,48,20);
  zoom.setRange(14,150,1);zoom.setValue(54);zoom.setTextBoxStyle(Slider::NoTextBox,false,0,0);
  scroll.setRange(0,3600,.1);scroll.setValue(0);scroll.setTextBoxStyle(Slider::TextBoxRight,false,65,20);
  selectedGain.onValueChange=[this]{auto row=arrange.selected;auto val=(float)selectedGain.getValue();std::lock_guard<std::mutex> g(en->guard);if(row==0)en->vocalGain=val;else if(row==1)en->instrumentGain=val;else en->lanes[(size_t)row-2].gain=val;};
  selectedPan.onValueChange=[this]{auto row=arrange.selected;auto val=(float)selectedPan.getValue();std::lock_guard<std::mutex> g(en->guard);if(row==0)en->vocalPan=val;else if(row==1)en->midiPan=val;else en->lanes[(size_t)row-2].pan=val;};
  muteBtn.onClick=[this]{arrange.setMute(arrange.selected,muteBtn.getToggleState());arrange.repaint();};soloBtn.onClick=[this]{arrange.setSolo(arrange.selected,soloBtn.getToggleState());arrange.repaint();};
  zoom.onValueChange=[this]{arrange.pxPerSec=zoom.getValue();arrange.repaint();};scroll.onValueChange=[this]{arrange.viewStart=scroll.getValue();arrange.repaint();};
  addTrackBtn.onClick=[this]{arrange.addTrack();};deleteTrackBtn.onClick=[this]{editor.reset();arrange.deleteTrack();};splitBtn.onClick=[this]{arrange.splitItem();};duplicateBtn.onClick=[this]{arrange.duplicateItem();};deleteClipBtn.onClick=[this]{arrange.removeItem();};
  fxBtn.onClick=[this]{toggleFx();};rewindBtn.onClick=[this]{if(en->idle()){en->seek(0);scroll.setValue(0);arrange.repaint();}};
  renameBtn.onClick=[this]{if(en->idle()&&arrange.selected>=2&&trackName.getText().isNotEmpty()){std::lock_guard<std::mutex> g(en->guard);en->lanes[(size_t)arrange.selected-2].name=trackName.getText().substring(0,50);}updateSelection();arrange.repaint();};
  addAndMakeVisible(pluginSelect);addAndMakeVisible(scriptText);scriptText.setMultiLine(true);scriptText.setReturnKeyStartsNewLine(true);scriptText.setText("# Editable DSP, empty = bypass\n# gain_db -3\n# lowpass_hz 12000",false);
  pluginsLabel.setText("FX / Vocal chain and MIDI instrument",dontSendNotification);scriptLabel.setText("ZI DSP script (restricted syntax; not JSFX)",dontSendNotification);
  eqLabel.setText("EQ / 3 fixed bands",dontSendNotification);compLabel.setText("Compressor / stereo linked",dontSendNotification);
  slider(vocalF,sliderLabels[0],"Vocal",0,1.5,.5,.01);slider(backF,sliderLabels[1],"Audio",0,1.5,.5,.01);slider(midiF,sliderLabels[2],"Instrument",0,1.5,.5,.01);slider(masterF,sliderLabels[3],"Master",0,1,.7,.01);
  vocalF.onValueChange=[this]{en->vocalGain=(float)vocalF.getValue();};backF.onValueChange=[this]{en->trackGain=(float)backF.getValue();};midiF.onValueChange=[this]{en->instrumentGain=(float)midiF.getValue();};masterF.onValueChange=[this]{en->masterGain=(float)masterF.getValue();};
  slider(low,sliderLabels[4],"120 Hz",-12,12,0,.1);slider(mid,sliderLabels[5],"1.2 kHz",-12,12,0,.1);slider(high,sliderLabels[6],"6 kHz",-12,12,0,.1);slider(thresh,sliderLabels[7],"Thresh dB",-60,0,-18,.1);slider(ratio,sliderLabels[8],"Ratio",1,20,3,.1);slider(attack,sliderLabels[9],"Attack ms",.1,100,10,.1);slider(release,sliderLabels[10],"Release ms",5,1000,100,1);slider(makeup,sliderLabels[11],"Makeup dB",-12,12,0,.1);
  for(auto* s:{&low,&mid,&high,&thresh,&ratio,&attack,&release,&makeup})s->onValueChange=[this]{syncFx();};eqOn.onClick=compOn.onClick=[this]{syncFx();};
  device.onClick=[this]{
   if(en->running||en->recording){tell("Stop transport before changing devices.");return;}
   if(deviceWindow){deviceWindow->setVisible(true);return;}
   deviceWindow=std::make_unique<DeviceWindow>(en->devices);
  };
  import.onClick=[this]{if(!en->idle()){tell("Stop transport first.");return;}if(arrange.selected<2){if(en->lanes.empty())arrange.addTrack();else {arrange.selected=2;arrange.selectedItem=-1;updateSelection();}}chooser=std::make_unique<FileChooser>("Choose your own or authorised audio",File{},"*.wav;*.aiff;*.flac");chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[this](const FileChooser& c){if(c.getResult().existsAsFile())arrange.importFile(arrange.selected,c.getResult(),en->cueSeconds);});};
  patternBtn.onClick=[this]{if(!patternWindow)patternWindow=std::make_unique<PatternWindow>(*en);else patternWindow->setVisible(true);};folder.onClick=[this]{en->projectDir.revealToUser();};playBtn.onClick=[this]{if(deviceWindow)deviceWindow->setVisible(false);tell(en->play());};stopBtn.onClick=[this]{tell(en->stop());};recordBtn.onClick=[this]{if(deviceWindow)deviceWindow->setVisible(false);auto e=en->startRecord();tell(e.isEmpty()?"Recording armed tracks to disk.":e);};
  addFx.onClick=[this]{choosePlugin(false);};addSynth.onClick=[this]{choosePlugin(true);};
  vf.onClick=[this]{if(bundled.exists())loadPlugin(bundled,false);else tell("Bundled VocalForge not found. Build/package or choose your installed VST3.");};
  openFx.onClick=[this]{auto id=pluginSelect.getSelectedId();AudioProcessor* p=id==1000?en->instrument.get():id>0&&(size_t)id<=selectedFx().size()?selectedFx()[(size_t)id-1].get():nullptr;if(!p){tell("Select a plugin.");return;}editor.reset();auto* e=p->hasEditor()?p->createEditorIfNeeded():nullptr;if(!e)e=new GenericAudioProcessorEditor(*p);editor=std::make_unique<EditorWindow>(p->getName(),e);};
  removeFx.onClick=[this]{if(en->running||en->recording)return;int id=pluginSelect.getSelectedId();editor.reset();{std::lock_guard<std::mutex> g(en->guard);if(id==1000&&en->instrument){en->instrument->releaseResources();en->instrument.reset();}else if(id>0&&(size_t)id<=selectedFx().size()){auto& fx=selectedFx();fx[(size_t)id-1]->releaseResources();fx.erase(fx.begin()+id-1);}}refreshPlugins();};
  applyScript.onClick=[this]{auto e=en->compileScript(scriptText.getText());tell(e.isEmpty()?"Script applied.":e);};tell("Choose Audio / MIDI. Import audio or drag files onto a track. Click the ruler to set the cursor.");showFx=true;toggleFx();vocalF.setVisible(false);backF.setVisible(false);midiF.setVisible(false);for(int i=0;i<3;++i)sliderLabels[(size_t)i].setVisible(false);armV.setVisible(false);armM.setVisible(false);monitor.setVisible(false);setSize(1360,860);updateSelection();startTimerHz(20);
 }
 ~Studio() override {stopTimer();editor.reset();patternWindow.reset();deviceWindow.reset();if(en->recording)en->stop();}
 void timerCallback() override {
  auto seconds=double(en->position.load())/en->rate.load();
  stats.setText(String(seconds,2)+" s  |  120 BPM  |  "+String(en->rate.load(),0)+" Hz / "+String(en->bufferSize.load())+" samples  |  FX delay "+String(en->latency.load()),dontSendNotification);
  bool idle=en->idle();for(auto* b:{&device,&import,&addFx,&addSynth,&vf,&removeFx,&applyScript,&playBtn,&recordBtn,&addTrackBtn,&deleteTrackBtn,&splitBtn,&duplicateBtn,&deleteClipBtn,&renameBtn})b->setEnabled(idle);
  deleteTrackBtn.setEnabled(idle&&arrange.selected>=2);renameBtn.setEnabled(idle&&arrange.selected>=2);
  for(auto* b:{&splitBtn,&duplicateBtn,&deleteClipBtn})b->setEnabled(idle&&arrange.selected>=2&&arrange.selectedItem>=0);
  for(auto* b:{&armV,&armM,&stereo,&wet,&eqOn,&compOn})b->setEnabled(idle);for(auto* f:{&low,&mid,&high,&thresh,&ratio,&attack,&release,&makeup})f->setEnabled(idle&&arrange.selected!=1);eqOn.setEnabled(idle&&arrange.selected!=1);compOn.setEnabled(idle&&arrange.selected!=1);addFx.setEnabled(idle&&arrange.selected!=1);vf.setEnabled(idle&&arrange.selected!=1);applyScript.setEnabled(idle&&arrange.selected==0);
  arrange.repaint();repaint();
 }
 bool keyPressed(const KeyPress& k) override {if(k==KeyPress::spaceKey){if(en->running||en->recording)tell(en->stop());else{if(deviceWindow)deviceWindow->setVisible(false);tell(en->play());}return true;}return false;}
 void paint(Graphics& g) override {
  g.fillAll(bg);g.setColour(Colour(0xff1a2634));g.fillRect(0,0,getWidth(),104);
  g.setColour(teal);g.fillRoundedRectangle(16.f,14.f,34.f,34.f,7.f);
  g.setColour(bg);Path z;z.startNewSubPath(22.f,22.f);z.lineTo(36.f,22.f);z.lineTo(22.f,39.f);z.lineTo(36.f,39.f);g.strokePath(z,PathStrokeType(3.5f));g.fillRect(40,22,4,17);
  int bottom=showFx?getHeight()-288:getHeight()-112;g.setColour(Colour(0xff202e3d));g.fillRect(0,bottom,getWidth(),getHeight()-bottom);
  g.setColour(muted);g.setFont(12.f);g.drawText("Gain",228,bottom+9,50,24,Justification::centredLeft);g.drawText("Pan",430,bottom+9,45,24,Justification::centredLeft);
  int meterX=getWidth()-230;g.setColour(Colour(0xff101823));g.fillRect(meterX,bottom+44,208,6);g.setColour(en->levelOut.load()>=1?Colours::salmon:teal);g.fillRect(meterX,bottom+44,(int)(208*std::clamp((Decibels::gainToDecibels(en->levelOut.load(),-60.f)+60.f)/60.f,0.f,1.f)),6);
 }
 void resized() override {
  int w=getWidth(),h=getHeight();if(w<100||h<100)return;
  title.setBounds(58,12,230,38);stats.setBounds(w/2,12,w/2-18,38);
  int x=16;auto tb=[&](TextButton& b,int width){b.setBounds(x,62,width,32);x+=width+6;};
  tb(rewindBtn,42);tb(playBtn,68);tb(stopBtn,65);tb(recordBtn,82);tb(addTrackBtn,90);tb(import,116);tb(device,104);tb(patternBtn,110);tb(fxBtn,106);tb(folder,100);
  int bottom=showFx?h-288:h-112;
  viewport.setBounds(12,110,w-24,std::max(80,bottom-146));arrange.setSize(std::max(100,w-42),std::max(viewport.getHeight(),Arrangement::ruler+arrange.rows()*Arrangement::rowH));
  int toolsY=bottom-32;
  splitBtn.setBounds(12,toolsY,65,27);duplicateBtn.setBounds(83,toolsY,85,27);deleteClipBtn.setBounds(174,toolsY,90,27);deleteTrackBtn.setBounds(270,toolsY,110,27);
  zoomLabel.setBounds(w-330,toolsY,42,27);zoom.setBounds(w-290,toolsY,100,27);scrollLabel.setBounds(w-188,toolsY,42,27);scroll.setBounds(w-144,toolsY,132,27);
  selectedLabel.setBounds(14,bottom+4,200,25);trackName.setBounds(14,bottom+32,135,25);renameBtn.setBounds(154,bottom+32,65,25);
  selectedGain.setBounds(270,bottom+8,150,25);selectedPan.setBounds(474,bottom+8,150,25);
  muteBtn.setBounds(270,bottom+33,80,25);soloBtn.setBounds(355,bottom+33,80,25);
  masterF.setBounds(w-184,bottom+7,168,26);sliderLabels[3].setBounds(w-242,bottom+7,60,26);
  status.setBounds(14,h-34,w-28,28);
  if(!showFx)return;
  int fy=bottom+66;pluginsLabel.setBounds(14,fy,w-28,23);
  x=14;for(auto* b:{&addFx,&vf,&addSynth,&openFx,&removeFx}){int a=b==&addSynth?150:b==&vf?120:95;b->setBounds(x,fy+26,a,26);x+=a+4;}
  pluginSelect.setBounds(x+4,fy+26,std::max(130,w-x-18),26);
  int yy=fy+58,third=(w-32)/3;
  eqLabel.setBounds(14,yy,third,20);eqOn.setBounds(14+third-80,yy,80,20);compLabel.setBounds(14+third,yy,third-90,20);compOn.setBounds(14+2*third-98,yy,98,20);
  std::array<Slider*,12> sliders{&vocalF,&backF,&midiF,&masterF,&low,&mid,&high,&thresh,&ratio,&attack,&release,&makeup};
  auto sl=[&](int i,int sx,int sy,int width){sliderLabels[(size_t)i].setBounds(sx,sy,74,20);sliders[(size_t)i]->setBounds(sx+74,sy,std::max(50,width-74),20);};
  for(int i=4;i<7;++i)sl(i,14,yy+22+(i-4)*20,third-10);
  for(int i=7;i<12;++i)sl(i,14+third,yy+20+(i-7)*18,third-10);
  int sx=14+2*third;scriptLabel.setBounds(sx,yy,third,20);scriptText.setBounds(sx,yy+22,third-12,54);applyScript.setBounds(sx,yy+78,100,22);
  stereo.setBounds(14,yy+85,118,22);wet.setBounds(132,yy+85,145,22);
 }
};
