// SPDX-License-Identifier: GPL-2.0-or-later
// Native views of the original Gran Turismo telemetry and Persona 3 Analyze screen.
static bool gtShowMap=true,gtGameLook=true;
static void GtSprite(Canvas &ui,const PortraitSprite &sprite,int x,int y,int w,int h){
    if(!sprite.image || !sprite.bounds.w || !sprite.bounds.h)return;
    const auto &r=sprite.bounds;float scale=std::min(float(w)/r.w,float(h)/r.h);
    int iw=r.w*scale,ih=r.h*scale;ui.Blit(sprite.image.get(),r,x+(w-iw)/2,y+(h-ih)/2,iw,ih);
}
static void GtGameGauges(Canvas &ui,const PanelData &p,const GtData &g,int right){
    auto *font=s.gtAssets.Find("RaceFonts.png");if(!font)return;
    int x=24,w=right-x,cx=x+w/2;
    ui.Rounded(x,24,w,396,12,Rgb(0x171e27));
    GtSprite(ui,s.gtAssets.car,x+18,36,w-36,103);
    Text(ui,p.carName,x+10,143,w-20,17,bright,1);
    auto digits=std::to_string(std::max(0,int(std::lround(g.speed))));
    int h=std::min(57,int(w*.19f)),end=cx+int(h*1.35f),left=end-int(h*(.86f*digits.size()+.14f));
    for(char c:digits){int n=c-'0';ui.Blit(font,{(n%5)*26,(n/5)*26,26,25},left,211,h,h);left+=int(.86f*h);}
    if(auto *km=s.gtAssets.Find("race_kmh.png"))ui.Blit(km,{0,0,km->w,km->h},end+4,211+h-h*.30,h*.30*km->w/km->h,h*.30);
    int gear=g.gear>='0' && g.gear<='9'?g.gear-'0':g.gear=='D'?10:g.gear=='N'?11:g.gear=='R'?12:-1;
    int box=int(h*.8f),gx=std::max(x+12,cx-int(h*1.45f)-box);
    ui.Rounded(gx,212,box,box,5,Rgb(0xd9e2ec));ui.Rounded(gx+2,214,box-4,box-4,4,Rgb(0x0b0f14));
    if(gear>=0)ui.Blit(font,{(gear%9)*14,gear<9?52:72,14,19},gx+box/4,212+box/8,box/2,3*box/4);
    int maxRpm=std::clamp(int(g.limit?g.limit:9000),1000,30000),segments=maxRpm/250,bw=w-30;
    for(int k=0;k<segments;++k){
        float rpm=(k+.5f)*250;
        auto color=g.redline && rpm>=g.redline?(rpm<=g.rpm?0xfa3f48:0x733a44):(rpm<=g.rpm?0xf8f8f8:0x374555);
        int start=(bw*k)/segments,finish=(bw*(k+1))/segments;
        ui.Rect(x+15+start,293,std::max(1,finish-start-2),24,Rgb(color));
        if(k%4==0){int n=(k/4)%10;ui.Blit(font,{132+(n%5)*12,(n/5)*18,12,18},x+12+start,274,9,14);}
    }
}
// The dial changes colour and sweep every update. Its shape only changes
// when toggling the map. Retain the original angular test for each ring pixel.
class GtArcGeometry {
    struct Pixel { int x,y; float angle; };
    std::vector<Pixel> ring;
    float lastX=0,lastY=0,lastRadius=0,lastStroke=0;
public:
    void draw(Canvas &ui,float cx,float cy,float rr,float stroke,float lo,float hi,Color col) {
        if(hi<=lo)return;
        if(cx!=lastX || cy!=lastY || rr!=lastRadius || stroke!=lastStroke) {
            ring.clear();
            lastX=cx;lastY=cy;lastRadius=rr;lastStroke=stroke;
            const float inner=(rr-stroke*.5f)*(rr-stroke*.5f);
            const float outer=(rr+stroke*.5f)*(rr+stroke*.5f);
            for(int y=int(cy-rr-stroke);y<=cy+rr+stroke;++y) {
                for(int x=int(cx-rr-stroke);x<=cx+rr+stroke+1;++x) {
                    const float dx=x-cx,dy=y-cy,d=dx*dx+dy*dy;
                    if(d<inner || d>outer)continue;
                    float a=std::atan2(dy,dx)*57.29578f-157.5f;
                    if(a<0)a+=360;
                    if(a<=225)ring.push_back({x,y,a});
                }
            }
        }
        int first=-1,last=-1,row=-1;
        for(const auto &p:ring) {
            if(!(p.angle>=lo && p.angle<=hi))continue;
            if(row!=p.y || p.x!=last+1) {
                if(first>=0)ui.Rect(first,row,last-first+1,1,col);
                first=p.x;
                row=p.y;
            }
            last=p.x;
        }
        if(first>=0)ui.Rect(first,row,last-first+1,1,col);
    }
};

