// FX-SALT v7 - interfaz nueva (Preamp / Aire arriba, 4 modulos abajo)
namespace ui {
const Colour bg(0xffeceff3), card(0xffffffff), line(0xffe1e5eb), ink(0xff19212c), dim(0xff7b8696),
             blue(0xff2fb0e6), blue2(0xff1c8fd6), led(0xff2ad16c), amber(0xffd98200), screen(0xfff4f6f9);
inline String tr(const char* s){ return String::fromUTF8(s); }
inline StringArray sarr(std::initializer_list<String> l){ StringArray a; for(auto& x:l) a.add(x); return a; }
inline Font font(float h,bool bold=false){ return Font(h,bold?Font::bold:Font::plain); }
inline Font title(float h){ return Font(h,Font::bold).withHorizontalScale(0.84f); }
inline void set(AudioProcessorValueTreeState& s,P id,float v){ auto* q=s.getParameter(defs[id].id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
inline void gesture(AudioProcessorValueTreeState& s,P id,bool begin){ auto* q=s.getParameter(defs[id].id); if(begin) q->beginChangeGesture(); else q->endChangeGesture(); }

inline void headphones(Graphics& g,Rectangle<float> r,Colour c){
    float cx=r.getCentreX(), cy=r.getCentreY(), s=jmin(r.getWidth(),r.getHeight());
    Path p; p.addCentredArc(cx,cy+s*0.06f,s*0.30f,s*0.30f,0,-1.9f,1.9f,true);
    g.setColour(c); g.strokePath(p,PathStrokeType(s*0.09f,PathStrokeType::curved,PathStrokeType::rounded));
    g.fillRoundedRectangle(cx-s*0.40f,cy+s*0.02f,s*0.16f,s*0.30f,s*0.05f); g.fillRoundedRectangle(cx+s*0.24f,cy+s*0.02f,s*0.16f,s*0.30f,s*0.05f); }
inline void tube(Graphics& g,Point<float> c,float h){
    float w=h*0.55f, top=c.y-h*0.5f; Path p;
    p.startNewSubPath(c.x-w/2,top+h*0.9f); p.lineTo(c.x-w/2,top+w/2); p.addCentredArc(c.x,top+w/2,w/2,w/2,0,-1.5708f,1.5708f,false); p.lineTo(c.x+w/2,top+h*0.9f); p.closeSubPath();
    g.strokePath(p,PathStrokeType(1.6f)); g.drawLine(c.x-w*0.18f,top+h*0.9f,c.x-w*0.18f,top+h*0.48f,1.3f); g.drawLine(c.x+w*0.18f,top+h*0.9f,c.x+w*0.18f,top+h*0.48f,1.3f);
    g.drawLine(c.x-w*0.18f,top+h*0.48f,c.x+w*0.18f,top+h*0.48f,1.3f); g.drawLine(c.x-w*0.18f,top+h*0.9f,c.x-w*0.18f,top+h*1.05f,1.3f); g.drawLine(c.x+w*0.18f,top+h*0.9f,c.x+w*0.18f,top+h*1.05f,1.3f); }
inline void sparkle(Graphics& g,Point<float> c,float r){
    Path s; s.startNewSubPath(c.x,c.y-r); s.quadraticTo(c.x,c.y,c.x+r,c.y); s.quadraticTo(c.x,c.y,c.x,c.y+r); s.quadraticTo(c.x,c.y,c.x-r,c.y); s.quadraticTo(c.x,c.y,c.x,c.y-r); s.closeSubPath();
    g.strokePath(s,PathStrokeType(1.6f)); g.fillEllipse(c.x+r*1.05f,c.y-r*1.2f,3,3); }
}

namespace L { // posiciones del lienzo fijo
static const int W=1280, H=948, MY=308, MH=560, MW=306;
static const int MX[4]={12,328,644,960};
}
static const char* NN[12]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

struct Look : LookAndFeel_V4 {
    Look(){ using namespace ui;
        setColour(ComboBox::textColourId,ink); setColour(ComboBox::backgroundColourId,card); setColour(ComboBox::outlineColourId,line); setColour(ComboBox::arrowColourId,dim);
        setColour(PopupMenu::backgroundColourId,card); setColour(PopupMenu::textColourId,ink);
        setColour(PopupMenu::highlightedBackgroundColourId,blue2); setColour(PopupMenu::highlightedTextColourId,Colours::white);
        setColour(TextButton::buttonColourId,card); setColour(TextButton::textColourOffId,ink); setColour(TextButton::textColourOnId,Colours::white);
        setColour(TextEditor::backgroundColourId,Colour(0xfff4f6f9)); setColour(TextEditor::textColourId,ink);
        setColour(TextEditor::outlineColourId,line); setColour(TextEditor::focusedOutlineColourId,blue);
        setColour(CaretComponent::caretColourId,ink); setColour(Label::textColourId,dim);
        setColour(AlertWindow::backgroundColourId,card); setColour(AlertWindow::textColourId,ink); setColour(AlertWindow::outlineColourId,line); }
    Font getComboBoxFont(ComboBox&) override { return ui::font(12,true); }
    Font getPopupMenuFont() override { return ui::font(14); }
    Font getTextButtonFont(TextButton& b,int) override { float f=(float)b.getProperties().getWithDefault("fs",12.0); return ui::font(f,true); }

    void drawButtonBackground(Graphics& g,Button& b,const Colour& c,bool over,bool down) override {
        auto r=b.getLocalBounds().toFloat().reduced(0.5f); Colour col=down?c.darker(0.15f):over?c.brighter(0.08f):c;
        g.setColour(col); g.fillRoundedRectangle(r,r.getHeight()*0.5f);
        if((bool)b.getProperties()["outline"]){ g.setColour(ui::ink.withAlpha(0.45f)); g.drawRoundedRectangle(r,r.getHeight()*0.5f,1.f); } }

    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float a0,float a1,Slider& s) override {
        int skin=(int)s.getProperties()["skin"]; bool inverse=s.getProperties()["inverse"];
        auto c=Rectangle<float>((float)x,(float)y,(float)w,(float)h).getCentre();
        float R=jmin(w,h)*0.5f-1.f, a=a0+pos*(a1-a0), from=a0; bool big=skin==3;
        if(!inverse && s.getMinimum()<0 && s.getMaximum()>0) from=a0+(float)s.valueToProportionOfLength(0.0)*(a1-a0);
        float tw=big?7.f:3.f, ar=R-tw*0.5f;
        auto arc=[&](float f,float t,Colour col){ Path p; p.addCentredArc(c.x,c.y,ar,ar,0,f,t,true); g.setColour(col); g.strokePath(p,PathStrokeType(tw,PathStrokeType::curved,PathStrokeType::rounded)); };
        arc(a0,a1,Colour(big?0xffd9e1e9:0xffe3e8ee)); if(std::abs(a-from)>0.001f) arc(jmin(from,a),jmax(from,a),s.findColour(Slider::rotarySliderFillColourId));
        float k=ar-tw*0.5f-(big?6.f:3.f);
        g.setColour(Colours::black.withAlpha(big?0.16f:0.10f)); g.fillEllipse(c.x-k,c.y-k+(big?5.f:2.f),2*k,2*k);
        g.setGradientFill(ColourGradient(Colours::white,c.x-k*0.4f,c.y-k*0.6f,Colour(0xffdfe5ec),c.x+k*0.5f,c.y+k*0.9f,true)); g.fillEllipse(c.x-k,c.y-k,2*k,2*k);
        g.setColour(Colour(0xffcfd6de)); g.drawEllipse(c.x-k,c.y-k,2*k,2*k,1.f);
        if(big){
            g.setColour(ui::ink); g.fillEllipse(c.x+std::sin(a)*k*0.78f-4.f,c.y-std::cos(a)*k*0.78f-4.f,8,8);
            if((int)s.getProperties()["glyph"]==1) ui::tube(g,{c.x,c.y-k*0.28f},k*0.34f); else ui::sparkle(g,{c.x,c.y-k*0.26f},k*0.2f);
            g.setFont(ui::font(k*0.2f,true)); g.drawText(s.getProperties()["cap"].toString(),Rectangle<float>(c.x-k*0.6f,c.y+k*0.12f,k*1.2f,k*0.3f),Justification::centred);
        } else if(skin==2){
            g.setColour(Colour(0xffc9d2dc)); g.drawEllipse(c.x-k*0.72f,c.y-k*0.72f,k*1.44f,k*1.44f,1.f);
            g.setColour(ui::ink.withAlpha(0.8f)); for(int i=0;i<8;i++){ float t=i*0.7854f+a; g.drawLine(c.x+std::sin(t)*k*0.16f,c.y-std::cos(t)*k*0.16f,c.x+std::sin(t)*k*0.46f,c.y-std::cos(t)*k*0.46f,1.4f); }
            g.setColour(ui::blue2); g.fillEllipse(c.x+std::sin(a)*k*0.86f-3.f,c.y-std::cos(a)*k*0.86f-3.f,6,6);
        } else {
            g.setColour(ui::ink); g.drawLine(c.x+std::sin(a)*k*0.40f,c.y-std::cos(a)*k*0.40f,c.x+std::sin(a)*k*0.84f,c.y-std::cos(a)*k*0.84f,2.0f); } }

    void drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,float,float,Slider::SliderStyle st,Slider& s) override {
        Colour col=s.findColour(Slider::thumbColourId);
        if(st==Slider::LinearVertical){ float cx=x+w*0.5f, bot=(float)(y+h);
            g.setColour(Colour(0xffdde3ea)); g.fillRoundedRectangle(cx-4,(float)y,8,(float)h,4); g.setColour(col); g.fillRoundedRectangle(cx-4,pos,8,bot-pos,4);
            g.setColour(Colours::black.withAlpha(0.12f)); g.fillRoundedRectangle(cx-10,pos-5,20,13,4); g.setColour(Colours::white); g.fillRoundedRectangle(cx-10,pos-6,20,12,4);
            g.setColour(col); g.drawRoundedRectangle(cx-10,pos-6,20,12,4,1.4f); }
        else { float cy=y+h*0.5f;
            g.setColour(Colour(0xffdde3ea)); g.fillRoundedRectangle((float)x,cy-2,(float)w,4,2); g.setColour(col); g.fillRoundedRectangle((float)x,cy-2,pos-x,4,2);
            g.setColour(Colours::black.withAlpha(0.14f)); g.fillEllipse(pos-7,cy-6,14,14); g.setColour(Colours::white); g.fillEllipse(pos-7,cy-7,14,14); g.setColour(col); g.drawEllipse(pos-7,cy-7,14,14,1.5f); } }

