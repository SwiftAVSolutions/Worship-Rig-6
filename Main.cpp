#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
using namespace juce;
namespace {
const char* keys[] = {"comp","drive","level","bass","mid","treble","chorus","trem","d1","d2","fb","verb","size","shim"};
struct Preset { const char* name; float bpm; float v[14]; };
// Starting points inspired by each style, not the teams' actual patches
const Preset presets[] = {
 {"Hillsong-style ambient",72,{.5f,.15f,1,0,-2,2,.3f,0,.45f,.25f,.45f,.5f,.75f,.15f}},
 {"Hillsong-style lead",72,{.6f,.55f,.8f,0,2,2,.15f,0,.4f,.25f,.4f,.3f,.6f,0}},
 {"Bethel-style swells",68,{.6f,.1f,1,-2,-2,1,.35f,0,.35f,.4f,.6f,.7f,.95f,.35f}},
 {"Bethel-style edge",70,{.4f,.35f,.95f,1,1,3,0,.25f,.35f,.2f,.4f,.4f,.7f,.08f}},
 {"Elevation-style anthem",76,{.45f,.65f,.75f,1,2,2,0,0,.3f,.15f,.35f,.25f,.5f,0}},
 {"Maverick City-style warm",66,{.55f,.12f,1,2,0,-1,.4f,.15f,0,.2f,.25f,.3f,.55f,0}},
 {"Passion-style drive",128,{.4f,.45f,.85f,-1,1,3,0,0,.45f,.1f,.35f,.2f,.4f,0}},
 {"Dry clean",72,{.3f,0,1,0,0,0,0,0,0,0,0,.1f,.3f,0}},
 {"Clean verse",72,{0.55f,0.05f,1.00f,0.00f,-1.00f,2.00f,0.20f,0.00f,0.20f,0.00f,0.25f,0.30f,0.55f,0.00f}},
 {"Pad swell",68,{0.60f,0.05f,1.00f,-1.00f,-3.00f,0.00f,0.30f,0.00f,0.30f,0.35f,0.55f,1.10f,0.98f,0.50f}},
 {"Chime rhythm",74,{0.45f,0.30f,0.95f,0.00f,1.00f,2.00f,0.00f,0.00f,0.35f,0.00f,0.30f,0.30f,0.55f,0.00f}},
 {"Chime lead",74,{0.55f,0.50f,0.85f,0.00f,3.00f,1.00f,0.10f,0.00f,0.45f,0.25f,0.40f,0.40f,0.65f,0.05f}},
 {"Verse ambient",70,{0.50f,0.10f,1.00f,-1.00f,-1.00f,1.00f,0.25f,0.00f,0.40f,0.30f,0.45f,0.60f,0.80f,0.20f}},
 {"Chorus drive",76,{0.45f,0.55f,0.80f,0.00f,2.00f,1.00f,0.00f,0.00f,0.30f,0.00f,0.30f,0.30f,0.50f,0.00f}},
 {"Bridge build",76,{0.50f,0.45f,0.85f,0.00f,1.00f,3.00f,0.00f,0.00f,0.55f,0.30f,0.55f,0.55f,0.80f,0.15f}},
 {"Big lead",72,{0.60f,0.65f,0.75f,0.00f,4.00f,0.00f,0.15f,0.00f,0.45f,0.30f,0.40f,0.45f,0.70f,0.00f}},
 {"Edge dotted",128,{0.45f,0.30f,0.95f,-1.00f,1.00f,3.00f,0.00f,0.00f,0.55f,0.00f,0.40f,0.30f,0.50f,0.00f}},
 {"Warm rhythm",66,{0.50f,0.20f,1.00f,2.00f,0.00f,-1.00f,0.15f,0.00f,0.00f,0.20f,0.20f,0.30f,0.50f,0.00f}},
 {"Gospel trem",66,{0.45f,0.15f,1.00f,1.00f,0.00f,0.00f,0.00f,0.50f,0.00f,0.15f,0.20f,0.35f,0.60f,0.00f}},
 {"Acoustic room",72,{0.50f,0.00f,1.00f,0.00f,0.00f,0.00f,0.15f,0.00f,0.00f,0.15f,0.20f,0.35f,0.50f,0.00f}},
 {"Shimmer intro",68,{0.55f,0.10f,1.00f,-2.00f,-2.00f,2.00f,0.30f,0.00f,0.35f,0.30f,0.50f,1.00f,0.95f,0.65f}},
 {"Rock anthem",128,{0.35f,0.60f,0.75f,0.00f,2.00f,2.00f,0.00f,0.00f,0.20f,0.00f,0.25f,0.20f,0.40f,0.00f}},
 {"Soft lead",70,{0.65f,0.35f,0.95f,1.00f,2.00f,-1.00f,0.20f,0.00f,0.40f,0.30f,0.40f,0.55f,0.75f,0.10f}},
 {"Tight drive",130,{0.35f,0.50f,0.80f,-2.00f,2.00f,2.00f,0.00f,0.00f,0.00f,0.25f,0.20f,0.15f,0.30f,0.00f}}};

struct Amp { const char* name; float hp, gain, bias; int stages; float bass, midHz, mid, treble, pres, cabLo, cabHi, out; };
const Amp amps[] = {
 {"Fender Deluxe Reverb style",70,1.3f,0,1,2,500,-5,3,1,80,6000,.8f},
 {"Fender Twin Reverb style",100,1.1f,0,1,0,600,-6,5,3,90,7000,.85f},
 {"Roland JC-120 style",50,1,0,1,3,800,-1,0,-2,70,4500,.85f},
 {"Fender Tweed Deluxe style",60,2.5f,.2f,1,3,700,2,-2,0,80,4500,.65f},
 {"Fender Bassman style",80,5,.3f,1,2,900,3,0,1,90,4800,.55f},
 {"Fender Champ style",150,4,.25f,1,-2,1000,4,0,0,130,4200,.6f},
 {"Vox AC15 style",110,3,.15f,1,-2,1500,2,4,4,90,6500,.6f},
 {"Vox AC30 style",140,6,.2f,1,-3,1800,3,5,4,90,6500,.5f},
 {"Matchless DC-30 style",100,4,.1f,1,0,1200,2,3,3,85,6200,.55f},
 {"Dumble ODS style",120,5,.1f,2,1,800,5,-1,1,90,5000,.45f},
 {"Marshall Plexi style",110,8,.15f,1,-1,800,4,2,3,85,5500,.45f},
 {"Marshall JCM800 style",150,7,.1f,2,0,900,4,2,3,85,5300,.4f},
 {"Orange AD30 style",100,7,.35f,1,0,1100,3,2,2,90,5800,.45f},
 {"Mesa Boogie Mark style",140,9,.1f,2,1,1000,6,-2,0,90,4800,.38f},
 {"Peavey 5150 style",160,14,0,2,3,700,-5,3,4,80,5200,.35f},
 {"Mesa Rectifier style",130,18,0,2,4,600,-7,3,3,75,5000,.33f}};
const int numAmps=16;
const int presetAmp[]={7,12,9,9,11,4,11,1,2,2,8,8,7,11,9,14,7,5,1,2,9,12,10,13}; // 0 = no amp
StringArray ampNames() { StringArray a{"Off"}; for (auto& m : amps) a.add(m.name); return a; }

AudioProcessorValueTreeState::ParameterLayout layout() {
  AudioProcessorValueTreeState::ParameterLayout l;
  auto f = [&](const char* id, const char* name, float lo, float hi, float def) {
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1}, name, NormalisableRange<float>(lo,hi), def)); };
  auto b = [&](const char* id, const char* name, bool def) {
    l.add(std::make_unique<AudioParameterBool>(ParameterID{id,1}, name, def)); };
  l.add(std::make_unique<AudioParameterChoice>(ParameterID{"amp",1},"Amp",ampNames(),1));
  l.add(std::make_unique<AudioParameterChoice>(ParameterID{"guitar",1},"Guitar voicing",
    StringArray{"Off","Strat","Tele","Les Paul","Semi-hollow","Dreadnought acoustic","Jumbo acoustic"},0));
  b("mute","Mute",false); b("input2","Use input 2",false);
  f("gain","Input gain",0,3,1); f("gate","Gate threshold (dB)",-90,-30,-60);
  f("comp","Compressor",0,1,.5f); f("drive","Drive",0,1,.15f); f("level","Drive level",0,1.5f,1);
  f("bass","Bass (dB)",-12,12,0); f("mid","Middle (dB)",-12,12,-2); f("treble","Treble (dB)",-12,12,2);
  b("cab","Cab sim",true);
  f("chorus","Chorus",0,1,.3f); f("trem","Tremolo",0,.9f,0);
  f("bpm","Tempo (BPM)",40,200,72); f("d1","Dotted eighth delay",0,.8f,.45f); f("d2","Quarter delay",0,.8f,.25f);
  f("fb","Delay repeats",0,.75f,.45f);
  f("verb","Reverb mix",0,1.2f,.5f); f("size","Reverb size",0,1,.75f); f("shim","Shimmer",0,.7f,.15f);
  f("master","Master volume",0,1,.5f);
  return l;
}
}

