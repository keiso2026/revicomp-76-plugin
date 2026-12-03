#include "PluginProcessor.h"
#include "PluginEditor.h"
namespace { juce::NormalisableRange<float> makeLogRange(float mn,float mx){ return juce::NormalisableRange<float>(mn,mx,[](float s,float e,float n){return s*std::pow(e/s,n);},[](float s,float e,float v){return std::log(v/s)/std::log(e/s);},[mn,mx](float,float,float v){return juce::jlimit(mn,mx,v);}); } }
ReviComp76AudioProcessor::ReviComp76AudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   apvts(*this,nullptr,"Parameters",createParameterLayout())
{
 bypassParameter=apvts.getRawParameterValue(bypassParameterID); inputParameter=apvts.getRawParameterValue(inputParameterID);
 attackParameter=apvts.getRawParameterValue(attackParameterID); releaseParameter=apvts.getRawParameterValue(releaseParameterID);
 ratioParameter=apvts.getRawParameterValue(ratioParameterID); allParameter=apvts.getRawParameterValue(allParameterID);
 mixParameter=apvts.getRawParameterValue(mixParameterID); outputParameter=apvts.getRawParameterValue(outputParameterID);
 presetParameter=apvts.getRawParameterValue(presetParameterID);
}
ReviComp76AudioProcessor::~ReviComp76AudioProcessor()=default;
juce::AudioProcessorValueTreeState::ParameterLayout ReviComp76AudioProcessor::createParameterLayout()
{
 juce::AudioProcessorValueTreeState::ParameterLayout layout;
 auto pct=juce::AudioParameterFloatAttributes().withLabel("%").withStringFromValueFunction([](float v,int){return juce::String((int)std::lround(v))+" %";});
 layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{bypassParameterID,1},"Bypass",false));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{inputParameterID,1},"Input",juce::NormalisableRange<float>(0.0f,100.0f,0.5f),40.0f,pct));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{attackParameterID,1},"Attack",makeLogRange(20.0f,800.0f),200.0f,juce::AudioParameterFloatAttributes().withLabel("us").withStringFromValueFunction([](float v,int){return juce::String((int)std::lround(v))+" us";})));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{releaseParameterID,1},"Release",makeLogRange(50.0f,1100.0f),200.0f,juce::AudioParameterFloatAttributes().withLabel("ms").withStringFromValueFunction([](float v,int){return juce::String((int)std::lround(v))+" ms";})));
 layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{ratioParameterID,1},"Ratio",juce::StringArray{"4","8","12","20"},0));
 layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{allParameterID,1},"ALL",false));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{mixParameterID,1},"Mix",juce::NormalisableRange<float>(0.0f,100.0f,0.5f),100.0f,pct));
 auto outRange=juce::NormalisableRange<float>(-24.0f,24.0f,0.1f); outRange.setSkewForCentre(0.0f);
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{outputParameterID,1},"Output",outRange,0.0f,juce::AudioParameterFloatAttributes().withLabel("dB").withStringFromValueFunction([](float v,int){return juce::String(v,1)+" dB";})));
 layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{presetParameterID,1},"Preset",juce::StringArray{"Init","Vocal Presence","Vocal Aggressive","Drum Smash","Drum Room Punch","Bass Tighten","Acoustic Guitar","Electric Guitar Crunch","Snare Crack","Parallel Pop Vocal","Limiter Wall","Gentle Levelling"},0));
 return layout;
}
void ReviComp76AudioProcessor::setParameterValue(const char* id,float v){ if(auto* p=apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); }
namespace { const char* const snapIDs[]={ReviComp76AudioProcessor::bypassParameterID,ReviComp76AudioProcessor::inputParameterID,ReviComp76AudioProcessor::attackParameterID,ReviComp76AudioProcessor::releaseParameterID,ReviComp76AudioProcessor::ratioParameterID,ReviComp76AudioProcessor::allParameterID,ReviComp76AudioProcessor::mixParameterID,ReviComp76AudioProcessor::outputParameterID}; }
rc76::ParameterSnapshot ReviComp76AudioProcessor::captureParameterSnapshot(){ rc76::ParameterSnapshot s; s.initialised=true; for(auto* id:snapIDs) if(auto* r=apvts.getRawParameterValue(id)) s.values[id]=r->load(); return s; }
void ReviComp76AudioProcessor::applyParameterSnapshot(const rc76::ParameterSnapshot& s){ if(!s.initialised) return; for(auto* id:snapIDs){ auto it=s.values.find(id); if(it!=s.values.end()) setParameterValue(id,it->second);} }
void ReviComp76AudioProcessor::setActiveABSlot(int slot){ slot=juce::jlimit(0,1,slot); if(slot==activeABSlot) return; auto cur=captureParameterSnapshot(); (activeABSlot==0?abSlotA:abSlotB)=cur; activeABSlot=slot; auto& inc=(slot==0?abSlotA:abSlotB); if(!inc.initialised) inc=cur; else applyParameterSnapshot(inc); }
void ReviComp76AudioProcessor::copyABSlotAToB(){ if(activeABSlot==0||!abSlotA.initialised) abSlotA=captureParameterSnapshot(); abSlotB=abSlotA; }
bool ReviComp76AudioProcessor::saveUserPreset(const juce::String& n){ return rc76::saveUserPreset(n,captureParameterSnapshot()); }
bool ReviComp76AudioProcessor::loadUserPreset(const juce::String& n){ rc76::ParameterSnapshot s; if(!rc76::loadUserPreset(n,s)) return false; applyParameterSnapshot(s); return true; }
void ReviComp76AudioProcessor::applyPresetIfChanged()
{
 const int p=(int)presetParameter->load(); if(lastPreset<0){lastPreset=p;return;} if(p==lastPreset) return; lastPreset=p;
 struct P{float in,atk,rel; int ratio; bool all; float mix,out;};
 static const P presets[12]={{40,200,200,0,false,100,0},{55,300,200,0,false,100,0},{70,80,150,1,false,100,0},{80,50,250,0,true,60,0},{75,30,80,3,false,100,0},{60,400,200,1,false,100,0},{30,500,250,0,false,100,0},{65,150,180,2,false,100,0},{70,100,100,3,false,100,0},{85,200,200,0,false,50,0},{90,20,50,3,false,100,0},{25,600,600,0,false,100,0}};
 const auto& pr=presets[juce::jlimit(0,11,p)];
 setParameterValue(inputParameterID,pr.in); setParameterValue(attackParameterID,pr.atk); setParameterValue(releaseParameterID,pr.rel);
 setParameterValue(ratioParameterID,(float)pr.ratio); setParameterValue(allParameterID,pr.all?1.0f:0.0f);
 setParameterValue(mixParameterID,pr.mix); setParameterValue(outputParameterID,pr.out);
}
void ReviComp76AudioProcessor::prepareToPlay(double sr,int samplesPerBlock)
{
 currentSampleRate=sr; detectorEnv=0.0f; meterGR=0.0f; currentGRdB.store(0.0f);
 oversampling.initProcessing((juce::uint32)juce::jmax(1,samplesPerBlock));
 wetBuffer.setSize(2, juce::jmax(1,samplesPerBlock));
 smoothedInputGain.reset(sr,0.005); smoothedMix.reset(sr,0.005); smoothedOutputGain.reset(sr,0.005); smoothedBypassGain.reset(sr,0.04);
 smoothedInputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(rc76::inputGainDb(inputParameter->load())));
 smoothedMix.setCurrentAndTargetValue(mixParameter->load()/100.0f);
 smoothedOutputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(outputParameter->load()));
 smoothedBypassGain.setCurrentAndTargetValue(bypassParameter->load()>0.5f?0.0f:1.0f);
 lastPreset=-1;
 setLatencySamples((int)std::ceil(oversampling.getLatencyInSamples()));
}
void ReviComp76AudioProcessor::releaseResources(){}
bool ReviComp76AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{ const auto& in=layouts.getMainInputChannelSet(); const auto& out=layouts.getMainOutputChannelSet(); return (in==juce::AudioChannelSet::mono()||in==juce::AudioChannelSet::stereo()) && out==juce::AudioChannelSet::stereo(); }
void ReviComp76AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
 juce::ScopedNoDenormals noDenormals;
 for(auto i=getTotalNumInputChannels(); i<getTotalNumOutputChannels(); ++i) buffer.clear(i,0,buffer.getNumSamples());
 applyPresetIfChanged();
 const int numIn=getTotalNumInputChannels(); const int numSamples=buffer.getNumSamples(); if(numIn<1||getTotalNumOutputChannels()<2) return;
 if(wetBuffer.getNumSamples()<numSamples) wetBuffer.setSize(2,numSamples);
 smoothedInputGain.setTargetValue(juce::Decibels::decibelsToGain(rc76::inputGainDb(inputParameter->load())));
 smoothedMix.setTargetValue(mixParameter->load()/100.0f);
 smoothedOutputGain.setTargetValue(juce::Decibels::decibelsToGain(outputParameter->load()));
 smoothedBypassGain.setTargetValue(bypassParameter->load()>0.5f?0.0f:1.0f);
 const float attackSec=attackParameter->load()*1.0e-6f; const float releaseSec=releaseParameter->load()/1000.0f;
 const float atkCoeff=std::exp(-1.0f/(attackSec*(float)currentSampleRate));
 const float relCoeff=std::exp(-1.0f/(releaseSec*(float)currentSampleRate));
 const int ratioIdx=(int)ratioParameter->load(); const bool allMode=allParameter->load()>0.5f;
 const float* inL=buffer.getReadPointer(0); const float* inR=numIn>1?buffer.getReadPointer(1):inL;
 // Pass 1: GR at base rate, fill wetBuffer with GR-applied signal.
 for(int n=0;n<numSamples;++n){
   const float ig=smoothedInputGain.getNextValue();
   const float dryL=inL[n], dryR=inR[n];
   const float detIn=std::max(std::abs(dryL),std::abs(dryR))*ig;
   const float coeff = detIn>detectorEnv? atkCoeff: relCoeff;
   detectorEnv = coeff*detectorEnv + (1.0f-coeff)*detIn;
   const float detDb = juce::Decibels::gainToDecibels(detectorEnv, -100.0f);
   float grDb = rc76::computeGainReductionDb(detDb, ratioIdx, allMode);
   if(allMode) grDb *= 1.0f + 0.15f*std::sin((float)n*0.01f); // unstable ALL wobble
   // VU-like meter ballistics: fast fall (more GR), slower return
   const float mCoeff = grDb < meterGR ? 0.05f : 0.005f;
   meterGR += mCoeff*(grDb-meterGR); if(n==numSamples-1) currentGRdB.store(meterGR);
   const float grGain=juce::Decibels::decibelsToGain(grDb);
   wetBuffer.setSample(0,n,dryL*grGain); wetBuffer.setSample(1,n,dryR*grGain);
 }
 // Mix/output/bypass smoothers are advanced per-sample in pass 2.
 // Pass 2: saturation, 2x oversampled ONLY here.
 {
   juce::dsp::AudioBlock<float> block(wetBuffer.getArrayOfWritePointers(),2,(size_t)numSamples);
   auto up=oversampling.processSamplesUp(block);
   for(size_t i=0;i<up.getNumSamples();++i) for(int ch=0;ch<2;++ch){ float* d=up.getChannelPointer((size_t)ch); d[i]=rc76::saturateSample(d[i]); }
   oversampling.processSamplesDown(block);
 }
 float* outL=buffer.getWritePointer(0); float* outR=buffer.getWritePointer(1);
 for(int n=0;n<numSamples;++n){
   const float mix=smoothedMix.getNextValue(); const float outGain=smoothedOutputGain.getNextValue(); const float wetAmt=smoothedBypassGain.getNextValue();
   const float dryL=inL[n], dryR=inR[n];
   const float procL=(dryL*(1.0f-mix)+wetBuffer.getSample(0,n)*mix)*outGain;
   const float procR=(dryR*(1.0f-mix)+wetBuffer.getSample(1,n)*mix)*outGain;
   outL[n]=dryL*(1.0f-wetAmt)+procL*wetAmt;
   outR[n]=dryR*(1.0f-wetAmt)+procR*wetAmt;
 }
}
juce::AudioProcessorEditor* ReviComp76AudioProcessor::createEditor(){ return new ReviComp76AudioProcessorEditor(*this); }
void ReviComp76AudioProcessor::getStateInformation(juce::MemoryBlock& dest){ if(auto state=apvts.copyState(); state.isValid()){ juce::ValueTree ab("ABState"); ab.setProperty("activeSlot",activeABSlot,nullptr); ab.setProperty("slotA",rc76::snapshotToJSONString(abSlotA),nullptr); ab.setProperty("slotB",rc76::snapshotToJSONString(abSlotB),nullptr); state.addChild(ab,-1,nullptr); std::unique_ptr<juce::XmlElement> xml(state.createXml()); copyXmlToBinary(*xml,dest);} }
void ReviComp76AudioProcessor::setStateInformation(const void* data,int size){ std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size)); if(xml!=nullptr&&xml->hasTagName(apvts.state.getType())){ auto tree=juce::ValueTree::fromXml(*xml); auto ab=tree.getChildWithName("ABState"); abSlotA={}; abSlotB={}; activeABSlot=0; if(ab.isValid()){ abSlotA=rc76::snapshotFromJSONString(ab.getProperty("slotA","").toString()); abSlotB=rc76::snapshotFromJSONString(ab.getProperty("slotB","").toString()); activeABSlot=juce::jlimit(0,1,(int)ab.getProperty("activeSlot",0)); } apvts.replaceState(tree); lastPreset=-1; } }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new ReviComp76AudioProcessor(); }
