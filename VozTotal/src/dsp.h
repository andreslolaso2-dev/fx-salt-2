#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <complex>

enum P { TUNE_ON,KEY,SCALE,SPEED, DS_ON,DS_AMT, EQ1_ON,LOWCUT,MUD,PRES, COMP_ON,THRESH,RATIO,MAKEUP,
         SAT_ON,DRIVE, BRI_ON,BRIGHT, EQ2_ON,BODY,MID,AIR, ST_ON,WIDTH, OUT, SOOTHE_ON,SOOTHE_AMT,TUNE_AMT,
         FBODY,FMUD,FMID,FPRES,FBRI,FAIR,QMUD,QMID,QPRES, CMODE,SMODE, HUMAN,FLEX, RV_ON,RV_MIX,RV_SIZE, DL_ON,DL_MIX,DL_TIME,DL_FB, MF_ON,MF_MODE,MF_MIX, AX_ON,AX_AMT, FL_ON,FL_MODE,FL_MIX, HM_ON,HM_MODE,HM_MIX, PRE_ON,PRE_TYPE,PRE_DRIVE,
         VIB,LOWLAT,HICUT,VMODE,AX_FREQ,DS_FREQ,LST_PRE,LST_AIR,LST_DS,GATE,LIM,TCOLOR,RV_TYPE,RV_TONE,RV_DUCK,DL_TYPE,DL_SYNC,DL_FILT,DL_DUCK,DL_PP,FL_WIDTH,FL_VEL,MF_DEPTH,MF_WIDTH,
         NOTE0, NUM=NOTE0+12 };

struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    float run(float x){ double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return (float)y; }
    void set(double B0,double B1,double B2,double A0,double A1,double A2){b0=B0/A0;b1=B1/A0;b2=B2/A0;a1=A1/A0;a2=A2/A0;}
    float mag(double f,double sr) const { double w=6.283185307*f/sr,c1=cos(w),c2=cos(2*w),s1=sin(w),s2=sin(2*w);
        return (float)(10*log10((pow(b0+b1*c1+b2*c2,2)+pow(b1*s1+b2*s2,2))/(pow(1+a1*c1+a2*c2,2)+pow(a1*s1+a2*s2,2))+1e-12)); }
    // type: 0 highpass, 1 peak, 2 highshelf, 3 lowshelf, 4 lowpass
    void design(int type,double sr,double f,double db,double q=0.8){
        double w=6.283185307*std::min(f,sr*0.45)/sr,c=cos(w),al=sin(w)/(2*q),A=pow(10,db/40),s=2*sqrt(A)*al;
        if(type==0) set((1+c)/2,-(1+c),(1+c)/2,1+al,-2*c,1-al);
        else if(type==1) set(1+al*A,-2*c,1-al*A,1+al/A,-2*c,1-al/A);
        else if(type==4) set((1-c)/2,1-c,(1-c)/2,1+al,-2*c,1-al);
        else { double k=type==2?1:-1;
            set(A*((A+1)+k*(A-1)*c+s),-2*k*A*((A-1)+k*(A+1)*c),A*((A+1)+k*(A-1)*c-s),
                (A+1)-k*(A-1)*c+s,2*k*((A-1)-k*(A+1)*c),(A+1)-k*(A-1)*c-s); }
    }
};

struct Smoother { // suavizador dinamico de resonancias
    static const int B=24; Biquad bp[B]; float env[B]={},g[B]={},red[B]={}; int c=0;
    void prepare(double sr){ for(int i=0;i<B;i++){ double f=200*pow(60.0,i/23.0),w=6.283185307*std::min(f,sr*0.45)/sr,al=sin(w)/12;
        bp[i]=Biquad(); bp[i].set(al,0,-al,1+al,-2*cos(w),1-al); env[i]=g[i]=red[i]=0; } }
    float run(float x,float amt){ for(int i=0;i<B;i++){ float y=bp[i].run(x); env[i]+=(fabsf(y)-env[i])*0.005f; x-=y*g[i]; }
        if(++c>=32){ c=0; for(int i=0;i<B;i++){ float s=0; int n=0; for(int j=std::max(0,i-3);j<=std::min(B-1,i+3);j++) if(j!=i){s+=env[j];n++;}
            float r=env[i]/(s/n+1e-6f), want=(r>1.3f&&env[i]>0.002f)?amt*std::min(0.85f,(1-1.3f/r)*1.6f):0;
            g[i]+=(want-g[i])*0.2f; red[i]=g[i]; } }
        return x; }
};