static void GtPanel(Canvas &ui,const PanelData &p){
	auto bg=Rgb(0x0d1117),surface=Rgb(0x1c2430),dim=Rgb(0x8b98a5),ink=Rgb(0xe6edf3);
	ui.Rect(0,0,640,480,bg);
	ui.Rounded(550,432,78,36,14,surface);
	Text(ui,gtShowMap?"Hide map":"Show map",550,441,78,13,ink,1);
	bool hasHud=s.gtAssets.Find("RaceFonts.png")!=nullptr;
    if(hasHud){ui.Rounded(437,432,109,36,14,surface);Text(ui,gtGameLook?"Classic look":"Game look",437,441,109,13,ink,1);}
    if(!p.telemetry && !p.gtCar){Text(ui,"Start a race to see the telemetry",0,226,640,18,dim,1);return;}
	int right=gtShowMap?308:616;float cx=(24+right)*.5f,rad=std::min((right-24)*.5f,(396-65.f)/1.75f),cy=30+rad;
	GtData gt=p.telemetry.value_or(GtData{});float limit=gt.limit?gt.limit:9000;
	float stroke=rad*.11f,rr=rad-stroke;
	auto arc=[&](float lo,float hi,Color col){
        static GtArcGeometry gauge;
        gauge.draw(ui,cx,cy,rr,stroke,lo,hi,col);
	};
	if(gtGameLook && hasHud){GtGameGauges(ui,p,gt,right);}else{
	arc(0,225,surface);
	if(gt.redline && gt.redline<limit)arc(225*gt.redline/limit,225,Rgb(0x613940));
	arc(0,225*std::clamp(gt.rpm/limit,0.f,1.f),gt.redline && gt.rpm>=gt.redline?red:Rgb(0x399beb));
	int ticks=std::clamp(int(limit/1000),1,30);
	for(int i=0;i<=ticks;i++){
		float a=(157.5f+225.f*i/ticks)*.017453293f,r=rad-2.2f*stroke;
		Text(ui,std::to_string(i),cx+std::cos(a)*r-15,cy+std::sin(a)*r-rad*.066f,30,rad*.11f,dim,1);
	}
	if(p.telemetry){
		int gs=rad*.14f,gy=cy-rad*.45f;
		ui.Rounded(cx-gs,gy-gs,gs*2,gs*2,gs*.3f,Rgb(0x2c3a4d));
		Text(ui,std::string(1,gt.gear),cx-gs,gy-gs*.88f,2*gs,gs*1.4f,ink,1);
	}
	Text(ui,p.telemetry?StringFromFormat("%.0f",gt.speed):"--",24,cy-rad*.32f,right-24,rad*.48f,ink,1);
	Text(ui,"km/h",24,cy+rad*.23f,right-24,rad*.13f,dim,1);
	if(p.telemetry){
		int rpm=std::lround(gt.rpm);
		Text(ui,rpm>=1000?StringFromFormat("%d,%03d rpm",rpm/1000,rpm%1000):StringFromFormat("%d rpm",rpm),24,cy+rad*.46f,right-24,rad*.13f,dim,1);
	}
	}
	float half=std::min((right-24)*.5f,rad*1.3f);
	for(int i=0;i<2;++i){
		int y=i?402:374,left=cx-half;
		Text(ui,i?"Brake":"Throttle",left,y,60,14,dim);
		int w=half*2-66;
		ui.Rounded(left+66,y,w,18,9,surface);ui.Rounded(left+66,y,std::lround(w*(i?gt.brake:gt.throttle)),18,9,i?Rgb(0xe04848):gtGameLook && hasHud?Rgb(0x399beb):Rgb(0x4cc38a));
	}
	if(!gtShowMap)return;
	ui.Rounded(332,24,284,396,14,surface);
	bool banner=hasHud && gtGameLook && (s.gtAssets.logo.image || s.gtAssets.photo.image);
    if(banner){GtSprite(ui,s.gtAssets.photo,335,27,278,96);GtSprite(ui,s.gtAssets.logo,352,51,244,48);}
    if(p.trail.size()<2){Text(ui,"Drive to trace the track",340,212,268,14,dim,1);return;}
	float minX=p.trail[0].first,maxX=minX,minZ=p.trail[0].second,maxZ=minZ;
	for(auto [x,z]:p.trail){minX=std::min(x,minX);maxX=std::max(x,maxX);minZ=std::min(z,minZ);maxZ=std::max(z,maxZ);}
	float scale=std::min(248.f/std::max(1.f,maxX-minX),(banner?264.f:360.f)/std::max(1.f,maxZ-minZ));
	auto project=[&](Point v){return Point{474+(v.first-(minX+maxX)/2)*scale,(banner?270:222)+(v.second-(minZ+maxZ)/2)*scale};};
	ui.BeginClip(332,24,284,396);
	for(auto thickness:{6,2}){
		auto last=project(p.trail[0]);
		for(auto v:p.trail){auto pt=project(v);ui.Line(last.first-thickness/2,last.second-thickness/2,pt.first-thickness/2,pt.second-thickness/2,thickness==6?Rgb(0x3a4656):(gtGameLook && hasHud?bright:dim),thickness);last=pt;}
	}
	for(auto other:p.gtRivals){auto pt=project(other);ui.Circle(pt.first,pt.second,4,dim);}
	if(p.gtCar){
		auto pt=project(*p.gtCar);float len=std::hypot(p.direction.first,p.direction.second);
		if(len>.001f && std::isfinite(len)){
			float dx=p.direction.first/len,dy=p.direction.second/len;
			for(int i=-8;i<14;++i){float side=(14-i)*.37f;
				ui.Line(pt.first+i*dx-dy*side,pt.second+i*dy+dx*side,pt.first+i*dx+dy*side,pt.second+i*dy-dx*side,i<-3?red:ink,2);}
		}
	}
	ui.EndClip();
}
static float Ratio(unsigned value,unsigned max){return max?std::min(1.f,float(value)/max):0;}
static void Analyze(Canvas &ui,const PanelData &data){
	Color cyan=Rgb(0x86dafb),dark=Rgb(0x393939),hp=Rgb(0xf2a65c),sp=Rgb(0x8c6cf0);
	ui.Rect(0,0,640,480,Rgb(0x1c1d1f));
	if(data.units.empty()){Text(ui,"Enter a battle to see the party and enemies",0,229,640,14,muted,1);return;}
	auto drawBar=[&](int x,int y,int w,int h,float f,Color color){
		if(w<=0||h<=0)return;ui.Rounded(x-1,y-1,w+2,h+2,2,cyan);ui.Rounded(x,y,w,h,1,Rgb(0x15171a));ui.Rect(x+1,y+1,(w-2)*f,std::max(1,h-2),color);
	};
	int members=std::count_if(data.units.begin(),data.units.end(),[](auto &u){return !u.enemy;});
	int n=data.units.size()-members,partyH=109,ey=0,py=(480-members*partyH-std::max(0,members-1)*8)/2;
	int eh=n?std::min(116,(458-(n-1)*8)/n):116;ey=(480-n*eh-std::max(0,n-1)*8)/2;
	for(auto &u:data.units){
		if(!u.enemy){
			int x=11,y=py,w=173;py+=partyH+8;
			ui.Rounded(x,y,w,partyH,5,dark);ui.Rounded(x,y,w,21,5,cyan);ui.Rect(x,y+11,w,10,cyan);
			Text(ui,u.name,x+7,y+1,w-14,13,dark);
			for(const char *layer:{"outline","face"}){
				if(auto *img=s.analyze.Find(StringFromFormat("%02u-%s",u.portrait,layer)))
					ui.Blit(img,{0,0,img->w,img->h},x+4,y+25,67,67);
			}
			for(int i=0;i<2;++i){
				unsigned v=i?u.sp:u.hp,cap=i?u.maxSP:u.maxHP;
				int sy=y+25+i*40;Text(ui,i?"SP":"HP",x+76,sy,w-84,10,bright);
				Text(ui,StringFromFormat("%u/%u",v,cap),x+76,sy-2,w-84,13,cyan,2);
				drawBar(x+76,sy+17,w-85,7,Ratio(v,cap),i?sp:hp);
			}
		}else{
			int x=196,y=ey,w=433;ey+=eh+8;int top=eh*.44f;
			ui.Rounded(x,y,w,eh,5,dark);ui.Rounded(x,y,84,top,5,cyan);ui.Rounded(x+7,y+5,70,16,8,dark);
			Text(ui,StringFromFormat("LV %u",u.level),x+7,y+5,70,12,cyan,1);
			static constexpr const char *arc[]={"","Fool","Magician","Priestess","Empress","Emperor","Hierophant","Lovers","Chariot","Justice","Hermit","Fortune","Strength","Hanged Man","Death","Temperance","Devil","Tower","Star","Moon","Sun","Judgement","Aeon"};
			if(u.arcana<std::size(arc))Text(ui,arc[u.arcana],x,y+top-16,84,12,dark,1);
			Text(ui,u.name,x+92,y+2,w-100,16,cyan);Text(ui,"HP",x+92,y+top-14,24,9,bright);
			Text(ui,StringFromFormat("%u/%u",u.hp,u.maxHP),x+w-72,y+top-16,64,12,bright,2);
			drawBar(x+114,y+top-11,w-182,5,Ratio(u.hp,u.maxHP),hp);
			ui.Rounded(x+5,y+top+4,w-10,eh-top-9,4,cyan);
			const char *abbr[]={"Sl","St","Pi","Fi","Ic","El","Wi","Al","Li","Da"};
			int col=0;
			for(int k:{0,1,2,3,4,5,6,8,9}){
				int cx=x+10+46*col+23;
				++col;int sz=std::min(33,int((eh-top-9)*.55f));
				if(auto *icons=s.analyze.Find("icons"))ui.Blit(icons,{2+k*17,224,14,14},cx-sz/2,y+top+10,sz,sz);
				else{ui.Rounded(cx-sz/2,y+top+10,sz,sz,4,dark);Text(ui,abbr[k],cx-sz/2,y+top+9+sz*.19f,sz,sz*.45f,cyan,1);}
				unsigned f=u.affinities[k];const char *response=(f&0x200)?"Rpl":(f&0x400)?"Dm":(f&0x100)?"Nul":(f&0x800)?"Wk":(f&0x1000)?"Str":"";
				auto *labels=s.analyze.Find("labels");
				if(labels && response[0]){
					SDL_Rect rect=(f&0x200)?SDL_Rect{97,74,17,14}:(f&0x400)?SDL_Rect{75,74,19,14}:(f&0x100)?SDL_Rect{97,92,17,12}:(f&0x800)?SDL_Rect{54,92,18,12}:SDL_Rect{76,92,17,12};
					ui.Blit(labels,rect,cx-9,y+top+11+sz,18,12);
				}else Text(ui,response,cx-22,y+top+11+sz,44,12,dark,1);
			}
		}
	}
}