    void drawToggleButton(Graphics& g,ToggleButton& b,bool,bool) override {
        auto bounds=b.getLocalBounds().toFloat(); bool on=b.getToggleState(); int kind=(int)b.getProperties()["kind"];
        if(kind==1){ auto r=bounds.reduced(0.5f); float rad=r.getHeight()*0.5f;
            if(on){ g.setColour(ui::blue2); g.fillRoundedRectangle(r,rad); } else { g.setColour(Colour(0xffc4ccd6)); g.drawRoundedRectangle(r,rad,1.2f); }
            g.setColour(on?Colours::white:ui::ink); g.setFont(ui::font(10,true).withExtraKerningFactor(0.06f)); g.drawText(b.getButtonText(),r,Justification::centred); }
        else if(kind==2){ auto r=bounds.withSizeKeepingCentre(22,22);
            if(on){ g.setColour(ui::blue2); g.fillEllipse(r); } else { g.setColour(Colour(0xffc4ccd6)); g.drawEllipse(r.reduced(0.5f),1.f); }
            ui::headphones(g,r.reduced(3),on?Colours::white:ui::dim); }
        else { auto r=bounds.withSizeKeepingCentre(34,18);
            g.setColour(on?ui::ink:Colour(0xffc2cad3)); g.fillRoundedRectangle(r,9); g.setColour(Colours::white); g.fillEllipse(on?r.getRight()-16:r.getX()+2,r.getY()+2,14,14); } }

    void drawComboBox(Graphics& g,int w,int h,bool,int,int,int,int,ComboBox& box) override {
        bool flat=(bool)box.getProperties()["flat"]; auto r=Rectangle<float>(0,0,(float)w,(float)h);
        if(!flat){ g.setColour(Colours::white); g.fillRoundedRectangle(r.reduced(0.5f),h*0.3f); g.setColour(Colour(0xffcfd6de)); g.drawRoundedRectangle(r.reduced(0.5f),h*0.3f,1.f); }
        Path p; float cx=w-9.f, cy=h*0.5f; p.addTriangle(cx-3.5f,cy-2.f,cx+3.5f,cy-2.f,cx,cy+2.5f); g.setColour(ui::dim); g.fillPath(p); }
    void positionComboBoxText(ComboBox& box,Label& l) override { l.setBounds(((bool)box.getProperties()["flat"])?0:6,0,box.getWidth()-16,box.getHeight()); l.setFont(getComboBoxFont(box)); }
};

// selector tipo pildoras ligado (o no) a un parametro
struct Seg : Component {
    StringArray items; std::vector<int> map; Colour col, txtOn=Colours::white; int value=0; float gap=3, fs=11, radius=4; std::unique_ptr<ParameterAttachment> at; std::function<void(int)> onChange;
    Seg(AudioProcessorValueTreeState* s,int id,StringArray n,Colour c,std::vector<int> m={}):items(n),map(m),col(c){
        if(map.empty()) for(int i=0;i<n.size();i++) map.push_back(i);
        if(s && id>=0){ at=std::make_unique<ParameterAttachment>(*s->getParameter(defs[id].id),[this](float v){ int r=roundToInt(v); value=0; for(size_t i=0;i<map.size();i++) if(map[i]==r) value=(int)i; repaint(); }); at->sendInitialUpdate(); }
        setMouseCursor(MouseCursor::PointingHandCursor); }
    void set(int v){ value=v; repaint(); }
    void paint(Graphics& g) override { int n=items.size(); float w=(getWidth()-gap*(n-1))/(float)n, h=(float)getHeight();
        for(int i=0;i<n;i++){ Rectangle<float> r(i*(w+gap),0,w,h); bool on=i==value;
            g.setColour(on?col:Colour(0xffe8ecf0)); g.fillRoundedRectangle(r,jmin(radius,h*0.5f));
            g.setColour(on?txtOn:ui::ink); g.setFont(ui::font(fs,true)); g.drawText(items[i],r,Justification::centred); } }
    void mouseDown(const MouseEvent& e) override { int n=items.size(); int i=jlimit(0,n-1,(int)(e.position.x/(getWidth()/(float)n)));
        if(at) at->setValueAsCompleteGesture((float)map[(size_t)i]); else { value=i; repaint(); if(onChange) onChange(i); } }
};

struct Led : Component {
    bool on=true; std::function<void()> onClick;
    Led(){ setMouseCursor(MouseCursor::PointingHandCursor); }
    void paint(Graphics& g) override { auto r=getLocalBounds().toFloat().withSizeKeepingCentre(10,10);
        if(on){ g.setColour(ui::led.withAlpha(0.25f)); g.fillEllipse(r.expanded(4)); g.setColour(ui::led); } else g.setColour(Colour(0xffc2cad3)); g.fillEllipse(r); }
    void mouseDown(const MouseEvent&) override { if(onClick) onClick(); }
};

// panel azul claro del teclado (solo fondo)
struct KeysPanel : Component {
    KeysPanel(){ setInterceptsMouseClicks(false,false); }
    void paint(Graphics& g) override { auto r=getLocalBounds().toFloat().reduced(1);
        g.setGradientFill(ColourGradient(Colour(0xffcdecf9),0,0,Colour(0xff93d2ee),0,r.getBottom(),false)); g.fillRoundedRectangle(r,12);
        g.setColour(Colour(0xff6fbde3)); g.drawRoundedRectangle(r,12,1.5f);
        g.setColour(Colour(0xff4d7389)); g.setFont(ui::font(10,true).withExtraKerningFactor(0.08f)); g.drawText("KEY",14,107,34,22,Justification::left); g.drawText("SCALE",96,107,44,22,Justification::left); } };

// teclado de una octava: encendida = el afinador puede ir a esa nota
struct Keys : Component {
    Proc& proc; int sung=-1;
    Keys(Proc& p):proc(p){ setMouseCursor(MouseCursor::PointingHandCursor); }
    Rectangle<float> keyRect(int pc) const { static const int white[]={0,-1,1,-1,2,3,-1,4,-1,5,-1,6}; static const float black[]={0,1,0,2,0,0,4,0,5,0,6,0};
        float w=getWidth()/7.f, h=(float)getHeight();
        if(white[pc]>=0) return {white[pc]*w+1,0,w-2,h};
        return {black[pc]*w-w*0.3f,0,w*0.6f,h*0.6f}; }
    static bool isBlack(int pc){ return pc==1||pc==3||pc==6||pc==8||pc==10; }
    void paint(Graphics& g) override {
        float p[NUM]={}; for(int i=0;i<NUM;i++) p[i]=proc.get((P)i);
        for(int pass=0;pass<2;pass++) for(int pc=0;pc<12;pc++){ if(isBlack(pc)!=(pass==1)) continue;
            auto r=keyRect(pc); bool on=Chain::allowed(p,pc), now=pc==sung, bk=isBlack(pc);
            Colour c=now?ui::blue2:on?(bk?Colour(0xff3a93bf):Colour(0xfffbf6e4)):(bk?Colour(0xff7d8c99):Colour(0xffc9d3db));
            Path k; k.addRoundedRectangle(r.getX(),r.getY(),r.getWidth(),r.getHeight(),5.f,5.f,false,false,true,true);
            g.setColour(Colours::black.withAlpha(0.10f)); g.fillPath(k,AffineTransform::translation(0,1.5f));
            g.setColour(c); g.fillPath(k); g.setColour(Colour(0xff5aa9cc)); g.strokePath(k,PathStrokeType(1.f));
            if(!bk){ g.setColour(now?Colours::white:on?Colour(0xff5c6a77):Colour(0xff8fa0ad)); g.setFont(ui::font(10,true)); g.drawText(NN[pc],r.withTrimmedTop(r.getHeight()-20),Justification::centred); } } }
    void mouseDown(const MouseEvent& e) override {
        float p[NUM]={}; for(int i=0;i<NUM;i++) p[i]=proc.get((P)i);
        int hit=-1; for(int pass=0;pass<2&&hit<0;pass++) for(int pc=0;pc<12;pc++)
            if(isBlack(pc)==(pass==0) && keyRect(pc).contains(e.position)){ hit=pc; break; }
        if(hit>=0){ proc.set((P)(NOTE0+hit),Chain::allowed(p,hit)?2.f:1.f); repaint(); } }
};

// ecualizador de puntos arrastrables con analizador
struct EqGraph : Component {
    struct Band { const char* name; P f,g,q,on; int type; uint32 col; }; // g/q = NUM si no tiene
    static const int N=8, FFT=2048;
    static const Band* bands(){ static const Band b[N]={
        {"Corte",LOWCUT,(P)NUM,(P)NUM,EQ1_ON,0,0xffe5547d},{"Cuerpo",FBODY,BODY,(P)NUM,EQ2_ON,3,0xffff9b3d},{"Barro",FMUD,MUD,QMUD,EQ1_ON,1,0xfff0b800},
        {"Medios",FMID,MID,QMID,EQ2_ON,1,0xff3fbf6e},{"Presencia",FPRES,PRES,QPRES,EQ1_ON,1,0xff1ab6c9},{"Brillo",FBRI,BRIGHT,(P)NUM,BRI_ON,2,0xff3b8ee8},
        {"Aire",FAIR,AIR,(P)NUM,EQ2_ON,2,0xff9a6ae8},{"Corte agudo",HICUT,(P)NUM,(P)NUM,EQ1_ON,4,0xffe5547d}}; return b; }
    Proc& proc; int sel=4, drag=-1; float spec[FFT/2]={};
    EqGraph(Proc& p):proc(p){ std::fill(std::begin(spec),std::end(spec),-100.f); setMouseCursor(MouseCursor::CrosshairCursor); }