struct Line { std::vector<float> b; int w=0; float lp=0;
    void size(int n){ b.assign((size_t)n+2,0); w=0; lp=0; }
    float read(float d) const { int n=(int)b.size(); float r=w-d; while(r<0) r+=n; int i=(int)r; float f=r-i; return b[i%n]*(1-f)+b[(i+1)%n]*f; }
    void push(float x){ b[(size_t)w]=x; w=(w+1)%(int)b.size(); } };

struct Space { // reverb (4 tipos), delay (3 tipos, sync, ping-pong) y multi fx, con ducking
    Line cb[2][4],ap[2][2],dl[2],md; double sr=48000; float lfo=0,hp=0,t=12000,wow=0,rvS=1,rvTone=0.6f,denv=0,dlTarget=250; float L0[2][4]={};
    void prepare(double s){ sr=s; static const int c[4]={1557,1617,1491,1422},a[2]={556,441};
        for(int k=0;k<2;k++){ for(int i=0;i<4;i++){ L0[k][i]=(c[i]+k*23)*(float)s/44100.f; cb[k][i].size((int)(L0[k][i]*1.7f)+4); }
            for(int i=0;i<2;i++) ap[k][i].size((int)((a[i]+k*23)*s/44100)); dl[k].size((int)s); }
        md.size((int)(s*0.06)); lfo=hp=wow=denv=0; t=(float)s*0.25f; rvS=1; rvTone=0.6f; }
    void run(const float* p,float& l,float& r){
        float x=0.5f*(l+r), ms=(float)sr*0.001f;
        md.push(x);
        float ax_=fabsf(x); denv+=(ax_-denv)*(ax_>denv?0.02f:0.0004f); float duck=std::min(1.f,denv*10.f); // nivel de la voz seca
        // multi fx
        if(p[MF_ON]>0.5f && p[MF_MIX]>0){ int m=(int)p[MF_MODE]; lfo+=(m==0?0.25f:m==1?0.9f:1.6f)/(float)sr; lfo-=floorf(lfo); float s=sinf(6.2831853f*lfo), mix=p[MF_MIX], dp=0.4f+1.2f*p[MF_DEPTH];
            if(m==2){ float a=std::min(0.95f,mix*0.8f*dp); l*=1+s*a; r*=1-s*a; }
            else { float dep=(m==0?0.6f:3.0f)*s*dp, spread=3+p[MF_WIDTH]*12; l+=md.read((20-spread*0.5f+dep)*ms)*mix*0.7f; r+=md.read((20+spread*0.5f-dep)*ms)*mix*0.7f; } }
        hp+=(x-hp)*0.03f; float send=x-hp; // sin graves en los efectos
        // delay
        int ty=std::max(0,std::min(2,(int)p[DL_TYPE]));
        if(ty==0){ wow+=0.8f/(float)sr; wow-=floorf(wow); }
        float mod=ty==0?1+0.0012f*sinf(6.2831853f*wow)+0.0006f*sinf(6.2831853f*wow*6.5f):1;
        t+=(dlTarget*ms-t)*0.0005f;
        float te=std::min(t*mod,(float)dl[0].b.size()-4.f);
        float a=dl[0].read(te), b=dl[1].read(te), fb=p[DL_FB];
        float fk=0.05f+p[DL_FILT]*0.7f; if(ty==0) fk*=0.85f; else if(ty==2) fk*=0.6f;
        float fa=a, fbk=b; if(ty==2){ fa=tanhf(a*1.6f)/1.6f; fbk=tanhf(b*1.6f)/1.6f; }
        if(p[DL_PP]>0.5f){ dl[0].lp+=(send+fbk*fb-dl[0].lp)*fk; dl[1].lp+=(fa*fb-dl[1].lp)*fk; }
        else { dl[0].lp+=(send+fa*fb-dl[0].lp)*fk; dl[1].lp+=(send+fbk*fb-dl[1].lp)*fk; }
        dl[0].push(dl[0].lp); dl[1].push(dl[1].lp);
        float dg=1-duck*p[DL_DUCK]*0.9f;
        if(p[DL_ON]>0.5f){ l+=a*p[DL_MIX]*dg; r+=b*p[DL_MIX]*dg; }
        // reverb: room / plate / hall / cathedral
        static const float sc[4]={0.45f,0.75f,1.0f,1.6f}, gt[4]={-0.07f,-0.02f,0.f,0.015f}, dm[4]={0.55f,0.85f,0.6f,0.45f};
        int rt=std::max(0,std::min(3,(int)p[RV_TYPE]));
        rvS+=(sc[rt]-rvS)*0.0004f; rvTone+=(std::min(0.95f,std::max(0.12f,dm[rt]+p[RV_TONE]*0.3f))-rvTone)*0.002f;
        float g=std::min(0.985f,0.7f+p[RV_SIZE]*0.26f+gt[rt]), rg=1-duck*p[RV_DUCK]*0.9f;
        for(int k=0;k<2;k++){ float y=0;
            for(int i=0;i<4;i++){ auto& c=cb[k][i]; float o=c.read(L0[k][i]*rvS); c.lp+=(o-c.lp)*rvTone; c.push(send*0.12f+c.lp*g); y+=o; }
            for(auto& q:ap[k]){ float o=q.read((float)q.b.size()-2); q.push(y+o*0.5f); y=o-y; }
            if(p[RV_ON]>0.5f) (k?r:l)+=y*p[RV_MIX]*rg; }
        for(float* c:{&l,&r}){ float m=fabsf(*c); if(m>0.8f) *c=copysignf(0.8f+0.19f*tanhf((m-0.8f)/0.19f),*c); } }
};