class Rig : public AudioProcessor {
public:
  Rig() : AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo())
                                          .withOutput("Out",AudioChannelSet::stereo())),
          state(*this,nullptr,"rig",layout()) {}
  AudioProcessorValueTreeState state;
  float p(const char* id) const { return state.getRawParameterValue(id)->load(); }
  void set(const char* id, float v) {
    auto* q = state.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
  void load(int i) {
    for (int k=0;k<14;++k) set(keys[k], presets[i].v[k]);
    set("bpm", presets[i].bpm); set("amp",(float)presetAmp[i]); set("cab",1);
  }
  void prepareToPlay(double rate, int maxBlock) override {
    sr = rate; block = jmax(64,maxBlock); for (auto& q : slot) ready(q);
    dsp::ProcessSpec s{rate,1,1};
    gate.prepare(s); comp.prepare(s); chorus.prepare(s);
    gate.setRatio(4); gate.setAttack(1); gate.setRelease(120);
    comp.setRatio(4); comp.setAttack(8); comp.setRelease(180);
    chorus.setRate(.8f); chorus.setDepth(.25f); chorus.setCentreDelay(12); chorus.setFeedback(0);
    for (auto* d : {&d1,&d2}) { d->setMaximumDelayInSamples((int)(rate*2)); d->prepare(s); }
    window = (float)(rate*.08); shifter.setMaximumDelayInSamples((int)window+4); shifter.prepare(s);
    reverb.setSampleRate(rate); reverb.reset();
    update(); for (auto& x : filt) x.reset(); for (auto& x : ampF) x.reset(); for (auto& x : gtr) x.reset();
    phase = lfo = 0; time = (float)(60.0/p("bpm")*rate);
  }
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& l) const override {
    return l.getMainOutputChannelSet()==AudioChannelSet::stereo()
        && !l.getMainInputChannelSet().isDisabled(); }
  void core(AudioBuffer<float>& buf) {
    ScopedNoDenormals nd;
    update();
    const int in = (p("input2")>.5f && getTotalNumInputChannels()>1) ? 1 : 0;
    auto* L = buf.getWritePointer(0); auto* R = buf.getWritePointer(1);
    const float gain=p("gain"), c=p("comp"), drive=roundToInt(p("guitar"))>=5 ? 0.f : p("drive"), level=p("level")*(1-drive*.5f),
      trem=p("trem"), a1=p("d1"), a2=p("d2"), fb=p("fb"), verb=p("verb"), shim=p("shim"),
      vol=p("mute")>.5f ? 0 : p("master"), k=1+drive*40;
    const int guitar = roundToInt(p("guitar"));
    const bool cab = p("cab")>.5f && guitar<5;
    const int model = guitar>=5 ? 0 : roundToInt(p("amp"));
    const float target=(float)(60.0/p("bpm")*sr);
    for (int i=0;i<buf.getNumSamples();++i) {
      float x = buf.getSample(in,i)*gain;
      if (guitar>0) for (auto& q : gtr) x = q.processSample(x);
      x = gate.processSample(0,x);
      x = comp.processSample(0,x)*(1+c);
      if (drive>.01f) x = std::tanh(k*x)/std::tanh(k);
      x *= level;
      if (model>0) {
        const Amp& m=amps[model-1];
        x = ampF[1].processSample(ampF[0].processSample(x));
        for (int n=0;n<m.stages;++n)
          x = std::tanh(x*(n==0?m.gain:2.f)+m.bias)-std::tanh(m.bias);
        for (int n=2;n<6;++n) x = ampF[n].processSample(x);
        x *= m.out;
      }
      for (int n=0;n<3;++n) x = filt[n].processSample(x);
      if (cab) for (int n=3;n<6;++n) x = filt[n].processSample(x);
      float* one[] = { &x };
      dsp::AudioBlock<float> block1(one,1,1);
      chorus.process(dsp::ProcessContextReplacing<float>(block1));
      x *= 1-trem*(.5f+.5f*std::sin(lfo));
      lfo += (float)(MathConstants<double>::twoPi*5/sr);
      if (lfo>MathConstants<float>::twoPi) lfo -= MathConstants<float>::twoPi;

      time += (target-time)*.0005f;
      const float e1=d1.popSample(0,time*.75f), e2=d2.popSample(0,time);
      d1.pushSample(0,x+e1*fb); d2.pushSample(0,x+e2*fb);
      const float bus = x+e1*a1+e2*a2;

      // octave-up shimmer: two crossfaded ramping delays
      shifter.pushSample(0,bus);
      const float ph2 = std::fmod(phase+.5f,1.f);
      float up = shifter.popSample(0,window*(1-phase),false)*std::sin(MathConstants<float>::pi*phase);
      up += shifter.popSample(0,window*(1-ph2))*std::sin(MathConstants<float>::pi*ph2);
      phase += 1/window; if (phase>=1) phase -= 1;

      float wl = bus+up*shim*2, wr = wl;
      reverb.processStereo(&wl,&wr,1);
      auto out = [vol](float v) { v*=vol; return std::abs(v)<.8f ? v
        : std::copysign(.8f+.19f*std::tanh((std::abs(v)-.8f)/.19f), v); };
      L[i] = out(bus+wl*verb); R[i] = out(bus+wr*verb);
    }
  }
  AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const String getName() const override { return "Worship Rig"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 8; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const String getProgramName(int) override { return {}; }
  void changeProgramName(int,const String&) override {}
  struct Slot { std::unique_ptr<AudioPluginInstance> fx; PluginDescription desc; bool on=false; AudioBuffer<float> tmp; };
  Slot slot[2];
  std::atomic<int> midiEvent{-1}, ringPos{0};
  std::atomic<float> inPeak{0}, outPeak{0};
  static constexpr int ringSize=32768;
  float ring[ringSize]={};
  double rate() const { return sr; }
  std::function<void()> closeWindows;
  void run(Slot& s, AudioBuffer<float>& buf, MidiBuffer& m) {
    const int n=buf.getNumSamples();
    if (!s.on || !s.fx || n>s.tmp.getNumSamples()) return;
    AudioBuffer<float> t(s.tmp.getArrayOfWritePointers(), s.tmp.getNumChannels(), n);
    t.clear(); for (int c=0;c<2;++c) t.copyFrom(c,0,buf,c,0,n);
    s.fx->processBlock(t,m);
    for (int c=0;c<2;++c) buf.copyFrom(c,0,t,jmin(c,jmax(0,s.fx->getTotalNumOutputChannels()-1)),0,n);
  }
  void processBlock(AudioBuffer<float>& buf, MidiBuffer& midi) override {
    for (const auto meta : midi) { auto m=meta.getMessage();
      if (m.isProgramChange()) midiEvent=1000+m.getProgramChangeNumber();
      else if (m.isController() && m.getControllerValue()>=64) midiEvent=m.getControllerNumber(); }
    MidiBuffer none;
    const ScopedTryLock l(lock);
    const int in = (p("input2")>.5f && getTotalNumInputChannels()>1) ? 1 : 0;
    buf.copyFrom(1-in,0,buf,in,0,buf.getNumSamples());
    int w=ringPos.load();
    for (int i=0;i<buf.getNumSamples();++i) { ring[w]=buf.getSample(in,i); w=(w+1)%ringSize; }
    ringPos=w;
    inPeak=jmax(inPeak.load(), buf.getMagnitude(in,0,buf.getNumSamples())*p("gain"));
    if (l.isLocked()) run(slot[0],buf,none);
    core(buf);
    if (l.isLocked()) run(slot[1],buf,none);
    if (p("mute")>.5f) buf.clear();
    outPeak=jmax(outPeak.load(), buf.getMagnitude(0,buf.getNumSamples()));
  }
  void ready(Slot& s) {
    if (!s.fx) return;
    s.fx->setPlayConfigDetails(2,2,sr,block); s.fx->prepareToPlay(sr,block);
    s.tmp.setSize(jmax(2,s.fx->getTotalNumInputChannels(),s.fx->getTotalNumOutputChannels()),block);
  }
  bool loadPlugin(int i, const PluginDescription& d) {
    if (closeWindows) closeWindows();
    VST3PluginFormat format; String err;
    Slot n; n.fx=format.createInstanceFromDescription(d,sr,block,err);
    if (!n.fx) return false;
    n.desc=d; n.on=true; ready(n);
    const ScopedLock l(lock); std::swap(slot[i],n); return true;
  }
  std::unique_ptr<XmlElement> snapshot() {
    auto x=state.copyState().createXml();
    for (int i=0;i<2;++i) if (slot[i].on && slot[i].fx) {
      auto* e=x->createNewChildElement("PLUG"); e->setAttribute("slot",i);
      MemoryBlock m; slot[i].fx->getStateInformation(m); e->setAttribute("data",m.toBase64Encoding());
      e->addChildElement(slot[i].desc.createXml().release()); }
    return x;
  }
  void restore(const XmlElement& src, bool keepLevels) {
    XmlElement x(src);
    const float mu=p("mute"), in=p("input2"), vol=p("master"), gn=p("gain"), gt=p("guitar");
    slot[0].on=slot[1].on=false;
    for (auto* e : x.getChildWithTagNameIterator("PLUG")) {
      const int i=jlimit(0,1,e->getIntAttribute("slot"));
      PluginDescription d;
      if (!e->getFirstChildElement() || !d.loadFromXml(*e->getFirstChildElement())) continue;
      if (!slot[i].fx || !slot[i].desc.isDuplicateOf(d)) { if (!loadPlugin(i,d)) continue; }
      MemoryBlock m; m.fromBase64Encoding(e->getStringAttribute("data"));
      slot[i].fx->setStateInformation(m.getData(),(int)m.getSize()); slot[i].on=true;
    }
    x.deleteAllChildElementsWithTagName("PLUG");
    state.replaceState(ValueTree::fromXml(x));
    if (keepLevels) { set("mute",mu); set("input2",in); set("master",vol); set("gain",gn); set("guitar",gt); }
  }
  void getStateInformation(MemoryBlock& m) override { copyXmlToBinary(*snapshot(),m); }
  void setStateInformation(const void* d,int n) override {
    if (auto x=getXmlFromBinary(d,n)) restore(*x,false); }
  CriticalSection lock; int block=512;
private:
  void update() {
    using C = dsp::IIR::ArrayCoefficients<float>;
    auto db = [this](const char* id) { return Decibels::decibelsToGain(p(id)); };
    gate.setThreshold(p("gate")); comp.setThreshold(-10-25*p("comp"));
    chorus.setMix(p("chorus")*.5f);
    *filt[0].coefficients = C::makeLowShelf(sr,150,.7f,db("bass"));
    *filt[1].coefficients = C::makePeakFilter(sr,750,.8f,db("mid"));
    *filt[2].coefficients = C::makeHighShelf(sr,3200,.7f,db("treble"));
    const int sel=roundToInt(p("amp"));
    const Amp& m=amps[jmax(1,sel)-1];
    auto g = [](float d) { return Decibels::decibelsToGain(d); };
    *ampF[0].coefficients = C::makeHighPass(sr,m.hp);
    *ampF[1].coefficients = C::makeLowPass(sr,9000);
    *ampF[2].coefficients = C::makeLowShelf(sr,160,.7f,g(m.bass));
    *ampF[3].coefficients = C::makePeakFilter(sr,m.midHz,.8f,g(m.mid));
    *ampF[4].coefficients = C::makeHighShelf(sr,2800,.7f,g(m.treble));
    *ampF[5].coefficients = C::makePeakFilter(sr,4000,1,g(m.pres));
    *filt[3].coefficients = C::makeHighPass(sr,sel>0?m.cabLo:85);
    *filt[4].coefficients = C::makePeakFilter(sr,2500,1,1.4f);
    *filt[5].coefficients = C::makeLowPass(sr,sel>0?m.cabHi:5200);
    const float gv[6][5]={{90,3000,3,5000,3},{110,2500,5,4000,3},{60,500,4,3000,-5},{70,250,3,3500,-3},{80,180,5,4000,9},{60,120,6,4500,7}};
    const float* v=gv[jlimit(0,5,roundToInt(p("guitar"))-1)];
    *gtr[0].coefficients = C::makeHighPass(sr,v[0]);
    *gtr[1].coefficients = C::makePeakFilter(sr,v[1],.9f,g(v[2]));
    *gtr[2].coefficients = C::makeHighShelf(sr,v[3],.7f,g(v[4]));
    reverb.setParameters({p("size"),.4f,.35f,0,1,0});
  }
  double sr = 48000;
  float phase=0, lfo=0, window=3840, time=40000;
  dsp::NoiseGate<float> gate; dsp::Compressor<float> comp; dsp::Chorus<float> chorus;
  dsp::IIR::Filter<float> filt[6], ampF[6], gtr[3];
  dsp::DelayLine<float> d1, d2, shifter;
  Reverb reverb;
};

