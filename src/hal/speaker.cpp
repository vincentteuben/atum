#include "speaker.h"
static_assert(sizeof(short)==2,"PCM16 requires 16-bit samples");
Speaker speaker;
void Speaker::configure(bool enabled) { enabled_=enabled; pending_=false; }
void Speaker::tone(unsigned hz)
{
    if(!enabled_ || !hz || hz>4000) return;
    const double a=6.283185307179586*hz/sample_rate(), a2=a*a;
    const double sn=a*(1-a2/6+a2*a2/120-a2*a2*a2/5040+a2*a2*a2*a2/362880);
    const double cs=1-a2/2+a2*a2/24-a2*a2*a2/720+a2*a2*a2*a2/40320;
    double s=0,c=1;
    for(unsigned i=0;i<COUNT;++i) {
        double envelope=i<220?double(i)/220:double(COUNT-1-i)/(COUNT-220);
        pcm_[i]=short(s*envelope*8500);
        double next=s*cs+c*sn; c=c*cs-s*sn; s=next;
    }
    pending_=true;
}
void Speaker::beep() { tone(392); }
unsigned Speaker::take() { if(!pending_) return 0; pending_=false; return COUNT; }