// TD-PSOLA: cambia el tono copiando periodos enteros (mantiene los formantes)
struct Psola { float in[16384]={},out[16384]={},wt[16384]={}; long long n=0; double syn=0,mark=0;
    float dry(int lat) const { long long o=n-lat; return o>=0?in[o&16383]:0.f; } // entrada retrasada igual que la salida (llamar antes de run)
    float run(float x,double T,double r,int lat){ in[n&16383]=x; long long o=n-lat;
        while(syn<o+T){ while(mark<syn-T*0.5) mark+=T; while(mark>syn+T*0.5) mark-=T;
            for(long long i=std::max(o,(long long)ceil(syn-T)); i<=syn+T; i++){ double q=i+mark-syn; long long a=(long long)floor(q); float f=(float)(q-a);
                float h=(float)(0.5+0.5*cos(3.14159265*(i-syn)/T)); out[i&16383]+=h*(in[a&16383]*(1-f)+in[(a+1)&16383]*f); wt[i&16383]+=h; }
            syn+=T/r; }
        float y=0; if(o>=0){ int j=(int)(o&16383); y=out[j]/std::max(wt[j],0.5f); out[j]=wt[j]=0; } n++; return y; } };

// analisis de la voz para el asistente: energia por bandas y dinamica
struct Analysis { float band[7]={},loud=-60,dyn=0; };
inline Analysis analyze(const std::vector<float>& x,double sr){
    const int N=4096; Analysis r; std::vector<std::complex<float>> a(N); std::vector<double> P(N/2,0); std::vector<float> db;
    for(size_t s=0;s+N<=x.size();s+=N/2){ double e=0;
        for(int i=0;i<N;i++){ e+=x[s+i]*x[s+i]; a[i]=x[s+i]*(float)(0.5-0.5*cos(6.283185307*i/N)); }
        float level=(float)(10*log10(e/N+1e-12)); if(level<-55) continue; db.push_back(level);
        for(int i=1,j=0;i<N;i++){ int bit=N>>1; for(;j&bit;bit>>=1) j^=bit; j^=bit; if(i<j) std::swap(a[i],a[j]); }
        for(int len=2;len<=N;len<<=1){ std::complex<float> wl=std::polar(1.f,-6.2831853f/len);
            for(int i=0;i<N;i+=len){ std::complex<float> w=1; for(int j=0;j<len/2;j++){ auto u=a[i+j], v=a[i+j+len/2]*w; a[i+j]=u+v; a[i+j+len/2]=u-v; w*=wl; } } }
        for(int i=0;i<N/2;i++) P[i]+=std::norm(a[i]); }
    if(db.empty()) return r;
    static const double ed[8]={160,320,640,1250,2500,5000,10000,16000}; float v[7];
    for(int b=0;b<7;b++){ double s=1e-12; for(int i=0;i<N/2;i++){ double f=i*sr/N; if(f>=ed[b]&&f<ed[b+1]) s+=P[i]; } v[b]=(float)(10*log10(s)); }
    for(int b=0;b<7;b++) r.band[b]=v[b]-v[2];
    std::sort(db.begin(),db.end()); r.loud=db[db.size()*3/4]; r.dyn=db[db.size()*95/100]-db[db.size()/10]; return r; }