static File dataDir() {
  auto f=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("WorshipRig");
  f.createDirectory(); return f;
}
struct PluginWindow : DocumentWindow {
  PluginWindow(AudioProcessorEditor* e) : DocumentWindow(e->getAudioProcessor()->getName(),Colours::black,closeButton) {
    setUsingNativeTitleBar(true); setContentOwned(e,true); centreWithSize(getWidth(),getHeight()); setVisible(true); }
  void closeButtonPressed() override { setVisible(false); }
};
static void paintButton(TextButton& b, Colour fill, Colour text) {
  b.setColour(TextButton::buttonColourId,fill); b.setColour(TextButton::textColourOffId,text);
  b.setWantsKeyboardFocus(false); b.setMouseClickGrabsKeyboardFocus(false);
}
struct Meters : Component {
  Meters(Rig& r) : in(r.state,"gain",s[0]), out(r.state,"master",s[1]) {
    for (auto& x : s) { x.setSliderStyle(Slider::LinearHorizontal); x.setTextBoxStyle(Slider::NoTextBox,false,0,0);
      x.setWantsKeyboardFocus(false); addAndMakeVisible(x); } }
  void set(float a, float b) { lv[0]=jmax(a,lv[0]*.85f); lv[1]=jmax(b,lv[1]*.85f); repaint(); }
  Rectangle<int> row(int i) const { return {0,i*getHeight()/2,getWidth(),getHeight()/2}; }
  void paint(Graphics& g) override {
    for (int i=0;i<2;++i) { auto a=row(i).reduced(0,6);
      g.setColour(Colours::white); g.setFont(FontOptions(18.f,Font::bold)); g.drawText(i==0?"IN":"OUT",a.removeFromLeft(44),Justification::centredLeft);
      auto bar=a.removeFromLeft(a.getWidth()*6/10).reduced(0,8).toFloat();
      g.setColour(Colours::black); g.fillRoundedRectangle(bar,6);
      const float v=jlimit(0.f,1.f,(Decibels::gainToDecibels(lv[i],-60.f)+60)/60);
      g.setColour(lv[i]>.9f?Colours::red:Colour(0xff4ade80)); g.fillRoundedRectangle(bar.withWidth(bar.getWidth()*v),6); } }
  void resized() override { for (int i=0;i<2;++i) { auto a=row(i); a.removeFromLeft(44+(getWidth()-44)*6/10); s[i].setBounds(a); } }
  Slider s[2]; float lv[2]={0,0};
  AudioProcessorValueTreeState::SliderAttachment in, out;
};