    float plotH() const { return getHeight()-22.f; }
    float xOf(double hz) const { return (float)(std::log(hz/20)/std::log(1000.0))*getWidth(); }
    double hzAt(float x) const { return 20*std::pow(1000.0,jlimit(0.f,1.f,x/getWidth())); }
    float yOf(float db) const { return plotH()*0.5f-db/15.f*plotH()*0.5f; }
    Point<float> node(int i) const { auto& b=bands()[i]; return {jlimit(9.f,getWidth()-9.f,xOf(proc.get(b.f))),yOf(b.g==NUM?0:proc.get(b.g))}; }

    void analyse(){ // FFT propia, sin modulos extra
        static float re[FFT],im[FFT]; int w=proc.scopePos.load();
        for(int i=0;i<FFT;i++){ re[i]=proc.scope[(size_t)((w+i)%Proc::SCOPE)]*(0.5f-0.5f*std::cos(6.2831853f*i/(FFT-1))); im[i]=0; }
        for(int i=1,j=0;i<FFT;i++){ int bit=FFT>>1; for(;j&bit;bit>>=1) j^=bit; j^=bit; if(i<j) std::swap(re[i],re[j]); }
        for(int len=2;len<=FFT;len<<=1){ float ang=-6.2831853f/len;
            for(int i=0;i<FFT;i+=len) for(int k=0;k<len/2;k++){ float c=std::cos(ang*k), s=std::sin(ang*k); int u=i+k, v=u+len/2;
                float tr_=re[v]*c-im[v]*s, ti=re[v]*s+im[v]*c; re[v]=re[u]-tr_; im[v]=im[u]-ti; re[u]+=tr_; im[u]+=ti; } }
        for(int i=0;i<FFT/2;i++){ float db=Decibels::gainToDecibels(std::sqrt(re[i]*re[i]+im[i]*im[i])*4/FFT,-100.f);
            spec[i]=db>spec[i]?db:spec[i]+(db-spec[i])*0.25f; } }

    void paint(Graphics& g) override {
        float W=(float)getWidth(), H=plotH(); double sr=proc.getSampleRate()>0?proc.getSampleRate():48000;
        Rectangle<float> box(0,0,W,H);
        g.setGradientFill(ColourGradient(Colour(0xfff2f8fd),0,0,Colour(0xffdcedf8),0,H,false)); g.fillRoundedRectangle(box,10);
        g.setColour(Colour(0xffbad8ec)); g.drawRoundedRectangle(box.reduced(0.5f),10,1.f);
        { Graphics::ScopedSaveState ss(g); Path clip; clip.addRoundedRectangle(box,10.f); g.reduceClipRegion(clip);
            float xl=xOf(proc.get(LOWCUT)); if(proc.get(EQ1_ON)>0.5f && xl>1){ g.setColour(Colour(0xffff6b81).withAlpha(0.20f)); g.fillRect(0.f,0.f,xl,H); }
            float xh=xOf(proc.get(HICUT)); if(proc.get(EQ1_ON)>0.5f && xh<W-2){ g.setColour(Colour(0xffff6b81).withAlpha(0.20f)); g.fillRect(xh,0.f,W-xh,H); } }
        g.setFont(ui::font(9));
        const std::pair<double,const char*> fm[]={{50,"50"},{100,"100"},{200,"200"},{500,"500"},{1000,"1k"},{2000,"2k"},{5000,"5k"},{10000,"10k"}};
        for(auto& m:fm){ float x=xOf(m.first); g.setColour(Colours::white.withAlpha(0.7f)); g.fillRect(x,3.f,1.f,H-6);
            g.setColour(ui::dim); g.drawText(m.second,(int)x-12,(int)H-13,24,11,Justification::centred); }
        for(int db:{-12,-6,0,6,12}){ g.setColour(db==0?Colour(0xff9bb8cc):Colours::white.withAlpha(0.7f)); g.fillRect(3.f,yOf((float)db),W-6,1.f); }
        Path sp; sp.startNewSubPath(0,H);
        for(float x=0;x<=W;x+=3){ int a=jlimit(1,FFT/2-1,(int)(hzAt(x)*FFT/sr)), b=jlimit(a,FFT/2-1,(int)(hzAt(x+3)*FFT/sr));
            float v=-100; for(int i=a;i<=b;i++) v=jmax(v,spec[i]); sp.lineTo(x,jlimit(0.f,H,-v/90.f*H)); }
        sp.lineTo(W,H); sp.closeSubPath(); g.setColour(Colour(0x30496f8f)); g.fillPath(sp);

        Biquad q[N]; bool on[N];
        for(int i=0;i<N;i++){ auto& b=bands()[i]; on[i]=proc.get(b.on)>0.5f;
            q[i].design(b.type,sr,proc.get(b.f),b.g==NUM?0:proc.get(b.g),b.q==NUM?0.8:proc.get(b.q)); }
        auto trace=[&](int only){ Path p; for(float x=0;x<=W;x+=2){ double hz=hzAt(x); float db=0;
                for(int i=0;i<N;i++) if(on[i]&&(only<0||only==i)) db+=q[i].mag(hz,sr);
                float y=jlimit(1.f,H-1,yOf(db)); if(x==0) p.startNewSubPath(x,y); else p.lineTo(x,y); } return p; };
        { Path f=trace(-1); f.lineTo(W,yOf(0)); f.lineTo(0,yOf(0)); f.closeSubPath();
          g.setGradientFill(ColourGradient(ui::blue.withAlpha(0.34f),0,0,Colour(0xffb583e8).withAlpha(0.10f),0,H,false)); g.fillPath(f); }
        g.setColour(ui::blue2); g.strokePath(trace(-1),PathStrokeType(2.2f));
        for(int i=0;i<N;i++){ auto n=node(i); Colour c=on[i]?Colour(bands()[i].col):Colour(0xff9aa7b4);
            if(i==sel){ g.setColour(c.withAlpha(0.28f)); g.fillEllipse(n.x-13,n.y-13,26,26); }
            g.setColour(Colours::black.withAlpha(0.18f)); g.fillEllipse(n.x-6.f,n.y-4.f,12,12);
            g.setColour(c); g.fillEllipse(n.x-6.5f,n.y-6.5f,13,13); g.setColour(Colours::white); g.drawEllipse(n.x-6.5f,n.y-6.5f,13,13,2.f); }
        auto& b=bands()[sel]; float f=proc.get(b.f);
        String t=ui::tr(b.name)+"   "+(f<1000?String(roundToInt(f))+" Hz":String(f/1000,2)+" kHz");
        if(b.g!=NUM) t<<"   "<<String(proc.get(b.g),1)<<" dB";
        if(b.q!=NUM) t<<"   Q "<<String(proc.get(b.q),2);
        g.setColour(ui::ink); g.setFont(ui::font(11,true)); g.drawText(t,4,(int)H+5,(int)W-8,15,Justification::left);
        g.setColour(ui::dim); g.setFont(ui::font(10)); g.drawText(ui::tr("rueda: Q"),(int)W-64,(int)H+5,60,15,Justification::right); }

    int nearest(Point<float> p) const { int best=-1; float d=20; for(int i=0;i<N;i++){ float x=node(i).getDistanceFrom(p); if(x<d){d=x;best=i;} } return best; }
    void touch(bool begin){ auto& b=bands()[drag]; ui::gesture(proc.state,b.f,begin); if(b.g!=NUM) ui::gesture(proc.state,b.g,begin); }
    void mouseDown(const MouseEvent& e) override { drag=nearest(e.position); if(drag>=0){ sel=drag; touch(true); repaint(); } }
    void mouseDrag(const MouseEvent& e) override { if(drag<0) return; auto& b=bands()[drag];
        ui::set(proc.state,b.f,jlimit(defs[b.f].lo,defs[b.f].hi,(float)hzAt(e.position.x)));
        if(b.g!=NUM) ui::set(proc.state,b.g,jlimit(defs[b.g].lo,defs[b.g].hi,(plotH()*0.5f-e.position.y)/(plotH()*0.5f)*15));
        repaint(); }
    void mouseUp(const MouseEvent&) override { if(drag>=0) touch(false); drag=-1; }
    void mouseDoubleClick(const MouseEvent& e) override { int i=nearest(e.position); if(i<0) return; auto& b=bands()[i];
        proc.set(b.f,defs[b.f].def); if(b.g!=NUM) proc.set(b.g,defs[b.g].def); if(b.q!=NUM) proc.set(b.q,defs[b.q].def); repaint(); }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w) override { int i=nearest(e.position); if(i<0) i=sel; auto& b=bands()[i];
        if(b.q==NUM) return; sel=i; proc.set(b.q,jlimit(0.3f,6.f,proc.get(b.q)*std::pow(2.f,w.deltaY))); repaint(); }
};

// corte grave (izquierda) y corte agudo (derecha) en una sola barra
struct CutBar : Component {
    float lo=90, hi=20000; std::unique_ptr<ParameterAttachment> a,b; int drag=-1;
    CutBar(AudioProcessorValueTreeState& s){
        a=std::make_unique<ParameterAttachment>(*s.getParameter("lowcut"),[this](float v){ lo=v; repaint(); });
        b=std::make_unique<ParameterAttachment>(*s.getParameter("hicut"),[this](float v){ hi=v; repaint(); });
        a->sendInitialUpdate(); b->sendInitialUpdate(); setMouseCursor(MouseCursor::PointingHandCursor); }
    float span() const { return getWidth()-16.f; }
    float xLo() const { return 8+std::log(lo/20.f)/std::log(250.f/20.f)*span()*0.5f; }
    float xHi() const { return 8+span()*(0.5f+0.5f*std::log(hi/3000.f)/std::log(20000.f/3000.f)); }
    void paint(Graphics& g) override { float cy=getHeight()*0.5f; g.setColour(Colour(0xffdde3ea)); g.fillRoundedRectangle(8,cy-2,span(),4,2);
        g.setColour(ui::blue); g.fillRoundedRectangle(xLo(),cy-2,xHi()-xLo(),4,2);
        for(float x:{xLo(),xHi()}){ g.setColour(Colours::black.withAlpha(0.14f)); g.fillEllipse(x-7,cy-6,14,14); g.setColour(Colours::white); g.fillEllipse(x-7,cy-7,14,14); g.setColour(ui::ink); g.drawEllipse(x-7,cy-7,14,14,1.5f); } }
    void move(const MouseEvent& e){ float t=(e.position.x-8)/span();
        if(drag==0) a->setValueAsPartOfGesture(jlimit(20.f,250.f,20.f*std::pow(250.f/20.f,jlimit(0.f,1.f,t*2))));
        else { float h=3000.f*std::pow(20000.f/3000.f,jlimit(0.f,1.f,(t-0.5f)*2)); b->setValueAsPartOfGesture(h>19000.f?20000.f:h); } }
    void mouseDown(const MouseEvent& e) override { drag=e.position.x<getWidth()*0.5f?0:1; (drag?b:a)->beginGesture(); move(e); }
    void mouseDrag(const MouseEvent& e) override { if(drag>=0) move(e); }
    void mouseUp(const MouseEvent&) override { if(drag>=0) (drag?b:a)->endGesture(); drag=-1; }
    void mouseDoubleClick(const MouseEvent& e) override { if(e.position.x<getWidth()*0.5f) a->setValueAsCompleteGesture(90); else b->setValueAsCompleteGesture(20000); }
};