struct Chain {
    float fTrack=0,candF=0,vw=0,Ts=200; int candN=0,hang=0,detCnt=0;
    Biquad pls,phs,pmd,tcol,hcut; float gateEnv=0,gateG=1,limG=1,gthr=0,vibPh=0,vibD=0,fwPh=0,fside=0; int gHold=0; double bpm=120;
    Psola voice,h1,h2; double T=200; int lat=1584,cur=-999; float r1[3]={},hg=0,m1=1,m2=1; float hist[12]={};
    Biquad axh,flh,fll; float crush=0; int cn=0;
    Space space; Biquad lp1,lp2,hi1,hi2,ax; float full=0,W=1440;
    Smoother sm; float level=0;
    double sr=48000; float p[NUM]={};
    Biquad hp,mud,pres,sib,bri,body,mid,air;
    std::vector<float> in,dl,wide; int w=0,ww=0,count=0;
    float f0=0,ratio=1,phase=0,env=0,senv=0;
    float slow=0,gr=0,dess=0,dcx=0,dcy=0,held=0; int lastNote=-999; // nuevo: opto, medidores, humanizar

    void prepare(double s){ sr=s; lat=(int)(s*0.033); voice=h1=h2=Psola(); T=s/200; cur=-999; hg=0; axh=flh=fll=pls=phs=Biquad(); in.assign(2048,0); dl.assign((size_t)(sr*0.1),0); wide.assign((size_t)(sr*0.03),0);
        for(auto* b:{&hp,&mud,&pres,&sib,&bri,&body,&mid,&air}) *b=Biquad(); w=ww=count=0; f0=env=senv=phase=0; ratio=1; slow=gr=dess=dcx=dcy=held=0; lastNote=-999; sm.prepare(s); space.prepare(s); lp1=lp2=hi1=hi2=ax=Biquad(); full=0; W=(float)sr*0.03f; fTrack=candF=vw=0; Ts=(float)(s/200); candN=hang=detCnt=0; pmd=tcol=hcut=Biquad(); gateEnv=0; gateG=1; limG=1; vibPh=vibD=fwPh=fside=0; gHold=0; }

