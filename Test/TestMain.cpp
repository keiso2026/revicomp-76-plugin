// Headless DSP sanity tests for ReviComp 76.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/ParameterSnapshot.h"
#include "../Source/Comp76DSP.h"
#include <cmath>
#include <cstdio>
#include <vector>
namespace {
constexpr double SR = 48000.0;
void setParam (ReviComp76AudioProcessor& p, const char* id, float v) { if (auto* pr = p.getValueTreeState().getParameter (id)) pr->setValueNotifyingHost (pr->convertTo0to1 (v)); }
float getParam (ReviComp76AudioProcessor& p, const char* id) { return p.getValueTreeState().getRawParameterValue (id)->load(); }
struct Run { double peak=0, rms=0; bool finite=true; float finalGR=0; };
Run renderSine (ReviComp76AudioProcessor& proc, double seconds, double freq, double amp, int burstAfterSamples=-1)
{
    const int bs=512; int blocks=(int)(seconds*SR/bs); juce::AudioBuffer<float> buf(2,bs); juce::MidiBuffer m; Run r; double sum=0; long long tot=0; int sampleIdx=0;
    for(int b=0;b<blocks;++b){ buf.clear(); for(int n=0;n<bs;++n){ double a=amp; if(burstAfterSamples>=0 && sampleIdx<burstAfterSamples) a=0.0; float s=(float)(a*std::sin(2*3.141592653589793*freq*sampleIdx/SR)); buf.setSample(0,n,s); buf.setSample(1,n,s); ++sampleIdx; } proc.processBlock(buf,m); for(int n=0;n<bs;++n){ float l=buf.getSample(0,n); if(!std::isfinite(l)) r.finite=false; r.peak=std::max(r.peak,(double)std::abs(l)); sum+=(double)l*l; ++tot; } }
    r.rms=std::sqrt(sum/(double)std::max<long long>(1,tot)); r.finalGR=proc.getCurrentGRdB(); return r;
}
ReviComp76AudioProcessor* makeProc (float input, float atk, float rel, int ratio, bool all)
{
    auto* p=new ReviComp76AudioProcessor(); p->prepareToPlay(SR,512);
    setParam(*p, ReviComp76AudioProcessor::inputParameterID, input);
    setParam(*p, ReviComp76AudioProcessor::attackParameterID, atk);
    setParam(*p, ReviComp76AudioProcessor::releaseParameterID, rel);
    setParam(*p, ReviComp76AudioProcessor::ratioParameterID, (float)ratio);
    setParam(*p, ReviComp76AudioProcessor::allParameterID, all?1.0f:0.0f);
    return p;
}
double goertzel (const std::vector<float>& x, double freq)
{
    double w=2*3.141592653589793*freq/SR, cw=std::cos(w), coeff=2*cw, s0=0,s1=0,s2=0;
    for(float v: x){ s0=v+coeff*s1-s2; s2=s1; s1=s0; }
    double power=s1*s1+s2*s2-coeff*s1*s2; return std::sqrt(std::max(0.0,power))/(double)x.size()*2.0;
}
}
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit; int failures=0;
    auto check=[&failures](bool ok,const char* what){ std::printf("%s: %s\n", ok?"PASS":"FAIL", what); if(!ok) ++failures; };
    // GR increases with Input
    { auto* p1=makeProc(20,200,200,0,false); auto r1=renderSine(*p1,1.0,440,0.5); delete p1;
      auto* p2=makeProc(80,200,200,0,false); auto r2=renderSine(*p2,1.0,440,0.5); delete p2;
      std::printf("GR input20=%.2f dB input80=%.2f dB\n", r1.finalGR, r2.finalGR);
      check(r1.finite&&r2.finite,"renders finite (no NaN/inf)");
      check(r2.finalGR < r1.finalGR-2.0f,"GR increases with Input (>2 dB more)"); }
    // Attack changes transient GR: measure GR shortly after burst onset
    auto measureAttack=[&](float atk){ auto* p=makeProc(80,atk,200,3,false); // warm up silence blocks then burst: renderSine with burst after 4800 samples, total 0.12s, final GR approx transient GR
        auto r=renderSine(*p,0.115,440,0.9,4800); float gr=r.finalGR; delete p; return gr; };
    { float fast=measureAttack(20.0f), slow=measureAttack(800.0f); std::printf("Transient GR fast(20us)=%.2f slow(800us)=%.2f\n",fast,slow); check(fast < slow-0.5f,"Attack time measurably changes transient GR (fast grabs more)"); }
    // ALL more aggressive than Ratio 20
    { auto* p1=makeProc(80,100,200,3,false); auto r1=renderSine(*p1,1.0,440,0.5); delete p1;
      auto* p2=makeProc(80,100,200,3,true); auto r2=renderSine(*p2,1.0,440,0.5); delete p2;
      std::printf("GR ratio20=%.2f ALL=%.2f\n",r1.finalGR,r2.finalGR); check(r2.finalGR < r1.finalGR-1.0f,"ALL mode more aggressive than Ratio 20 (>1 dB more GR)"); }
    // Bypass dry-only
    { auto* p=makeProc(80,100,200,3,false); setParam(*p,ReviComp76AudioProcessor::bypassParameterID,1.0f); auto r=renderSine(*p,1.0,440,0.5); std::printf("Bypass rms=%.4f (dry sine rms=%.4f) GRmeter=%.2f\n",r.rms,0.5/std::sqrt(2.0),r.finalGR); check(r.finite && std::abs(r.rms-0.5/std::sqrt(2.0))<0.02,"bypass is dry-only (output RMS = dry RMS)"); delete p; }
    // Saturation aliasing: 15 kHz sine, 3rd harmonic 45k folds to 3k at base rate
    { const int N=48000; std::vector<float> base(N), over(N);
      juce::dsp::Oversampling<float> os(2,1,juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,true); os.initProcessing(512);
      juce::AudioBuffer<float> buf(2,512); juce::MidiBuffer m;
      for(int i=0;i<N;++i){ float s=(float)(0.9*std::sin(2*3.141592653589793*15000.0*i/SR)); base[i]=rc76::saturateSample(s); }
      // oversampled path in blocks, with latency compensation by discarding initial latency samples approx: collect N+latency
      std::vector<float> collected; int lat=(int)std::ceil(os.getLatencyInSamples());
      for(int b=0;b<(N/512)+4;++b){ buf.clear(); for(int n=0;n<512;++n){ int idx=b*512+n; float s= idx<N ? (float)(0.9*std::sin(2*3.141592653589793*15000.0*idx/SR)) : 0.0f; buf.setSample(0,n,s); buf.setSample(1,n,s);} juce::dsp::AudioBlock<float> blk(buf); auto up=os.processSamplesUp(blk); for(size_t i2=0;i2<up.getNumSamples();++i2){ float* d=up.getChannelPointer(0); d[i2]=rc76::saturateSample(d[i2]); float* d2=up.getChannelPointer(1); d2[i2]=rc76::saturateSample(d2[i2]); } os.processSamplesDown(blk); for(int n=0;n<512;++n) collected.push_back(buf.getSample(0,n)); }
      for(int i=0;i<N;++i) over[i]=collected[(size_t)std::min((int)collected.size()-1,i+lat)];
      double aBase=goertzel(base,3000.0), aOver=goertzel(over,3000.0);
      std::printf("Aliasing 3kHz component: base=%.5f oversampled=%.5f\n",aBase,aOver);
      check(aOver < 0.7*aBase,"saturation aliasing reduced by 2x oversampling (3 kHz alias < 0.7 x base)"); }
    // Factory preset application: Drum Smash
    { ReviComp76AudioProcessor p; p.prepareToPlay(SR,512); juce::AudioBuffer<float> buf(2,512); juce::MidiBuffer mm; buf.clear(); p.processBlock(buf,mm);
      setParam(p,ReviComp76AudioProcessor::presetParameterID,3.0f); buf.clear(); p.processBlock(buf,mm);
      check(getParam(p,ReviComp76AudioProcessor::allParameterID)>0.5f && std::abs(getParam(p,ReviComp76AudioProcessor::mixParameterID)-60.0f)<0.1f,"Drum Smash preset applies ALL on + Mix 60%"); }
    // Snapshot / user preset / A-B (adapted from ReviVerb 480 checks)
    { rc76::ParameterSnapshot s; s.initialised=true; s.values["input"]=55.0f; s.values["attack"]=123.0f; auto rt=rc76::snapshotFromJSONString(rc76::snapshotToJSONString(s)); check(rt==s,"snapshot JSON round-trip preserves all values"); check(!rc76::snapshotFromJSONString("").initialised,"empty JSON yields uninitialised snapshot"); }
    { const juce::String tn="__TestRoundTrip__"; rc76::ParameterSnapshot s; s.initialised=true; s.values["input"]=42.0f;
      check(rc76::saveUserPreset(tn,s),"user preset file saves"); check(rc76::userPresetExists(tn),"user preset exists after save");
      rc76::ParameterSnapshot ld; bool ok=rc76::loadUserPreset(tn,ld); check(ok&&ld==s,"user preset file round-trip preserves values");
      check(rc76::listUserPresetNames().contains(tn),"user preset appears in name list");
      check(rc76::deleteUserPreset(tn)&&!rc76::userPresetExists(tn),"user preset deletes");
      check(rc76::sanitiseUserPresetName("a/b:c")=="a-b-c","preset name sanitiser strips path characters"); }
    { ReviComp76AudioProcessor p; setParam(p,ReviComp76AudioProcessor::inputParameterID,70.0f); p.setActiveABSlot(1);
      check(p.getActiveABSlot()==1,"A/B: active slot switches to B"); check(std::abs(getParam(p,ReviComp76AudioProcessor::inputParameterID)-70.0f)<0.1f,"A/B: first switch to B keeps current settings");
      setParam(p,ReviComp76AudioProcessor::inputParameterID,25.0f); p.setActiveABSlot(0);
      check(std::abs(getParam(p,ReviComp76AudioProcessor::inputParameterID)-70.0f)<0.1f,"A/B: switching back restores A");
      p.setActiveABSlot(1); check(std::abs(getParam(p,ReviComp76AudioProcessor::inputParameterID)-25.0f)<0.1f,"A/B: B edits auto-kept");
      juce::MemoryBlock st; p.getStateInformation(st); ReviComp76AudioProcessor p2; p2.setStateInformation(st.getData(),(int)st.getSize());
      check(p2.getActiveABSlot()==1 && p2.getABSlot(0).initialised && std::abs(p2.getABSlot(0).values.at("input")-70.0f)<0.1f,"A/B: slots survive state save/load"); }
    { ReviComp76AudioProcessor p; setParam(p,ReviComp76AudioProcessor::inputParameterID,66.0f); p.copyABSlotAToB();
      check(p.getActiveABSlot()==0 && p.getABSlot(1).initialised && std::abs(p.getABSlot(1).values.at("input")-66.0f)<0.1f,"A->B copy: uninitialised A seeds from live and copies to B");
      setParam(p,ReviComp76AudioProcessor::inputParameterID,10.0f); check(std::abs(p.getABSlot(1).values.at("input")-66.0f)<0.1f,"A->B copy: later edits do not alter stored B");
      p.setActiveABSlot(1); check(std::abs(getParam(p,ReviComp76AudioProcessor::inputParameterID)-66.0f)<0.1f,"A->B copy: switching to B applies copied values"); }
    std::printf(failures==0?"ALL TESTS PASSED\n":"%d TEST(S) FAILED\n",failures); return failures==0?0:1;
}