struct LiveView : Component {
  LiveView(Rig& r) : rig(r), meters(r) {
    const uint32 cols[]={0xff4ade80,0xffffa25c,0xff7cc4ff,0xffff9ec4,0xffffd35c};
    for (int i=0;i<20;++i) { colour[i]=Colour(cols[i/4]); addAndMakeVisible(foot[i]); foot[i].onClick=[this,i]{ if (go) go(i); }; }
    const char* t[]={"< PREV","NEXT >","TAP TEMPO","TUNER","MUTE","STUDIO"};
    for (int i=0;i<6;++i) { ctl[i].setButtonText(t[i]); addAndMakeVisible(ctl[i]); paintButton(ctl[i],Colour(0xff3a3f4b),Colours::white); }
    for (auto& b : amp) addAndMakeVisible(b);
    ctl[0].onClick=[this]{ act(1); }; ctl[1].onClick=[this]{ act(0); }; ctl[2].onClick=[this]{ act(2); };
    ctl[3].onClick=[this]{ setTuner(!tuner); }; ctl[4].onClick=[this]{ act(3); }; ctl[5].onClick=[this]{ studio(); };
    for (int i=0;i<4;++i) amp[i].onClick=[this,i]{ act(4+i); };
    addAndMakeVisible(meters); setWantsKeyboardFocus(true); setSize(800,1100);
  }
  void setTuner(bool t) { tuner=t; ctl[3].setButtonText(t?"BACK TO LIVE":"TUNER"); resized(); repaint(); }
  bool keyPressed(const KeyPress& k) override { return keys && keys(k); }
  void resized() override {
    auto a=getLocalBounds().reduced(14);
    for (auto& b : foot) b.setVisible(!tuner);
    for (auto& b : amp) b.setVisible(!tuner);
    for (auto& b : ctl) b.setVisible(!tuner);
    meters.setVisible(!tuner); ctl[3].setVisible(true); ctl[4].setVisible(true);
    if (tuner) { auto row=a.removeFromBottom(90);
      ctl[3].setBounds(row.removeFromRight(row.getWidth()/3).reduced(6)); ctl[4].setBounds(row.reduced(6)); return; }
    const bool wide=getWidth()>getHeight();
    auto left=wide?a.removeFromLeft(a.getWidth()*38/100):a;
    const int h=left.getHeight();
    screen=left.removeFromTop(h*(wide?34:19)/100);
    meters.setBounds(left.removeFromTop(h*(wide?16:8)/100));
    auto ar=left.removeFromTop(h*(wide?12:6)/100);
    for (int i=0;i<4;++i) amp[i].setBounds(ar.removeFromLeft(ar.getWidth()/(4-i)).reduced(4));
    auto c=wide?left:left.removeFromBottom(h*17/100);
    for (int i=0;i<6;++i) ctl[i].setBounds(c.getX()+(i%3)*c.getWidth()/3, c.getY()+(i/3)*c.getHeight()/2, c.getWidth()/3-6, c.getHeight()/2-6);
    auto grid=wide?a.withTrimmedLeft(14):left;
    for (int i=0;i<20;++i) foot[i].setBounds(grid.getX()+(i%4)*grid.getWidth()/4, grid.getY()+(i/4)*grid.getHeight()/5, grid.getWidth()/4-8, grid.getHeight()/5-8);
  }
  void paint(Graphics& g) override {
    g.fillAll(Colour(0xff121317));
    if (tuner) { paintTuner(g); return; }
    g.setColour(Colour(0xff05070a)); g.fillRoundedRectangle(screen.toFloat(),16);
    g.setColour(Colour(0xff555b66)); g.drawRoundedRectangle(screen.toFloat(),16,3);
    auto t=screen.reduced(16); const int u=t.getHeight()/6;
    g.setColour(Colour(0xffffd35c)); g.setFont(FontOptions(u*.8f)); g.drawFittedText(heading,t.removeFromTop(u),Justification::centredLeft,1);
    g.setColour(Colour(0xff7cf0ff)); g.setFont(FontOptions(u*1.6f,Font::bold)); g.drawFittedText(title,t.removeFromTop(u*2),Justification::centredLeft,1);
    g.setColour(Colours::white); g.setFont(FontOptions(u*.75f));
    g.drawFittedText(ampNames()[roundToInt(rig.p("amp"))]+" - "+String(roundToInt(rig.p("bpm")))+" BPM",t.removeFromTop(u),Justification::centredLeft,1);
    g.drawFittedText(nextText,t.removeFromTop(u),Justification::centredLeft,1);
    const char* n[]={"GATE","COMP","DRIVE","AMP","MOD","DELAY","REVERB"};
    const uint32 c[]={0xffb8c0cc,0xffff9ec4,0xffffa25c,0xffff7a7a,0xff7ee0a1,0xff7cc4ff,0xffffd35c};
    auto row=t.reduced(0,2);
    for (int i=0;i<7;++i) { auto b=row.removeFromLeft(row.getWidth()/(7-i)).reduced(2,0);
      g.setColour(Colour(c[i])); g.fillRoundedRectangle(b.toFloat(),5); g.setColour(Colours::black); g.setFont(FontOptions(12.f,Font::bold)); g.drawFittedText(n[i],b,Justification::centred,1); }
  }
  void paintTuner(Graphics& g) {
    const float w=(float)getWidth(), h=(float)getHeight()-110;
    g.setColour(Colours::white); g.setFont(FontOptions(32.f,Font::bold));
    String msg="Play one string";
    if (string>=0) msg=String(std::abs(cents)<5?"In tune": cents<0?"Flat - tune up":"Sharp - tune down")+"  ("+String(roundToInt(cents))+" cents)";
    g.drawFittedText(msg,0,10,(int)w,50,Justification::centred,1);
    g.setColour(Colour(0xff2b2e36)); g.fillRoundedRectangle(w*.25f,72,w*.5f,16,8);
    g.setColour(Colours::white); g.fillRect(w*.5f-2,64.f,4.f,32.f);
    if (string>=0) { g.setColour(std::abs(cents)<5?Colour(0xff4ade80):Colour(0xffffd35c));
      g.fillEllipse(w*.5f+jlimit(-50.f,50.f,cents)*w*.005f-14,66,28,28); }
    Path p; p.startNewSubPath(w*.34f,130); p.quadraticTo(w*.5f,100,w*.66f,130); p.lineTo(w*.63f,h*.82f); p.lineTo(w*.58f,h); p.lineTo(w*.42f,h); p.lineTo(w*.37f,h*.82f); p.closeSubPath();
    g.setColour(Colour(0xff7a3f22)); g.fillPath(p); g.setColour(Colour(0xfff3ead8)); g.strokePath(p,PathStrokeType(5));
    // order: strings 6,5,4 down the left (bottom to top), 3,2,1 down the right
    const char* note[]={"E","A","D","G","B","E"};
    for (int i=0;i<6;++i) {
      const int rowi=i<3?2-i:i-3; const float y=130+(h-190)*(rowi*.33f+.08f), side=i<3?.39f:.61f;
      const bool on=i==string; const Colour col=on?Colour(0xff4ade80):Colour(0xffd9dde3);
      g.setColour(col); g.drawLine(w*side,y,w*(.43f+i*.028f),h,6.f-i*.7f); g.fillEllipse(w*side-14,y-14,28,28);
      const float d=jmin(120.f,w*.17f), bx=i<3?w*.18f-d/2:w*.82f-d/2;
      g.setColour(on?col:Colour(0xff2b2e36)); g.fillEllipse(bx,y-d/2,d,d);
      g.setColour(on?Colours::black:Colours::white); g.setFont(FontOptions(d*.45f,Font::bold));
      g.drawText(note[i],Rectangle<float>(bx,y-d*.6f,d,d),Justification::centred);
      g.setFont(FontOptions(d*.14f)); g.drawText("String "+String(6-i),Rectangle<float>(bx,y+d*.1f,d,d*.3f),Justification::centred);
    }
  }
  Rig& rig; Meters meters; TextButton foot[20], ctl[6], amp[4]; Colour colour[20];
  Rectangle<int> screen; String heading, title, nextText; bool tuner=false; int string=-1; float cents=0;
  std::function<void(int)> go, act; std::function<void()> studio; std::function<bool(const KeyPress&)> keys;
};
struct LiveWindow : DocumentWindow {
  LiveWindow(LiveView& v) : DocumentWindow("Worship Rig Live",Colours::black,allButtons) {
    setUsingNativeTitleBar(true); setContentNonOwned(&v,true); setResizable(true,false);
    auto area=Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea.reduced(40); bool second=false;
    for (auto& d : Desktop::getInstance().getDisplays().displays) if (!d.isMain) { area=d.userArea.reduced(40); second=true; }
    setBounds(area); setVisible(true); if (second) setFullScreen(true); }
  void closeButtonPressed() override { setVisible(false); }
};