    void update(){
        bool dubs=p[VMODE]>0.5f;
        lat=(int)(sr*(p[LOWLAT]>0.5f?0.020:0.033));
        hp.design(0,sr,p[LOWCUT],0); mud.design(1,sr,p[FMUD],p[MUD],p[QMUD]); pres.design(1,sr,p[FPRES],p[PRES]-(dubs?1.5f:0.f),p[QPRES]);
        hcut.design(4,sr,p[HICUT],0,0.707);
        { static const double df[4]={3000,4500,6000,8000}; double fx=df[std::max(0,std::min(3,(int)p[DS_FREQ]))];
          double w=6.283185307*fx/sr,c=cos(w),al=sin(w)/1.41421356; for(auto* f:{&lp1,&lp2}) f->set((1-c)/2,1-c,(1-c)/2,1+al,-2*c,1-al);
          for(auto* f:{&hi1,&hi2}) f->set((1+c)/2,-(1+c),(1+c)/2,1+al,-2*c,1-al); }
        { // preamp: T610, B73, A512, AV250, G76, S737 -> graves dB, agudos dB, medios dB, medios Hz
          static const float tb[6][4]={{1.5f,-1.f,0.f,2000.f},{2.5f,0.5f,1.f,1500.f},{0.5f,1.5f,2.f,2500.f},{0.f,0.f,0.f,2000.f},{0.f,2.f,1.5f,1000.f},{0.f,3.f,0.f,2000.f}};
          int m=std::max(0,std::min(5,(int)p[PRE_TYPE])); pls.design(3,sr,200,tb[m][0]); phs.design(2,sr,7000,tb[m][1]); pmd.design(1,sr,tb[m][3],tb[m][2],0.9); }
        { static const double af[5]={2500,5000,10000,14000,17000}; ax.design(2,sr,af[std::max(0,std::min(4,(int)p[AX_FREQ]))],p[AX_AMT]*12,0.5); } axh.design(0,sr,6000,0);
        tcol.design(2,sr,3500,(p[TCOLOR]-0.5f)*12);
        gthr=powf(10.f,p[GATE]/20.f);
        { int m=(int)p[FL_MODE]; flh.design(0,sr,m==0?450:m==1?220:m==3?300:120,0);
          double w=6.283185307*(m==0?3200:m==1?5500:m==3?7000:9000)/sr,c=cos(w),al=sin(w)/1.6; fll.set((1-c)/2,1-c,(1-c)/2,1+al,-2*c,1-al); } bri.design(2,sr,p[FBRI],p[BRIGHT]); body.design(3,sr,p[FBODY],p[BODY]);
        mid.design(1,sr,p[FMID],p[MID],p[QMID]); air.design(2,sr,p[FAIR],p[AIR]);
        { static const float bt[9]={0.f,2.f,1.f,1.5f,0.5f,0.75f,0.25f,0.6667f,0.3333f}; int m=std::max(0,std::min(8,(int)p[DL_SYNC]));
          float ms=m==0?p[DL_TIME]:(float)(60000.0/std::max(30.0,std::min(300.0,bpm))*bt[m]); space.dlTarget=std::max(20.f,std::min(ms,950.f)); } }

    void detect(){ // YIN
        const int N=1024; int lo=(int)(sr/800), hi=std::min((int)(sr/80),2047-N); double sum=0; f0=0; float prev=1; bool dip=false; float cm[2048]; cm[0]=1;
        static thread_local std::vector<float> x; x.resize(2048);
        for(int i=0;i<2048;i++) x[i]=in[(count+i)&2047];
        double pw=0; for(int i=1024;i<2048;i++) pw+=x[i]*x[i];
        if(pw/1024<1.6e-5){ r1[0]=r1[1]=r1[2]=0; return; }
        for(int t=1;t<=hi;t++){ double d=0; for(int i=0;i<N;i++){ float e=x[2047-i]-x[2047-i-t]; d+=e*e; }
            sum+=d; float n=sum>1e-9?(float)(d*t/sum):1;
            if(dip && n>prev){ float d0=cm[t-2],d1=cm[t-1],d2=n, den=d0-2*d1+d2, off=fabsf(den)>1e-9f?0.5f*(d0-d2)/den:0;
                r1[0]=r1[1]; r1[1]=r1[2]; r1[2]=(float)(sr/(t-1+off));
                float a=r1[0],b=r1[1],c=r1[2]; f0=(a>0&&b>0)?std::max(std::min(a,b),std::min(std::max(a,b),c)):c;
                hist[((int)lroundf(69+12*log2f(f0/440))%12+12)%12]+=1; return; }
            cm[t]=n; dip = t>lo && n<0.15f; prev=n; }
    }