// selector con vista previa animada (reverb, delay, flavor, multi fx)
struct Preview : Component {
    Proc& proc; int kind; StringArray names; std::function<String()> tag; int value=0; double t=0; std::unique_ptr<ParameterAttachment> at;
    Preview(Proc& p,int k,P id,StringArray n,std::function<String()> tg):proc(p),kind(k),names(n),tag(tg){
        at=std::make_unique<ParameterAttachment>(*p.state.getParameter(defs[id].id),[this](float v){ value=roundToInt(v); repaint(); }); at->sendInitialUpdate();
        setMouseCursor(MouseCursor::PointingHandCursor); }
    void step(int d){ int n=names.size(); at->setValueAsCompleteGesture((float)((value+d+n)%n)); }
    void mouseDown(const MouseEvent& e) override { if(e.x<getWidth()*0.22f) step(-1); else if(e.x>getWidth()*0.78f) step(1); }
    static Path wave(Rectangle<float> r,float amp,float cycles,float ph){ Path p; for(float x=0;x<=r.getWidth();x+=2){ float y=r.getCentreY()+amp*std::sin(cycles*6.2831853f*x/r.getWidth()+ph); if(x==0) p.startNewSubPath(r.getX()+x,y); else p.lineTo(r.getX()+x,y); } return p; }
    void tile(Graphics& g,int idx,Rectangle<float> r,float a){
        Graphics::ScopedSaveState ss(g); g.reduceClipRegion(r.toNearestInt());
        float cx=r.getCentreX(), cy=r.getCentreY(), ph=(float)t; const Colour teal(0xff3fd0c9), sky(0xff4aa8ff), mag(0xffe45cd6), grn(0xff58e08a);
        if(kind==0){ float R=r.getWidth()*(0.20f+0.13f*idx);
            for(int k=0;k<5;k++){ float f=std::fmod(ph*0.35f+k*0.2f,1.f); g.setColour(teal.withAlpha((1-f)*0.9f*a)); g.drawEllipse(cx-f*R,cy-f*R*0.42f,2*f*R,2*f*R*0.42f,1.4f); }
            g.setColour(teal.withAlpha(a)); g.fillEllipse(cx-2,cy-2,4,4); }
        else if(kind==1){
            if(idx==0){ for(int s=-1;s<=1;s+=2){ float rx=cx+s*22,ry=cy-2; g.setColour(teal.withAlpha(a)); g.drawEllipse(rx-15,ry-15,30,30,1.5f);
                    for(int k=0;k<3;k++){ float an=ph*1.6f*(float)s+k*2.0944f; g.drawLine(rx,ry,rx+std::cos(an)*13,ry+std::sin(an)*13,1.5f); } }
                g.drawLine(cx-22,cy+13,cx+22,cy+13,1.2f); }
            else if(idx==1){ for(int k=0;k<6;k++){ float h=(0.5f+0.5f*std::sin(ph*3-k*0.8f))*std::pow(0.75f,(float)k)*r.getHeight()*0.55f+4; g.setColour(teal.withAlpha(a*(1-k*0.1f))); g.fillRoundedRectangle(cx-45+k*16,cy+14-h,9,h,2); } }
            else { Path w; for(float x=0;x<=r.getWidth();x+=2){ float e=std::exp(-x/(r.getWidth()*0.5f)); float y=cy+std::sin(x*0.22f-ph*4)*r.getHeight()*0.28f*e; if(x==0) w.startNewSubPath(r.getX(),y); else w.lineTo(r.getX()+x,y); } g.setColour(teal.withAlpha(a)); g.strokePath(w,PathStrokeType(1.6f)); } }
        else if(kind==2){
            if(idx==0){ Path w; w.startNewSubPath(r.getX()+8,cy+16); w.cubicTo(cx-26,cy+16,cx-24,cy-14,cx-12,cy-14); w.lineTo(cx+12,cy-14); w.cubicTo(cx+24,cy-14,cx+26,cy+16,r.getRight()-8,cy+16); g.setColour(sky.withAlpha(a)); g.strokePath(w,PathStrokeType(1.8f)); }
            else if(idx==1){ for(int k=1;k<=3;k++){ float f=std::fmod(ph*0.6f+k*0.33f,1.f); Path p; p.addCentredArc(cx-14,cy+6,10+f*30,10+f*30,0,0.5f,1.4f,true); g.setColour(sky.withAlpha((1-f)*a)); g.strokePath(p,PathStrokeType(1.5f)); } g.setColour(sky.withAlpha(a)); g.fillEllipse(cx-18,cy+2,8,8); }
            else if(idx==2){ Path w; for(float x=0;x<=r.getWidth();x+=2){ float y=cy+(std::sin(x*0.35f+ph*5)+std::sin(x*0.91f-ph*3)*0.6f)*r.getHeight()*0.18f; if(x==0) w.startNewSubPath(r.getX(),y); else w.lineTo(r.getX()+x,y); } g.setColour(mag.withAlpha(a)); g.strokePath(w,PathStrokeType(1.5f)); }
            else { float sw=0.5f+0.5f*std::sin(ph*1.4f); g.setColour(Colour(0xffb9c7ff).withAlpha(0.8f*a)); g.drawEllipse(cx-52,cy-16,32,32,1.2f); g.drawEllipse(cx+20,cy-16,32,32,1.2f);
                g.setGradientFill(ColourGradient(Colours::white.withAlpha(a),cx-20+sw*40,cy,Colours::transparentWhite,cx-40+sw*40,cy,false)); g.fillRoundedRectangle(cx-30+sw*40,cy-3,24,6,3); } }
        else {
            if(idx==0){ g.setColour(Colours::white.withAlpha(0.85f*a)); g.strokePath(wave(r.reduced(6,0),16,1.5f,ph*1.2f),PathStrokeType(1.6f)); g.setColour(sky.withAlpha(a)); g.strokePath(wave(r.reduced(6,0),16,1.5f,ph*1.2f+0.9f),PathStrokeType(1.6f)); }
            else if(idx==1){ const Colour cs[3]={Colour(0xffb44cff),mag,Colour(0xffff8bd6)}; for(int k=0;k<3;k++){ g.setColour(cs[k].withAlpha(a)); g.strokePath(wave(r.reduced(6,0),14,1.6f,ph*0.9f+k*0.8f),PathStrokeType(1.5f)); } }
            else { auto b=Rectangle<float>(cx-34,cy-20,68,40); g.setColour(grn.withAlpha(0.35f*a)); g.drawRoundedRectangle(b,6,1.4f); float sw=0.5f+0.5f*std::sin(ph*1.6f);
                g.setColour(grn.withAlpha(a)); g.fillEllipse(b.getX()+6+sw*(b.getWidth()-26),cy-6,12,12); g.fillRoundedRectangle(b.getX()+6,b.getBottom()-8,sw*(b.getWidth()-12),3,1.5f); } } }
    void paint(Graphics& g) override {
        auto r=getLocalBounds().toFloat(); int n=names.size();
        g.setGradientFill(ColourGradient(Colour(0xff0e1a24),0,0,Colour(0xff17303b),0,r.getBottom(),false)); g.fillRoundedRectangle(r,10);
        { Graphics::ScopedSaveState ss(g); Path clip; clip.addRoundedRectangle(r,10.f); g.reduceClipRegion(clip);
          float tw=r.getWidth()*0.5f, gap=10; Rectangle<float> mid(r.getCentreX()-tw*0.5f,r.getY()+6,tw,r.getHeight()-36);
          for(int d=-1;d<=1;d++){ int idx=((value+d)%n+n)%n; tile(g,idx,mid.translated(d*(tw+gap),0),d==0?1.f:0.30f); } }
        g.setColour(Colours::white); g.setFont(ui::font(11,true).withExtraKerningFactor(0.18f)); g.drawText(names[value].toUpperCase(),r.withTop(r.getBottom()-30).withHeight(15),Justification::centred);
        for(int i=0;i<n;i++){ g.setColour(Colours::white.withAlpha(i==value?0.95f:0.30f)); g.fillEllipse(r.getCentreX()-n*4.f+i*8.f+1,r.getBottom()-11,4,4); }
        g.setColour(Colours::white.withAlpha(0.85f)); Path l,rr; l.addTriangle(14,r.getCentreY()-5,14,r.getCentreY()+5,8,r.getCentreY()); rr.addTriangle(r.getRight()-14,r.getCentreY()-5,r.getRight()-14,r.getCentreY()+5,r.getRight()-8,r.getCentreY()); g.fillPath(l); g.fillPath(rr);
        g.setColour(Colours::white.withAlpha(0.6f)); g.setFont(ui::font(9,true)); g.drawText(tag(),(int)r.getX()+22,(int)r.getY()+7,110,12,Justification::left); }
};