class Editor : public AudioProcessorEditor, private Timer {
public:
  Editor(Rig& r) : AudioProcessorEditor(r), rig(r), meters(r), knobs(r), live(r) {
    auto map=StringArray::fromTokens(dataDir().getChildFile("midi.txt").loadFileAsString()," ","");
    for (int i=0;i<4;++i) cc[i]= i<map.size() ? map[i].getIntValue() : 80+i;
    auto q=StringArray::fromTokens(dataDir().getChildFile("amps.txt").loadFileAsString()," ","");
    const int defaults[]={1,8,11,14};
    for (int i=0;i<4;++i) quick[i]=jlimit(1,numAmps,i<q.size()?q[i].getIntValue():defaults[i]);
    // rhythm then lead for each of the 10 songs
    const int def[]={8,11,12,1,5,3,10,11,13,14,0,15,7,22,17,15,16,21,18,23};
    StringArray saved; saved.addLines(dataDir().getChildFile("setlist.txt").loadFileAsString());
    for (int i=0;i<20;++i) slots.add(saved.size()>i && saved[i].isNotEmpty() ? saved[i] : String(presets[def[i]].name));
    for (int i=0;i<10;++i) songs.add(saved.size()>20+i && saved[20+i].isNotEmpty() ? saved[20+i] : "Song "+String(i+1));
    Component* c[]={&openLive,&openTuner,&meters,&box,&name,&save,&assign,&songPick,&songName,&plug1,&show1,&plug2,&show2,&learn,&ampAssign,&knobs};
    for (auto* x : c) addAndMakeVisible(x);
    for (auto* b : {&openLive,&openTuner,&save,&plug1,&show1,&plug2,&show2,&learn}) paintButton(*b,Colour(0xff34508c),Colours::white);
    paintButton(openLive,Colour(0xff4ade80),Colours::black); paintButton(openTuner,Colour(0xffffd35c),Colours::black);
    name.setTextToShowWhenEmpty("Name for this sound",Colours::grey);
    songName.setTextToShowWhenEmpty("Type the song name",Colours::grey);
    box.setTextWhenNothingSelected("Choose a sound");
    assign.setTextWhenNothingSelected("Put this sound on a live button");
    songPick.setTextWhenNothingSelected("Pick a song to rename");
    ampAssign.setTextWhenNothingSelected("Set up live amp buttons");
    for (int i=0;i<4;++i) ampAssign.addItem("Put current amp on button "+String(i+1),i+1);
    box.onChange=[this]{ if (box.getSelectedId()>0) apply(box.getText()); };
    assign.onChange=[this]{ const int i=assign.getSelectedId()-1;
      if (i>=0 && box.getText().isNotEmpty()) { slots.set(i,box.getText()); pos=i; store(); }
      assign.setSelectedId(0,dontSendNotification); };
    songPick.onChange=[this]{ if (songPick.getSelectedId()>0) songName.setText(songs[songPick.getSelectedId()-1],false); };
    songName.onTextChange=[this]{ const int i=songPick.getSelectedId()-1;
      if (i>=0) { songs.set(i,songName.getText()); store(); } };
    ampAssign.onChange=[this]{ const int i=ampAssign.getSelectedId()-1, m=roundToInt(rig.p("amp"));
      if (i>=0 && m>0) { quick[i]=m; dataDir().getChildFile("amps.txt").replaceWithText(String(quick[0])+" "+String(quick[1])+" "+String(quick[2])+" "+String(quick[3])); store(); }
      ampAssign.setSelectedId(0,dontSendNotification); };
    save.onClick=[this]{ auto n=File::createLegalFileName(name.getText().trim()); if (n.isEmpty()) return;
      rig.snapshot()->writeTo(dataDir().getChildFile(n+".xml")); refill(); box.setText(n,dontSendNotification); };
    plug1.onClick=[this]{ choose(0); }; plug2.onClick=[this]{ choose(1); };
    show1.onClick=[this]{ show(0); }; show2.onClick=[this]{ show(1); };
    learn.onClick=[this]{ learning=0; learn.setButtonText("Press switch for Next"); };
    openLive.onClick=[this]{ openWindow(false); }; openTuner.onClick=[this]{ openWindow(true); };
    live.go=[this](int i){ go(i); }; live.act=[this](int a){ act(a); };
    live.studio=[this]{ if (auto* t=getTopLevelComponent()) t->toFront(true); };
    live.keys=[this](const KeyPress& k){ return keyPressed(k); };
    rig.closeWindows=[this]{ win[0].reset(); win[1].reset(); };
    refill(); store(); setWantsKeyboardFocus(true);
    setResizable(true,false); setResizeLimits(800,600,8000,8000); setSize(1200,760); startTimerHz(24);
  }
  ~Editor() override { rig.closeWindows=nullptr; }
  bool keyPressed(const KeyPress& k) override {
    const int c=k.getKeyCode();
    if (c==KeyPress::pageDownKey||c==KeyPress::rightKey||c==KeyPress::downKey) act(0);
    else if (c==KeyPress::pageUpKey||c==KeyPress::leftKey||c==KeyPress::upKey) act(1);
    else if (c>='1'&&c<='4') act(4+c-'1'); else if (c=='T') act(2); else if (c==KeyPress::spaceKey) act(3); else return false;
    return true;
  }
  void paint(Graphics& g) override { g.fillAll(Colour(0xff1d2433)); }
  void resized() override {
    auto a=getLocalBounds().reduced(10);
    auto left=a.removeFromLeft(a.getWidth()*42/100);
    const int h=jmin(58,left.getHeight()/11);
    auto row=[&](std::initializer_list<Component*> l) { auto r=left.removeFromTop(h); int n=(int)l.size();
      for (auto* x : l) x->setBounds(r.removeFromLeft(r.getWidth()/n--).reduced(4)); };
    row({&openLive,&openTuner}); meters.setBounds(left.removeFromTop(h*2));
    row({&box}); row({&name,&save}); row({&assign}); row({&songPick,&songName});
    row({&plug1,&show1}); row({&plug2,&show2}); row({&ampAssign,&learn});
    knobs.setBounds(a.withTrimmedLeft(10));
  }
private:
  void refill() {
    box.clear(dontSendNotification); int id=1;
    for (auto& q : presets) box.addItem(q.name,id++);
    for (auto& f : dataDir().findChildFiles(File::findFiles,false,"*.xml")) box.addItem(f.getFileNameWithoutExtension(),id++);
  }
  static String part(int i) { return i%2==0?"RHYTHM":"LEAD"; }
  void apply(const String& n) {
    for (int i=0;i<numElementsInArray(presets);++i) if (n==presets[i].name) { rig.slot[0].on=rig.slot[1].on=false; rig.load(i); return; }
    if (auto x=parseXML(dataDir().getChildFile(n+".xml"))) rig.restore(*x,true);
  }
  void go(int i) { if (!isPositiveAndBelow(i,20)) return; pos=i; apply(slots[i]); box.setText(slots[i],dontSendNotification); store(); }
  // save the set list and refresh every label
  void store() {
    dataDir().getChildFile("setlist.txt").replaceWithText(slots.joinIntoString("\n")+"\n"+songs.joinIntoString("\n"));
    for (int i=0;i<20;++i) {
      live.foot[i].setButtonText(songs[i/2]+" - "+part(i)+"\n"+slots[i]);
      paintButton(live.foot[i], i==pos?live.colour[i]:live.colour[i].darker(2.2f), i==pos?Colours::black:Colours::white);
    }
    for (int i=0;i<4;++i) live.amp[i].setButtonText(amps[quick[i]-1].name);
    const int sel=songPick.getSelectedId(), a=assign.getSelectedId();
    songPick.clear(dontSendNotification); assign.clear(dontSendNotification);
    for (int i=0;i<10;++i) songPick.addItem(songs[i].isEmpty()?"Song "+String(i+1):songs[i],i+1);
    for (int i=0;i<20;++i) assign.addItem(songs[i/2]+" - "+part(i),i+1);
    songPick.setSelectedId(sel,dontSendNotification); assign.setSelectedId(a,dontSendNotification);
    live.heading=pos<0?"READY":songs[pos/2]+" - "+part(pos);
    live.title=pos<0?"Choose a song":slots[pos];
    live.nextText=pos<19?"Next: "+songs[(pos+1)/2]+" "+part(pos+1):String("End of set");
    live.repaint();
  }
  void act(int a) {
    if (a==0) go(pos+1); else if (a==1) go(pos-1);
    else if (a>=4) rig.set("amp",(float)quick[a-4]);
    else if (a==3) rig.set("mute",rig.p("mute")>.5f?0.f:1.f);
    else { const double now=Time::getMillisecondCounterHiRes(), gap=now-last; last=now;
      if (gap>300&&gap<1500) rig.set("bpm",(float)(60000/gap)); }
    live.repaint();
  }
  void openWindow(bool tunerMode) {
    if (!liveWin) liveWin=std::make_unique<LiveWindow>(live);
    liveWin->setVisible(true); liveWin->toFront(true); live.setTuner(tunerMode); live.grabKeyboardFocus();
  }
  // YIN pitch detection on the dry input
  void tune() {
    const int dec=jmax(1,roundToInt(rig.rate()/12000.0)); const double fs=rig.rate()/dec;
    const int W=1024, maxLag=jmin(200,(int)(fs/70)), minLag=(int)(fs/400);
    float x[W+200]; float energy=0;
    int p=(rig.ringPos.load()-(W+maxLag)*dec+Rig::ringSize*2)%Rig::ringSize;
    for (int i=0;i<W+maxLag;++i) { float v=0; for (int k=0;k<dec;++k) { v+=rig.ring[p]; p=(p+1)%Rig::ringSize; } x[i]=v/dec; }
    for (int i=0;i<W;++i) energy+=x[i]*x[i];
    live.string=-1;
    if (std::sqrt(energy/W)<.003f) return;
    float d[201]={}, cm[201]={}; float sum=0; cm[0]=1;
    for (int t=1;t<=maxLag;++t) { for (int j=0;j<W;++j) { const float e=x[j]-x[j+t]; d[t]+=e*e; }
      sum+=d[t]; cm[t]=sum>0?d[t]*t/sum:1; }
    for (int t=jmax(2,minLag);t<maxLag;++t) if (cm[t]<.15f) {
      while (t+1<maxLag && cm[t+1]<cm[t]) ++t;
      const float den=cm[t-1]-2*cm[t]+cm[t+1], off=den!=0?.5f*(cm[t-1]-cm[t+1])/den:0;
      const float f=(float)(fs/(t+off));
      const float notes[]={82.41f,110.f,146.83f,196.f,246.94f,329.63f};
      float best=1.0e6f;
      for (int i=0;i<6;++i) { const float c=1200*std::log2(f/notes[i]); if (std::abs(c)<std::abs(best)) { best=c; live.string=i; } }
      live.cents=best; return;
    }
  }
  void timerCallback() override {
    if (++ticks==4 && rig.wrapperType==AudioProcessor::wrapperType_Standalone) {
      if (auto* w=findParentComponentOfClass<DocumentWindow>()) { w->setResizable(true,false); w->setFullScreen(true); }
      if (Desktop::getInstance().getDisplays().displays.size()>1) openWindow(false);
    }
    const float in=rig.inPeak.exchange(0), out=rig.outPeak.exchange(0);
    meters.set(in,out); live.meters.set(in,out);
    const bool muted=rig.p("mute")>.5f;
    live.ctl[4].setButtonText(muted?"MUTED":"MUTE");
    paintButton(live.ctl[4], muted?Colour(0xffff3b3b):Colour(0xff6b2d35), Colours::white);
    for (int i=0;i<4;++i) paintButton(live.amp[i], roundToInt(rig.p("amp"))==quick[i]?Colour(0xffffd35c):Colour(0xff2b2e36),
                                      roundToInt(rig.p("amp"))==quick[i]?Colours::black:Colours::white);
    const int e=rig.midiEvent.exchange(-1);
    if (e>=1000) go(e-1000);
    else if (e>=0 && learning>=0) {
      cc[learning]=e; const char* n[]={"Previous","Tap","Mute"};
      if (learning<3) learn.setButtonText(String("Press switch for ")+n[learning++]);
      else { learning=-1; learn.setButtonText("Learn MIDI switches");
        dataDir().getChildFile("midi.txt").replaceWithText(String(cc[0])+" "+String(cc[1])+" "+String(cc[2])+" "+String(cc[3])); }
    }
    else if (e>=84 && e<=87) act(4+e-84);
    else if (e>=0) for (int i=0;i<4;++i) if (cc[i]==e) { act(i); break; }
    if (liveWin && liveWin->isVisible()) { if (live.tuner) tune(); live.repaint(); }
  }
  void choose(int i) {
    chooser=std::make_unique<FileChooser>("Choose a VST3 plugin",File("C:\\Program Files\\Common Files\\VST3"),"*.vst3");
    chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles|FileBrowserComponent::canSelectDirectories,
      [this,i](const FileChooser& fc) {
        auto f=fc.getResult(); if (f==File() || f.getFileName().startsWith("Worship Rig")) return;
        VST3PluginFormat format; OwnedArray<PluginDescription> found; format.findAllTypesForFile(found,f.getFullPathName());
        if (found.size()>0 && rig.loadPlugin(i,*found[0])) show(i); });
  }
  void show(int i) {
    if (win[i]) { win[i]->setVisible(true); return; }
    if (rig.slot[i].fx) if (auto* e=rig.slot[i].fx->createEditorIfNeeded()) win[i]=std::make_unique<PluginWindow>(e);
  }
  Rig& rig; Meters meters; GenericAudioProcessorEditor knobs; ComboBox box, assign, songPick, ampAssign; TextEditor name, songName;
  TextButton openLive{"OPEN LIVE PAGE"}, openTuner{"TUNER"}, save{"Save sound"}, plug1{"Load plugin (before)"}, show1{"Open"},
    plug2{"Load plugin (after)"}, show2{"Open"}, learn{"Learn MIDI switches"};
  std::unique_ptr<FileChooser> chooser; std::unique_ptr<PluginWindow> win[2];
  LiveView live; std::unique_ptr<LiveWindow> liveWin;
  StringArray slots, songs; int pos=-1, learning=-1, cc[4], quick[4], ticks=0; double last=0;
};
AudioProcessorEditor* Rig::createEditor() { return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Rig(); }