    // seguimiento del tono: un salto grande solo se acepta si se confirma 3 veces seguidas (evita errores de octava),
    // y si la deteccion se pierde un instante se mantiene la nota (la voz no se corta ni se destiempla)
    void track(){
        float raw=f0;
        if(raw>0){
            if(fTrack>0 && fabsf(12*log2f(raw/fTrack))>3.5f){
                if(candN>0 && fabsf(12*log2f(raw/candF))<1.f) candN++; else { candF=raw; candN=1; }
                if(candN>=3){ fTrack=raw; candN=0; } else raw=fTrack;
            } else { candN=0; fTrack=raw; }
            f0=raw; hang=(int)(sr*0.04);
        } else if(hang>0 && fTrack>0) f0=fTrack;
        else { fTrack=0; candN=0; }
    }

    // nota permitida: la escala, salvo lo que cambies a mano en el teclado (0 auto, 1 si, 2 no)
    static bool allowed(const float* p,int pc){ static const int sc[3]={0xFFF,0xAB5,0x5AD};
        int o=(int)p[NOTE0+pc]; if(o) return o==1;
        return sc[(int)p[SCALE]]>>((pc-(int)p[KEY]+12)%12)&1; }

    float target(float f){
        float note=69+12*log2f(f/440); int best=-999; float bd=99;
        for(int n=(int)note-6;n<=(int)note+7;n++)
            if(allowed(p,(n%12+12)%12) && fabsf(n-note)<bd){bd=fabsf(n-note);best=n;}
        if(best==-999) return f;
        if(cur>0 && allowed(p,cur%12) && fabsf(cur-note)<bd+0.2f) best=cur; else cur=best;
        return 440*powf(2,(best-69)/12.f); }

    int step(int n,int k) const { if((int)p[SCALE]==0) return n+(k==2?4:k==-2?-3:7);
        for(int left=k<0?-k:k, g=0; left>0 && g<30; g++){ n+=k<0?-1:1; if(allowed(p,(n%12+12)%12)) left--; } return n; }

    float tune(float x){
        in[count&2047]=x; count=(count+1)&0xFFFFFF;
        if(--detCnt<=0){ detCnt=std::max(64,(int)(sr*0.004)); detect(); track(); }
        if(hang>0) hang--;
        float goal=1, slower=1; int note=0;
        if(f0>0){ float Tn=(float)(sr/f0); Ts=(fabsf(Tn-Ts)>0.3f*Ts)?Tn:Ts+(Tn-Ts)*0.02f; T=Ts;
            float t=target(f0), amt=p[TUNE_AMT]; note=(int)lroundf(69+12*log2f(t/440));
            if(p[FLEX]>0){ float dist=fabsf(12*log2f(f0/t)), lim=1.2f-p[FLEX]*1.05f; if(dist>lim) amt*=std::max(0.f,1-(dist-lim)*4); }
            goal=powf(t/f0,amt);
            if(p[HUMAN]>0){ held=note==lastNote?held+1:0; lastNote=note; if(held>(float)sr*0.2f) slower=1+p[HUMAN]*8; } }
        float k=1-expf(-1.f/(float)(sr*(0.0015+p[SPEED]*0.001)*slower));
        ratio+=(goal-ratio)*k;
        float vm=1; vibD+=(((f0>0&&p[VIB]>0)?1.f:0.f)-vibD)*0.0004f;
        if(vibD>0.001f){ vibPh+=6.2831853f*5.4f/(float)sr; if(vibPh>6.2831853f) vibPh-=6.2831853f; vm=powf(2.f,p[VIB]*vibD*0.35f*sinf(vibPh)/12.f); }
        float dry=voice.dry(lat);
        float y=voice.run(x,T,ratio*vm,lat);
        // consonantes y respiraciones (sin tono) pasan sin tocar; solo la parte con tono se corrige
        vw+=(((f0>0)?1.f:0.f)-vw)*((f0>0)?0.006f:0.003f);
        y=y*vw+dry*(1-vw);
        if(p[HM_ON]>0.5f){ int m=(int)p[HM_MODE];
            if(note){ m1=powf(2,(step(note,m==1?-2:m==2?4:2)-note)/12.f); m2=powf(2,(step(note,4)-note)/12.f); }
            hg+=((f0>0?p[HM_MIX]:0)-hg)*0.002f;
            float a=h1.run(x,T,ratio*m1,lat); if(m==3) a=0.7f*(a+h2.run(x,T,ratio*m2,lat)); y+=a*hg; }
        return y; }