// panel del asistente (escucha tu voz o entiende peticiones escritas)
struct Assistant : Component {
    Proc& proc; TextEditor box; TextButton send{"Pedir"},listen{"Escuchar mi voz (5 s)"},close{"X"}; Label msg; bool waiting=false; int ticks=0;
    Assistant(Proc& p):proc(p){
        for(auto* c:std::initializer_list<Component*>{&box,&send,&listen,&close,&msg}) addAndMakeVisible(c);
        box.setFont(ui::font(14)); box.setIndents(10,8); box.setTextToShowWhenEmpty(ui::tr("Pide: más brillo, menos graves, más vibrato..."),ui::dim);
        send.setColour(TextButton::buttonColourId,ui::ink); send.setColour(TextButton::textColourOffId,Colours::white);
        listen.setColour(TextButton::buttonColourId,ui::blue2); listen.setColour(TextButton::textColourOffId,Colours::white);
        close.setColour(TextButton::buttonColourId,Colour(0xffeceff3)); close.getProperties().set("fs",13.0); send.getProperties().set("fs",12.0); listen.getProperties().set("fs",12.0);
        msg.setFont(ui::font(13)); msg.setJustificationType(Justification::topLeft); msg.setMinimumHorizontalScale(1.f);
        msg.setText(ui::tr("Elige: te escucho cantar 5 segundos y ajusto la cadena, o escribe lo que quieres."),dontSendNotification);
        send.onClick=[this]{ msg.setText(proc.ask(box.getText()),dontSendNotification); }; box.onReturnKey=send.onClick;
        listen.onClick=[this]{ proc.listen(); waiting=true; ticks=0; };
        close.onClick=[this]{ setVisible(false); }; setVisible(false); }
    void resized() override { box.setBounds(20,52,500,34); send.setBounds(528,52,70,34); listen.setBounds(20,98,190,34); msg.setBounds(222,96,440,44); close.setBounds(getWidth()-42,10,28,28); }
    void paint(Graphics& g) override { auto r=getLocalBounds().toFloat().reduced(2);
        g.setColour(Colours::black.withAlpha(0.10f)); g.fillRoundedRectangle(r.translated(0,3),14); g.setColour(Colours::white); g.fillRoundedRectangle(r,14);
        g.setColour(ui::line); g.drawRoundedRectangle(r,14,1.f); g.setColour(ui::ink); g.setFont(ui::title(22)); g.drawText("ASISTENTE",20,12,300,28,Justification::left); }
    void tick(){ if(!waiting) return; ticks++;
        int pct=jlimit(0,100,(int)(100*proc.heard/jmax(1.0,proc.getSampleRate()*5)));
        msg.setText(ui::tr("Escuchando tu voz... ")+String(pct)+ui::tr("%  (dale a play y canta)"),dontSendNotification);
        if(proc.left<=0 || ticks>24*20){ proc.left=0; waiting=false; msg.setText(proc.apply(),dontSendNotification); } }
};

struct Backdrop : Component {
    Backdrop(){ setInterceptsMouseClicks(false,false); setBufferedToImage(true); }
    static void cardBox(Graphics& g,Rectangle<float> r,float rad=12){ g.setColour(Colours::black.withAlpha(0.06f)); g.fillRoundedRectangle(r.translated(0,3),rad);
        g.setColour(ui::card); g.fillRoundedRectangle(r,rad); g.setColour(ui::line); g.drawRoundedRectangle(r.reduced(0.5f),rad,1.f); }
    void paint(Graphics& g) override {
        using namespace ui;
        g.setGradientFill(ColourGradient(Colour(0xfff3f5f8),0,0,bg,0,(float)L::H,false)); g.fillAll();
        g.setColour(Colour(0xffdde2e9)); g.fillRect(280,24,1,252); g.fillRect(1000,24,1,252);
        g.setColour(ink); g.setFont(font(22)); g.drawText("Preamp",20,8,240,30,Justification::centred); g.drawText("Aire",1020,8,240,30,Justification::centred);
        g.setColour(dim); g.setFont(font(12,true)); g.drawText("kHz",1222,252,36,20,Justification::left);
        static const char* tt[4]={"Z VOX EQ","Z DYN","Z SPACE","Z FLAVOR"}; const String ss[4]={tr("EQ DE TONO VOCAL"),tr("COMP · CINTA · DE-ESS"),tr("REVERB · DELAY"),tr("EFECTOS CREATIVOS")};
        for(int i=0;i<4;i++){ float mx=(float)L::MX[i], my=(float)L::MY; cardBox(g,{mx,my,(float)L::MW,(float)L::MH});
            g.setColour(ink); g.setFont(title(28)); g.drawText(tt[i],(int)mx+16,(int)my+10,200,30,Justification::left);
            g.setColour(dim); g.setFont(font(10,true).withExtraKerningFactor(0.14f)); g.drawText(ss[i],(int)mx+17,(int)my+38,230,14,Justification::left); }
        g.setFont(font(10,true).withExtraKerningFactor(0.10f)); g.setColour(ink);
        { float mx=(float)L::MX[0], my=(float)L::MY; g.setColour(dim); g.drawText("CORTE GRAVE",(int)mx+10,(int)my+530,70,20,Justification::left); g.drawText("CORTE AGUDO",(int)mx+232,(int)my+530,70,20,Justification::left); }
        { float mx=(float)L::MX[1], my=(float)L::MY;
          g.setColour(Colour(0xfff1f8fd)); g.fillRoundedRectangle(mx+14,my+228,278,138,10); g.setColour(Colour(0xffbfe3f5)); g.drawRoundedRectangle(mx+14.5f,my+228.5f,277,137,10,1.5f);
          Rectangle<float> hb(mx+22,my+236,262,20); g.setGradientFill(ColourGradient(Colour(0xff6ad2f5),0,hb.getY(),Colour(0xff2fa5df),0,hb.getBottom(),false)); g.fillRoundedRectangle(hb,6);
          g.setColour(Colours::white); g.setFont(font(11,true).withExtraKerningFactor(0.16f)); g.drawText("Z TAPE - COLOR",hb.withTrimmedRight(40).toNearestInt(),Justification::centred);
          for(auto r:{Rectangle<float>(mx+14,my+378,126,126),Rectangle<float>(mx+150,my+378,142,126)}){ g.setColour(Colour(0xfff5f7fa)); g.fillRoundedRectangle(r,10); g.setColour(line); g.drawRoundedRectangle(r.reduced(0.5f),10,1.f); }
          g.setColour(ink); g.setFont(font(10,true).withExtraKerningFactor(0.12f)); g.drawText("GATE",(int)mx+170,(int)my+384,40,14,Justification::centred); g.drawText("DS",(int)mx+234,(int)my+384,40,14,Justification::centred);
          g.setFont(font(12)); g.setColour(dim); g.drawText("Limitar",(int)mx+14,(int)my+520,52,20,Justification::left); }
        { float mx=(float)L::MX[2], my=(float)L::MY; g.setColour(ink); g.setFont(font(11,true).withExtraKerningFactor(0.12f)); g.drawText("REVERB",(int)mx+16,(int)my+60,120,18,Justification::left); g.drawText("DELAY",(int)mx+16,(int)my+284,120,18,Justification::left);
          g.setColour(dim); g.setFont(font(12)); g.drawText("Tiempo",(int)mx+14,(int)my+496,56,24,Justification::left); }
        { float mx=(float)L::MX[3], my=(float)L::MY; g.setColour(ink); g.setFont(font(11,true).withExtraKerningFactor(0.12f)); g.drawText("SIMPLE",(int)mx+16,(int)my+60,120,18,Justification::left); g.drawText("MULTI FX",(int)mx+16,(int)my+284,120,18,Justification::left); }
        cardBox(g,{12,876,1256,64},12);
        g.setColour(ink); g.setFont(title(30)); g.drawText("FX SALT 2",30,880,220,34,Justification::left); g.setColour(dim); g.setFont(font(11,true)); g.drawText("9keey stu",32,914,200,16,Justification::left); }
};

struct KS { P id; const char* name; float cx,cy,dia; int skin,on,grp,cm; bool val; }; // on: parametro que lo activa (-1 ninguno); grp 1 tune 2 armonia; cm 0 caption debajo, 1 a la derecha, 2 sin caption

struct PresetEntry { String name; File file; int style; };

struct Panelboard : Component {
    Proc& proc;
    Backdrop back; KeysPanel kp; Keys keys; EqGraph eq; CutBar cut;
    Seg pretype,axfreq,vmode,tabs,cmode,smode,dsfreq,hmmode;
    Preview rvp,dlp,flp,mfp;
    Led ledVox,ledDyn,ledSpace,ledFlav;
    ComboBox key,scale,sync;
    Slider reduction,ratio,gate,lim,dlms;
    TextButton nameBtn,saveBtn,asstBtn,flSave,flReset;
    ArrowButton prevBtn{"prev",0.5f,ui::dim}, nextBtn{"next",0.0f,ui::dim};
    Assistant assistant;
    OwnedArray<Slider> knobs; std::vector<KS> ks; OwnedArray<ToggleButton> toggles;
    OwnedArray<AudioProcessorValueTreeState::SliderAttachment> sa; OwnedArray<AudioProcessorValueTreeState::ButtonAttachment> ba;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> ka,ca,sya; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> ratioAt,gateAt,limAt,dlmsAt;
    std::unique_ptr<ParameterAttachment> thr;
    ToggleButton *tuneOn=nullptr,*hmOn=nullptr,*lowlat=nullptr;
    int tab=0; float shownCents=0, meterDb=-60, holdDb=-60, shownGr=0, shownDs=0; int holdTicks=0; String lastPreset;