    // modo 0 limpio (el de siempre), 1 opto (suave, suelta en dos tiempos), 2 solido (mas agarre)
    float compress(float x,float att,float rel){
        int m=(int)p[CMODE]; float a=fabsf(x), det, ratio_=p[RATIO], knee=0;
        if(m==1){ att=coef(0.010f); rel=coef(0.060f); ratio_=3.5f; knee=10; }
        if(m==2){ att=coef(0.003f); rel=coef(0.300f); ratio_=4.5f; knee=4; }
        env=a+(env-a)*(a>env?att:rel); det=env;
        if(m==1){ slow=env+(slow-env)*(env>slow?coef(0.3f):coef(1.5f)); det=std::max(env,slow); }
        float over=20*log10f(det+1e-9f)-p[THRESH], r=0;
        if(knee>0 && fabsf(over)<knee*0.5f) r=(over+knee*0.5f)*(over+knee*0.5f)/(2*knee)*(1-1/ratio_);
        else if(over>0) r=over*(1-1/ratio_);
        gr=r; return x*powf(10,(p[MAKEUP]-r)/20); }
    float coef(float seconds) const { return expf(-1.f/(float)(sr*seconds)); }

    // modo 0 cinta (el de siempre), 1 valvula (asimetrica), 2 transistor (mas duro)
    static float shape(float x,float drive,int m){
        float d=1+drive*6, y;
        if(m==1) y=(tanhf(x*d+0.25f)-tanhf(0.25f))/tanhf(d);
        else if(m==2){ float u=x*d, v=u*u, w=d*d; y=(u/sqrtf(sqrtf(1+v*v)))/(d/sqrtf(sqrtf(1+w*w))); }
        else y=tanhf(x*d)/tanhf(d);
        return y*(1-0.3f*drive); }
    float saturate(float x){ int m=(int)p[SMODE]; float y=shape(x,p[DRIVE],m);
        if(m==1){ float o=y-dcx+0.999f*dcy; dcx=y; dcy=o; return o; } // quita la continua
        return y; }

    void process(float* L,float* R,int n){
        update();
        float att=expf(-1.f/(float)(sr*0.005)), rel=expf(-1.f/(float)(sr*0.12));
        for(int i=0;i<n;i++){
            float x=R?0.5f*(L[i]+R[i]):L[i];
            if(p[GATE]>-79.5f){ float a=fabsf(x); gateEnv+=(a-gateEnv)*(a>gateEnv?0.02f:0.0006f);
                if(gateEnv>gthr) gHold=(int)(sr*0.08); else gHold=std::max(gHold-1,-1);
                bool o=gHold>0; gateG+=((o?1.f:0.03f)-gateG)*(o?0.01f:0.0008f); x*=gateG; } else gateG=1;
            x=p[TUNE_ON]>0.5f?tune(x):voice.run(x,T,1,lat);
            if(p[PRE_ON]>0.5f){ float x0=x; static const float dsc[6]={5.f,4.f,3.5f,1.5f,6.f,2.f}, bia[6]={0.35f,0.15f,0.f,0.f,0.05f,0.f};
                int m=std::max(0,std::min(5,(int)p[PRE_TYPE])); float d=1+p[PRE_DRIVE]*dsc[m], tb=tanhf(bia[m]);
                x=(tanhf(x*d+bia[m])-tb)/(d*(1-tb*tb))*(1+0.2f*p[PRE_DRIVE]); x=pmd.run(phs.run(pls.run(x)));
                if(p[LST_PRE]>0.5f) x=(x-x0)*2.f; }
            if(p[EQ1_ON]>0.5f) x=pres.run(mud.run(hp.run(x)));
            if(p[SOOTHE_ON]>0.5f) x=sm.run(x,p[SOOTHE_AMT]);
            if(p[COMP_ON]>0.5f) x=compress(x,att,rel); else gr=0;
            if(p[SAT_ON]>0.5f){ x=saturate(x); x=tcol.run(x); }
            if(p[BRI_ON]>0.5f) x=bri.run(x);
            if(p[EQ2_ON]>0.5f) x=air.run(mid.run(body.run(x)));
            if(p[AX_ON]>0.5f){ float x0=x, h=axh.run(x); x=ax.run(x)+tanhf(h*5)*p[AX_AMT]*0.12f; if(p[LST_AIR]>0.5f) x=(x-x0)*1.5f; }
            if(p[EQ1_ON]>0.5f && p[HICUT]<19500.f) x=hcut.run(x);
            { float lo=lp2.run(lp1.run(x)), h=hi2.run(hi1.run(x)), g=1;
                float ha=fabsf(h), fa=fabsf(lo+h);
                senv+=(ha-senv)*(ha>senv?0.08f:0.001f); full+=(fa-full)*(fa>full?0.08f:0.001f);
                if(p[DS_ON]>0.5f){ float q=senv/(full+1e-6f); if(q>0.28f && senv>0.003f) g=powf(10,-std::min(1.f,(q-0.28f)*3)*p[DS_AMT]*24/20); }
                dess=1-g; x=lo+h*g; if(p[LST_DS]>0.5f) x=h*(1-g)*2.5f; }
            fside=0;
            if(p[FL_ON]>0.5f){ int m=(int)p[FL_MODE]; float y=fll.run(flh.run(x));
                if(m==1){ if(++cn>=4){ cn=0; crush=y; } y=crush; }
                y=tanhf(y*(m==2?12.f:m==3?2.f:3.f))*(m==2?0.3f:m==3?0.5f:0.45f);
                if(p[FL_VEL]>0){ fwPh+=6.2831853f*(0.5f+p[FL_VEL]*7.5f)/(float)sr; if(fwPh>6.2831853f) fwPh-=6.2831853f; y*=1-p[FL_VEL]*0.5f*(0.5f+0.5f*sinf(fwPh)); }
                x+=(y-x)*p[FL_MIX]; fside=y*p[FL_WIDTH]*p[FL_MIX]*0.5f; }
            x*=powf(10,p[OUT]/20);
            wide[ww]=x; int N=(int)wide.size(); float d=wide[(ww+N-(int)(sr*0.012))%N]; ww=(ww+1)%N;
            float s=(R&&p[ST_ON]>0.5f)?d*p[WIDTH]*0.5f:0; if(R) s+=fside;
            level=std::max(fabsf(x),level*0.9997f); float l=x+s, r=x-s; space.run(p,l,r);
            if(p[LIM]>0.001f){ float push=powf(10.f,p[LIM]*9.f/20.f); l*=push; r*=push; float pk=std::max(fabsf(l),fabsf(r)), want=pk>0.944f?0.944f/pk:1.f;
                limG=want<limG?want:limG+(want-limG)*0.0015f; l*=limG; r*=limG; } else limG=1;
            if(R){ L[i]=l; R[i]=r; } else L[i]=0.5f*(l+r);
        }
    }
};