    Panelboard(Proc& p):proc(p),keys(p),eq(p),cut(p.state),
        pretype(&p.state,PRE_TYPE,{"T610","B73","A512","AV250","G76","S737"},ui::blue),
        axfreq(&p.state,AX_FREQ,{"2.5","5","10","20","40"},Colour(0xff8c95a0)),
        vmode(&p.state,VMODE,{"LEAD","DUBS"},ui::ink), tabs(nullptr,-1,ui::sarr({"ZTUNE",ui::tr("ARMONÍA")}),ui::ink),
        cmode(&p.state,CMODE,{"Z","PUNCH","CLEAN"},ui::ink,{1,2,0}),
        smode(&p.state,SMODE,ui::sarr({"Cinta",ui::tr("Válvula"),"Transistor"}),ui::blue2),
        dsfreq(&p.state,DS_FREQ,{"3k","4.5k","6k","8k"},ui::ink),
        hmmode(&p.state,HM_MODE,{"3 arriba","3 abajo","Quinta","Acorde"},ui::blue2),
        rvp(p,0,RV_TYPE,{"Room","Plate","Hall","Cathedral"},[this]{ return String(roundToInt(proc.get(RV_MIX)*100))+"%"; }),
        dlp(p,1,DL_TYPE,{"Tape","Digital","Analog"},[this]{ return String(roundToInt(proc.get(DL_FB)*100))+"%"; }),
        flp(p,2,FL_MODE,ui::sarr({ui::tr("Teléfono"),"Radio","Sucio","Adleads"}),[]{ return ui::tr("ENVÍO"); }),
        mfp(p,3,MF_MODE,{"Doubler","Chorus","Autopan"},[]{ return ui::tr("ENVÍO"); }),
        assistant(p){
        for(auto* c:std::initializer_list<Component*>{&back,&kp,&keys,&eq,&cut,&pretype,&axfreq,&vmode,&tabs,&cmode,&smode,&dsfreq,&hmmode,&rvp,&dlp,&flp,&mfp,&ledVox,&ledDyn,&ledSpace,&ledFlav,
                                                      &key,&scale,&sync,&reduction,&ratio,&gate,&lim,&dlms,&nameBtn,&saveBtn,&asstBtn,&flSave,&flReset,&prevBtn,&nextBtn}) addAndMakeVisible(c);
        using R=Rectangle<int>; const int MY=L::MY; auto mx=[](int i){ return L::MX[i]; };
        back.setBounds(0,0,L::W,L::H); kp.setBounds(456,98,368,142); keys.setBounds(466,108,348,86); eq.setBounds(mx(0)+10,MY+62,286,170); cut.setBounds(mx(0)+80,MY+528,150,24);
        pretype.setBounds(16,252,248,20); axfreq.setBounds(1034,252,182,20); for(auto* s:{&pretype,&axfreq}){ s->gap=2; s->fs=10.5f; }
        vmode.setBounds(316,8,136,26); vmode.gap=0; vmode.radius=13; tabs.setBounds(556,44,168,26); tabs.gap=0; tabs.radius=13; tabs.fs=10.5f; vmode.fs=10.5f; tabs.onChange=[this](int t){ setTab(t); };
        cmode.setBounds(mx(1)+30,MY+176,246,22); cmode.radius=11; cmode.fs=10.5f; smode.setBounds(mx(1)+40,MY+346,226,16); smode.fs=9.5f; smode.radius=8; smode.gap=2;
        dsfreq.setBounds(mx(1)+20,MY+478,114,18); dsfreq.gap=2; dsfreq.fs=9.5f; dsfreq.radius=6; hmmode.setBounds(470,118,340,30); hmmode.fs=12; hmmode.radius=8;
        rvp.setBounds(mx(2)+12,MY+84,282,108); dlp.setBounds(mx(2)+12,MY+306,282,108); flp.setBounds(mx(3)+12,MY+84,282,108); mfp.setBounds(mx(3)+12,MY+306,282,108);
        for(int i=0;i<4;i++){ Led* l=i==0?&ledVox:i==1?&ledDyn:i==2?&ledSpace:&ledFlav; l->setBounds(mx(i)+L::MW-34,MY+12,24,24); }
        ledVox.onClick=[this]{ float v=proc.get(EQ1_ON)>0.5f?0.f:1.f; proc.set(EQ1_ON,v); proc.set(EQ2_ON,v); proc.set(BRI_ON,v); };
        ledDyn.onClick=[this]{ float v=proc.get(COMP_ON)>0.5f?0.f:1.f; proc.set(COMP_ON,v); proc.set(SAT_ON,v); proc.set(DS_ON,v); };
        ledSpace.onClick=[this]{ float v=(proc.get(RV_ON)>0.5f||proc.get(DL_ON)>0.5f)?0.f:1.f; proc.set(RV_ON,v); proc.set(DL_ON,v); };
        ledFlav.onClick=[this]{ float v=(proc.get(FL_ON)>0.5f||proc.get(MF_ON)>0.5f)?0.f:1.f; proc.set(FL_ON,v); proc.set(MF_ON,v); };

        // ---- botones de la cabecera
        nameBtn.setBounds(512,8,256,26); nameBtn.getProperties().set("fs",15.0); nameBtn.setColour(TextButton::buttonColourId,Colours::transparentBlack);
        prevBtn.setBounds(486,13,16,16); nextBtn.setBounds(778,13,16,16);
        saveBtn.setButtonText("GUARDAR"); saveBtn.setBounds(822,8,100,26); saveBtn.getProperties().set("fs",10.5); saveBtn.setColour(TextButton::buttonColourId,ui::ink); saveBtn.setColour(TextButton::textColourOffId,Colours::white);
        asstBtn.setButtonText("ASISTENTE"); asstBtn.setBounds(570,258,140,32); asstBtn.getProperties().set("fs",12.0); asstBtn.setColour(TextButton::buttonColourId,ui::ink); asstBtn.setColour(TextButton::textColourOffId,Colours::white);
        flSave.setButtonText("GUARDAR"); flSave.setBounds(mx(3)+44,MY+514,100,26); flSave.getProperties().set("fs",10.5); flSave.setColour(TextButton::buttonColourId,ui::ink); flSave.setColour(TextButton::textColourOffId,Colours::white);
        flReset.setButtonText("RESET FX"); flReset.setBounds(mx(3)+158,MY+514,100,26); flReset.getProperties().set("fs",10.5); flReset.getProperties().set("outline",true); flReset.setColour(TextButton::buttonColourId,Colours::transparentBlack);
        prevBtn.onClick=[this]{ stepPreset(-1); }; nextBtn.onClick=[this]{ stepPreset(1); }; nameBtn.onClick=[this]{ showPresets(); };
        saveBtn.onClick=[this]{ askSave(); }; flSave.onClick=saveBtn.onClick;
        asstBtn.onClick=[this]{ assistant.setVisible(!assistant.isVisible()); };
        flReset.onClick=[this]{ for(auto i:{FL_ON,FL_MODE,FL_MIX,FL_WIDTH,FL_VEL,MF_ON,MF_MODE,MF_MIX,MF_DEPTH,MF_WIDTH}){ auto* q=proc.state.getParameter(defs[i].id); q->beginChangeGesture(); q->setValueNotifyingHost(q->getDefaultValue()); q->endChangeGesture(); } };

        // ---- selector de tono/escala, sync del delay
        key.setBounds(500,205,46,22); scale.setBounds(596,205,92,22); for(auto* c:{&key,&scale}) c->getProperties().set("flat",true);
        key.addItemList({"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},1);
        scale.addItemList(ui::sarr({ui::tr("Cromática"),"Mayor","Menor"}),1);
        ka=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,"key",key); ca=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,"scale",scale);
        sync.setBounds(mx(2)+70,MY+494,72,26); sync.addItemList({"Libre","1/2","1/4","1/4.","1/8","1/8.","1/16","1/4T","1/8T"},1);
        sya=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,"dl_sync",sync);

        // ---- perillas
        const float cE=(float)mx(0), cD=(float)mx(1), cS=(float)mx(2), cF=(float)mx(3), y=(float)MY;
        ks={ {PRE_DRIVE,"Preamp",140,134,150,3,PRE_ON,0,2,false},{AX_AMT,"Aire",1140,134,150,3,AX_ON,0,2,false},
             {SPEED,"Afinación",346,152,56,0,TUNE_ON,1,0,true},{HUMAN,"Humanizar",420,152,56,0,TUNE_ON,1,0,true},{FLEX,"Flex",860,152,56,0,TUNE_ON,1,0,true},{VIB,"Vibrato",934,152,56,0,TUNE_ON,1,0,true},
             {HM_MIX,"Mezcla",640,200,56,0,HM_ON,2,0,true},
             {BODY,"Cuerpo",cE+90,y+276,56,0,EQ2_ON,0,0,false},{MUD,"Barro",cE+216,y+276,56,0,EQ1_ON,0,0,false},{MID,"Medios",cE+90,y+358,56,0,EQ2_ON,0,0,false},
             {PRES,"Presencia",cE+216,y+358,56,0,EQ1_ON,0,0,false},{BRIGHT,"Brillo",cE+90,y+440,56,0,BRI_ON,0,0,false},{AIR,"Aire",cE+216,y+440,56,0,EQ2_ON,0,0,false},
             {MAKEUP,"Ganancia",cD+258,y+104,56,0,COMP_ON,0,0,false},
             {DRIVE,"Cinta",cD+88,y+296,60,2,SAT_ON,0,0,false},{TCOLOR,"Color",cD+218,y+296,60,2,SAT_ON,0,0,false},{DS_AMT,"De-ess",cD+77,y+432,46,0,DS_ON,0,0,false},
             {RV_MIX,"Envío",cS+47,y+226,44,0,RV_ON,0,0,false},{RV_SIZE,"Cola",cS+118,y+226,44,0,RV_ON,0,0,false},{RV_TONE,"Tono",cS+188,y+226,44,0,RV_ON,0,0,false},{RV_DUCK,"Duck",cS+259,y+226,44,0,RV_ON,0,0,false},
             {DL_MIX,"Envío",cS+47,y+448,44,0,DL_ON,0,0,false},{DL_FB,"Repet.",cS+118,y+448,44,0,DL_ON,0,0,false},{DL_FILT,"Filtro",cS+188,y+448,44,0,DL_ON,0,0,false},{DL_DUCK,"Duck",cS+259,y+448,44,0,DL_ON,0,0,false},
             {FL_WIDTH,"Ancho",cF+59,y+226,48,0,FL_ON,0,0,false},{FL_VEL,"Vel.",cF+153,y+226,48,0,FL_ON,0,0,false},{FL_MIX,"Mezcla",cF+247,y+226,48,0,FL_ON,0,0,false},
             {MF_WIDTH,"Ancho",cF+59,y+448,48,0,MF_ON,0,0,false},{MF_DEPTH,"Apert.",cF+153,y+448,48,0,MF_ON,0,0,false},{MF_MIX,"Mezcla",cF+247,y+448,48,0,MF_ON,0,0,false},
             {TUNE_AMT,"Corrección",320,908,40,0,TUNE_ON,0,1,true},{SOOTHE_AMT,"Suavizador",535,908,40,0,SOOTHE_ON,0,1,true},{WIDTH,"Anchura",750,908,40,0,ST_ON,0,1,true},{OUT,"Salida",965,908,40,0,-1,0,1,true} };
        for(auto& k:ks){ auto* s=knobs.add(new Slider(Slider::RotaryHorizontalVerticalDrag,Slider::NoTextBox));
            s->getProperties().set("skin",k.skin); s->setColour(Slider::rotarySliderFillColourId,ui::blue); s->setTitle(ui::tr(k.name));
            if(k.id==PRE_DRIVE){ s->getProperties().set("glyph",1); s->getProperties().set("cap","TUBE"); }
            if(k.id==AX_AMT){ s->getProperties().set("glyph",2); s->getProperties().set("cap","AIR"); }
            addAndMakeVisible(s); s->setBounds(roundToInt(k.cx-k.dia*0.5f),roundToInt(k.cy-k.dia*0.5f),roundToInt(k.dia),roundToInt(k.dia));
            sa.add(new AudioProcessorValueTreeState::SliderAttachment(proc.state,defs[k.id].id,*s)); }
        // compresor: la rueda "Pico" es el umbral al reves (mas giro = mas compresion)
        reduction.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); reduction.setTextBoxStyle(Slider::NoTextBox,false,0,0); reduction.setColour(Slider::rotarySliderFillColourId,ui::blue);
        reduction.setBounds(mx(1)+20,MY+76,56,56); addAndMakeVisible(reduction); reduction.setTitle("Pico");
        reduction.setRange(0,48,0.01); reduction.setDoubleClickReturnValue(true,20);
        thr=std::make_unique<ParameterAttachment>(*proc.state.getParameter("thr"),[this](float v){ reduction.setValue(-v,dontSendNotification); }); thr->sendInitialUpdate();
        reduction.onDragStart=[this]{ thr->beginGesture(); }; reduction.onDragEnd=[this]{ thr->endGesture(); };
        reduction.onValueChange=[this]{ thr->setValueAsPartOfGesture(-(float)reduction.getValue()); };
        auto hs=[&](Slider& s,const char* pid,std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>& at,Slider::SliderStyle st,Rectangle<int> b){
            s.setSliderStyle(st); s.setTextBoxStyle(Slider::NoTextBox,false,0,0); s.setColour(Slider::thumbColourId,ui::blue); s.setBounds(b); at=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.state,pid,s); };
        hs(ratio,"ratio",ratioAt,Slider::LinearHorizontal,R(mx(1)+72,MY+202,150,16)); hs(gate,"gate",gateAt,Slider::LinearVertical,R(mx(1)+172,MY+404,24,86));
        hs(lim,"lim",limAt,Slider::LinearHorizontal,R(mx(1)+72,MY+520,160,20)); hs(dlms,"dl_time",dlmsAt,Slider::LinearHorizontal,R(mx(2)+14,MY+530,220,18));
        ratio.setTitle("Ratio"); gate.setTitle("Gate"); lim.setTitle("Limitar"); dlms.setTitle("Delay ms");

        // ---- interruptores
        auto tg=[&](P id,R b,int kind,const String& text=String()){ auto* t=toggles.add(new ToggleButton(text)); t->getProperties().set("kind",kind); addAndMakeVisible(t); t->setBounds(b);
            ba.add(new AudioProcessorValueTreeState::ButtonAttachment(proc.state,defs[id].id,*t)); t->setTitle(ui::tr(defs[id].name)); return t; };
        tuneOn=tg(TUNE_ON,R(792,47,36,20),0); hmOn=tg(HM_ON,R(792,47,36,20),0); lowlat=tg(LOWLAT,R(750,205,66,22),1,"LOW LAT");
        tg(LST_PRE,R(196,52,24,24),2); tg(LST_AIR,R(1196,52,24,24),2);
        tg(RV_ON,R(mx(2)+256,MY+58,36,20),0); tg(DL_ON,R(mx(2)+256,MY+282,36,20),0); tg(DL_PP,R(mx(2)+194,MY+494,100,26),1,"PING-PONG");
        tg(FL_ON,R(mx(3)+256,MY+58,36,20),0); tg(MF_ON,R(mx(3)+256,MY+282,36,20),0);
        tg(SAT_ON,R(mx(1)+246,MY+237,34,18),0); tg(LST_DS,R(mx(1)+65,MY+384,24,24),2); tg(SOOTHE_ON,R(660,899,36,20),0);
        key.setTitle("Tono"); scale.setTitle("Escala"); nameBtn.setTitle("Preset"); asstBtn.setTitle("Asistente");

        addAndMakeVisible(assistant); assistant.setBounds(300,38,680,150);
        setSize(L::W,L::H); setTab(0); refresh(); }

    // ---------- presets
    static File presetDir(){ auto d=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("9keey stu").getChildFile("FX-SALT"); d.createDirectory(); return d; }
    std::vector<PresetEntry> presets(){ std::vector<PresetEntry> v; auto files=presetDir().findChildFiles(File::findFiles,false,"*.xml");
        std::sort(files.begin(),files.end(),[](const File& a,const File& b){ return a.getFileName()<b.getFileName(); });
        for(auto& f:files) v.push_back({f.getFileNameWithoutExtension(),f,-1});
        for(int i=0;i<(int)styles.size();i++) v.push_back({String(styles[(size_t)i].name),File(),i}); return v; }
    void loadPreset(const PresetEntry& e){
        if(e.style>=0){ proc.applyStyle(styles[(size_t)e.style]); return; }
        if(auto xml=XmlDocument::parse(e.file)){ if(xml->getTagName()==proc.state.state.getType().toString()){
            proc.state.replaceState(ValueTree::fromXml(*xml)); proc.current=-1; proc.state.state.setProperty("preset",e.name,nullptr); proc.clearListen(); } } }
    void stepPreset(int d){ auto list=presets(); int n=(int)list.size(); if(n==0) return; String cur=proc.presetName(); int i=-1;
        for(int k=0;k<n;k++) if(list[(size_t)k].name==cur) i=k; i=i<0?(d>0?0:n-1):(i+d+n)%n; loadPreset(list[(size_t)i]); }
    void showPresets(){ auto list=presets(); PopupMenu m, art; String cur=proc.presetName(); bool any=false;
        m.addItem(1,ui::tr("Init (valores por defecto)"));
        for(int i=0;i<(int)list.size();i++){ auto& e=list[(size_t)i];
            if(e.style<0){ if(!any){ m.addSeparator(); m.addSectionHeader(ui::tr("Mis presets")); any=true; } m.addItem(100+i,e.name,true,e.name==cur); }
            else art.addItem(100+i,e.name,true,e.name==cur); }
        m.addSeparator(); m.addSubMenu(ui::tr("Artistas"),art);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(&nameBtn),[this,list](int r){
            if(r==1){ for(int i=0;i<NUM;i++){ auto* q=proc.state.getParameter(defs[i].id); q->beginChangeGesture(); q->setValueNotifyingHost(q->getDefaultValue()); q->endChangeGesture(); }
                proc.current=-1; proc.state.state.setProperty("preset","Init",nullptr); }
            else if(r>=100 && r-100<(int)list.size()) loadPreset(list[(size_t)(r-100)]); }); }
    void savePreset(const String& name){ proc.clearListen(); proc.state.state.setProperty("preset",name,nullptr);
        auto f=presetDir().getChildFile(File::createLegalFileName(name)+".xml"); if(auto xml=proc.state.copyState().createXml()) xml->writeTo(f); }
    void askSave(){ auto* w=new AlertWindow(ui::tr("Guardar preset"),ui::tr("Nombre del preset:"),MessageBoxIconType::NoIcon,this);
        String cur=proc.presetName(); w->addTextEditor("name",cur=="Init"?String():cur,String());
        w->addButton(ui::tr("Guardar"),1,KeyPress(KeyPress::returnKey)); w->addButton(ui::tr("Cancelar"),0,KeyPress(KeyPress::escapeKey));
        w->enterModalState(true,ModalCallbackFunction::create([this,w](int r){ if(r==1){ auto n=w->getTextEditorContents("name").trim(); if(n.isNotEmpty()) savePreset(n); } }),true); }

    // ---------- pestanas ZTUNE / ARMONIA
    void setTab(int t){ tab=t; tabs.set(t); bool tune=t==0;
        for(size_t i=0;i<ks.size();i++) if(ks[i].grp==1) knobs[(int)i]->setVisible(tune); else if(ks[i].grp==2 && ks[i].id==HM_MIX) knobs[(int)i]->setVisible(!tune);
        for(auto* c:std::initializer_list<Component*>{&kp,&keys,&key,&scale,lowlat,tuneOn}) c->setVisible(tune);
        hmmode.setVisible(!tune); hmOn->setVisible(!tune); repaint(); }

    static String fmt(P id,double v){
        switch(id){ case SPEED: return String(roundToInt(v))+" ms";
            case BODY: case MUD: case MID: case PRES: case BRIGHT: case AIR: case MAKEUP: case OUT: return String(v>0.04?"+":"")+String(std::abs(v)<0.05?0.0:v,1)+" dB";
            case RV_TONE: return (v>0.005?"+":"")+String(roundToInt(v*100))+"%";
            default: return String(roundToInt(v*100))+"%"; } }

    void refresh(){
        for(size_t i=0;i<ks.size();i++){ auto& k=ks[i]; knobs[(int)i]->setAlpha((k.on<0||proc.get((P)k.on)>0.5f)?1.f:0.4f); }
        bool comp=proc.get(COMP_ON)>0.5f; reduction.setAlpha(comp?1.f:0.4f); cmode.setAlpha(comp?1.f:0.5f); smode.setAlpha(proc.get(SAT_ON)>0.5f?1.f:0.5f);
        rvp.setAlpha(proc.get(RV_ON)>0.5f?1.f:0.45f); dlp.setAlpha(proc.get(DL_ON)>0.5f?1.f:0.45f); flp.setAlpha(proc.get(FL_ON)>0.5f?1.f:0.45f); mfp.setAlpha(proc.get(MF_ON)>0.5f?1.f:0.45f);
        ledVox.on=proc.get(EQ1_ON)>0.5f; ledDyn.on=comp; ledSpace.on=proc.get(RV_ON)>0.5f||proc.get(DL_ON)>0.5f; ledFlav.on=proc.get(FL_ON)>0.5f||proc.get(MF_ON)>0.5f;
        for(auto* l:{&ledVox,&ledDyn,&ledSpace,&ledFlav}) l->repaint();
        ratio.setVisible(proc.get(CMODE)<0.5f); dlms.setVisible(proc.get(DL_SYNC)<0.5f);
        String pn=proc.presetName(); if(pn!=lastPreset){ lastPreset=pn; nameBtn.setButtonText(pn); } }

    void tick(){
        assistant.tick();
        meterDb=Decibels::gainToDecibels(proc.chain.level,-60.f);
        if(meterDb>=holdDb){ holdDb=meterDb; holdTicks=36; } else if(--holdTicks<0) holdDb=jmax(meterDb,holdDb-1.0f);
        shownGr+=((proc.get(COMP_ON)>0.5f?proc.chain.gr:0)-shownGr)*0.4f; shownDs+=((proc.get(DS_ON)>0.5f?proc.chain.dess:0)-shownDs)*0.4f;
        float f=proc.chain.f0; keys.sung=-1;
        if(f>0 && proc.get(TUNE_ON)>0.5f) keys.sung=((roundToInt(69+12*std::log2(proc.chain.target(f)/440))%12)+12)%12;
        double now=Time::getMillisecondCounterHiRes()*0.001; for(auto* pv:{&rvp,&dlp,&flp,&mfp}){ pv->t=now; pv->repaint(); }
        if(tab==0) keys.repaint(); eq.analyse(); eq.repaint(); refresh(); repaint(); }

    // ---------- elementos dinamicos por encima de los componentes
    void drawVu(Graphics& g,Rectangle<float> r){
        using namespace ui; const Colour ik(0xff16222d); float sc=r.getWidth()/200.f;
        g.setColour(Colour(0xff05070a)); g.fillRoundedRectangle(r.expanded(4),8);
        g.setGradientFill(ColourGradient(Colour(0xfffff6d8),r.getCentreX(),r.getY(),Colour(0xfff1dca4),r.getCentreX(),r.getBottom(),false)); g.fillRoundedRectangle(r,3);
        Graphics::ScopedSaveState ss(g); g.reduceClipRegion(r.toNearestInt());
        float cx=r.getCentreX(), cy=r.getBottom()+10*sc;
        auto ang=[](float db){ return 0.72f-jlimit(0.f,20.f,db)/20.f*1.44f; };
        g.setFont(font(11*sc+1,true));
        for(int db:{0,3,5,7,10,15,20}){ float a=ang((float)db); g.setColour(db>=10?Colour(0xffc43d2e):ik);
            g.drawLine(cx+std::sin(a)*80*sc,cy-std::cos(a)*80*sc,cx+std::sin(a)*88*sc,cy-std::cos(a)*88*sc,1.4f);
            g.drawText(String(db),(int)(cx+std::sin(a)*98*sc)-10,(int)(cy-std::cos(a)*98*sc)-6,20,12,Justification::centred); }
        g.setColour(ik); g.setFont(font(9,true)); g.drawText("VU",(int)cx-20,(int)(r.getBottom()-22),40,12,Justification::centred);
        float a=ang(shownGr); g.setColour(Colour(0xffa32a1d)); g.drawLine(cx+std::sin(a)*26*sc,cy-std::cos(a)*26*sc,cx+std::sin(a)*92*sc,cy-std::cos(a)*92*sc,1.8f); }

    void paintOverChildren(Graphics& g) override {
        using namespace ui; bool asst=assistant.isVisible();
        // captions y valores de las perillas
        for(size_t i=0;i<ks.size();i++){ auto& k=ks[i]; auto* s=knobs[(int)i]; if(!s->isVisible()) continue;
            if(asst && assistant.getBounds().contains(Point<int>((int)k.cx,(int)k.cy))) continue;
            double v=s->getValue(); bool hover=s->isMouseOverOrDragging(true);
            if(k.skin==3){ g.setColour(ink); g.setFont(font(26,true)); g.drawText(String(v*10,1),(int)k.cx-50,212,100,32,Justification::centred); continue; }
            if(k.cm==1){ g.setColour(ink); g.setFont(font(12,true)); g.drawText(tr(k.name),(int)k.cx+26,(int)k.cy-16,100,16,Justification::left); g.setColour(dim); g.setFont(font(11)); g.drawText(fmt(k.id,v),(int)k.cx+26,(int)k.cy,100,16,Justification::left); continue; }
            g.setColour(hover&&!k.val?blue2:ink.withAlpha(0.85f)); g.setFont(font(12,hover&&!k.val));
            g.drawText(hover&&!k.val?fmt(k.id,v):tr(k.name),roundToInt(k.cx-60),roundToInt(k.cy+k.dia*0.5f+2),120,16,Justification::centred);
            if(k.val){ g.setColour(dim); g.setFont(font(11)); g.drawText(String(k.id==SPEED?String(roundToInt(v)):String(roundToInt(v*100))),roundToInt(k.cx-40),roundToInt(k.cy+k.dia*0.5f+18),80,14,Justification::centred); } }
        { auto b=reduction.getBounds(); bool hover=reduction.isMouseOverOrDragging(true); g.setColour(hover?blue2:ink.withAlpha(0.85f)); g.setFont(font(12,hover));
          g.drawText(hover?String(roundToInt(reduction.getValue()/48*100))+"%":String("Pico"),b.getX()-20,b.getBottom()+2,b.getWidth()+40,16,Justification::centred); }
        // preamp / aire
        { g.setColour(dim); g.setFont(font(12)); static const char* pc[6]={"warm · vintage tube","thick · transformer","punchy · forward","clean · hi-fi","gritty · fast FET","clean · modern air"};
          g.drawText(tr(pc[jlimit(0,5,(int)proc.get(PRE_TYPE))]),20,278,240,18,Justification::centred); }
        // tuner / armonia
        if(!asst && tab==0){ static const char* nn[12]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}; float f=proc.chain.f0; bool on=proc.get(TUNE_ON)>0.5f, has=on&&f>0; String t=tr("—"); Colour c=dim;
            if(has){ float m=69+12*std::log2(f/440); int n=roundToInt(m); float cents=(m-n)*100; shownCents+=(cents-shownCents)*0.35f; int ct=roundToInt(shownCents);
                t=String(nn[((n%12)+12)%12])+"  "+(ct>0?"+":"")+String(ct); c=std::abs(shownCents)<8?Colour(0xff0d9a52):amber; }
            g.setColour(c); g.setFont(font(11,true)); g.drawText(t,690,205,58,22,Justification::centred); }
        if(!asst && tab==1){ g.setColour(dim); g.setFont(font(12)); g.drawText(tr("Añade voces de coro sobre la nota afinada"),456,160,368,18,Justification::centred); }
        // modulo dinamica
        { float mx=(float)L::MX[1], my=(float)L::MY; drawVu(g,{mx+85,my+66,136,76});
          g.setColour(Colour(0xff252d38)); g.fillRoundedRectangle(mx+246,my+406,16,82,5); g.setColour(blue); g.fillRoundedRectangle(mx+246,my+406,16,82*jlimit(0.f,1.f,shownDs*3.f),5);
          g.setColour(dim); g.setFont(font(11)); g.drawText(String(roundToInt(lim.getValue()*9))+" dB",(int)mx+236,(int)my+520,56,20,Justification::right);
          if(ratio.isVisible()){ g.setColour(dim); g.setFont(font(11)); g.drawText("Ratio",(int)mx+30,(int)my+202,40,16,Justification::left); g.setColour(ink); g.drawText(String(ratio.getValue(),1)+":1",(int)mx+228,(int)my+202,60,16,Justification::left); }
          g.setColour(gate.getValue()>-79.5?blue2:dim); g.setFont(font(9,true)); g.drawText(gate.getValue()>-79.5?String(roundToInt(gate.getValue())):String("off"),(int)mx+160,(int)my+490,60,12,Justification::centred); }
        { float mx=(float)L::MX[2], my=(float)L::MY; if(dlms.isVisible()){ g.setColour(dim); g.setFont(font(11)); g.drawText(String(roundToInt(dlms.getValue()))+" ms",(int)mx+240,(int)my+530,52,18,Justification::right); } }
        // icono del asistente
        { g.setColour(Colours::white); for(int i=0;i<5;i++){ float h=(i==2?14.f:i%2?6.f:10.f); g.fillRoundedRectangle(586.f+i*4.f,274.f-h*0.5f,2.2f,h,1.1f); } }
        // medidor de salida
        { const int N=28; int lit=roundToInt(jlimit(0.f,1.f,(meterDb+60)/60)*N), hold=roundToInt(jlimit(0.f,1.f,(holdDb+60)/60)*N)-1;
          for(int i=0;i<N;i++){ float db=-60+60.f*(i+1)/N; Colour c=db>-3?Colour(0xffe5364a):db>-12?amber:blue; g.setColour(i<lit||(i==hold&&holdDb>-59)?c:line); g.fillRoundedRectangle(1100.f+i*5.f,904.f,3.6f,16.f,1.5f); }
          g.setColour(meterDb>-1?Colour(0xffe5364a):ink); g.setFont(font(11,true)); g.drawText(holdDb>-59?String(holdDb,1)+" dB":String("-inf"),1100,884,140,14,Justification::right); } }
};

struct Editor : AudioProcessorEditor, Timer {
    Look look; Panelboard board;
    Editor(Proc& p):AudioProcessorEditor(p),board(p){
        setLookAndFeel(&look); addAndMakeVisible(board); board.sendLookAndFeelChange();
        setResizable(true,true); setResizeLimits(900,666,2560,1896);
        getConstrainer()->setFixedAspectRatio((double)L::W/L::H);
        setSize(1100,roundToInt(1100.0*L::H/L::W)); startTimerHz(24); }
    ~Editor() override { stopTimer(); setLookAndFeel(nullptr); }
    void resized() override { board.setTransform(AffineTransform::scale(getWidth()/(float)L::W)); }
    void paint(Graphics& g) override { g.fillAll(ui::bg); }
    void timerCallback() override { board.tick(); }
};
