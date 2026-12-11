// SPDX-License-Identifier: GPL-2.0-or-later
// Native second-screen layout from JeanneDArcMod and Persona1Mod.
static constexpr Color Rgb(unsigned n){return {uint8_t(n>>16),uint8_t(n>>8),uint8_t(n)};}
static void Gradient(Canvas &ui,int x,int y,int w,int h,Color a,Color b){
	for(int i=0;i<h;++i){
		float t=float(i)/std::max(1,h-1);
		auto mix=[&](int v,int z){return uint8_t(v+(z-v)*t);};
		ui.Rect(x,y+i,w,1,{mix(a.r,b.r),mix(a.g,b.g),mix(a.b,b.b)});
	}
}
struct UnitMotion {
    unsigned hp=0,sp=0,portrait=0;
    bool seen=false;
    double hit=-10,dead=-10,hpAt=-10,spAt=-10,moveAt=-10;
    float oldHp=0,oldSp=0,fromRow=-1,toRow=-1;
    float Ghost(bool magic,double now)const{
        float t=std::clamp(float((now-(magic?spAt:hpAt)-.15)/.45),0.f,1.f);
        return (magic?sp:hp)+((magic?oldSp:oldHp)-(magic?sp:hp))*(1-t)*(1-t);
    }
    void Sample(const UnitData &u,double now){
        if(!seen || portrait!=u.portrait){
            *this={};seen=true;portrait=u.portrait;hp=u.hp;sp=u.sp;oldHp=hp;oldSp=sp;
        }
        if(u.hp!=hp){
            if(u.hp<hp)hit=now;
            if(!u.hp)dead=now;
            oldHp=Ghost(false,now);hpAt=now;hp=u.hp;
        }
        if(sp!=u.sp){oldSp=Ghost(true,now);spAt=now;sp=u.sp;}
    }
    float Row(double now)const{
        float t=std::clamp(float((now-moveAt)/.4),0.f,1.f);
        return fromRow+(toRow-fromRow)*t*t*(3-2*t);
    }
    float Position(int index,double now){
        if(toRow<0)fromRow=toRow=index;
        if(toRow!=index){fromRow=Row(now);toRow=index;moveAt=now;}
        return Row(now);
    }
    float Shake(double now)const{
        float t=float((now-hit)/.45);
        return t>=0 && t<1?7*std::sin(t*22)*(1-t):0;
    }
};
static std::map<unsigned,UnitMotion> unitMotion;
static unsigned MotionKey(const UnitData &u){return (unsigned(u.enemy)<<31)|(u.slot<<12)|(u.portrait&4095);}
static void Sprite(Canvas &ui,const UnitData &u,bool persona,float x,float y,float w,float h){
	unsigned key=u.portrait+(persona && u.enemy?65536:0);
	auto it=s.rpg.sprites.find(key);if(it==s.rpg.sprites.end())return;
	auto &sprite=it->second;auto src=sprite.bounds;
	if(!sprite.image || !src.w || !src.h || w<=0 || h<=0)return;
	bool cover=persona && !u.enemy;
	float scale=cover?std::max(w/src.w,h/src.h):std::min(w/src.w,h/src.h);
	if(persona && u.enemy)scale*=.91f;
	int dw=std::lround(src.w*scale),dh=std::lround(src.h*scale);
	ui.BeginClip(x,y,w,h);
	ui.Blit(!u.hp && sprite.Gray()?sprite.Gray():sprite.image.get(),src,x+(w-dw)*.5f,y+(cover?h-dh:(h-dh)*.5f),dw,dh);
	ui.EndClip();
}
static float JeanneGlyph(Canvas &ui,SDL_Rect src,float x,float y,float height,bool draw=true){
	float width=src.w*height/src.h;
	if(draw && s.rpg.labels)ui.BlitGlyph(s.rpg.labels.get(),src,x,y,width,height);
	return width-height/src.h;
}
static float JeanneNumber(Canvas &ui,unsigned value,float x,float y,float height,bool draw,bool small=false){
	static constexpr int big[][2]={{137,148},{149,159},{161,171},{173,184},{184,196},{197,208},{209,220},{221,232},{232,244},{245,255}};
	static constexpr int tiny[][2]={{156,165},{167,175},{176,185},{186,195},{196,206},{206,216},{216,226},{226,236},{236,246},{246,256}};
	float at=x;
	for(char c:std::to_string(value)){
		const int *bounds=small?tiny[c-'0']:big[c-'0'];
		at+=JeanneGlyph(ui,{bounds[0],small?0:42,bounds[1]-bounds[0],small?11:13},at,y,height,draw);
	}
	return at-x;
}
static void JeanneStat(Canvas &ui,int x,int y,int w,int h,unsigned v,unsigned limit,bool mp,bool enemy,float ghost){
	Gradient(ui,x,y,w,h,Rgb(0x0a0e16),Rgb(0x27303f));
	ui.Rect(x,y,w,1,Rgb(0x505b70));
	float digitH=std::min(28.f,(h-7)*.82f),labelH=digitH*.82f;
	int labelEnd=x+24;
	if(s.rpg.labels){
		const SDL_Rect label=mp?SDL_Rect{155,80,21,11}:SDL_Rect{136,80,19,11};
		labelEnd=x+4+JeanneGlyph(ui,label,x+4,y+(h-5-labelH)*.5f,labelH);
		int right=x+w-4;
		float field=JeanneNumber(ui,888,0,0,digitH,false);
		float maxWidth=JeanneNumber(ui,limit,0,0,digitH,false);
		float startY=y+(h-5-digitH)*.5f;
		float slashX=right-std::max(field,maxWidth)-digitH*(.25f+8.f/13);
		JeanneNumber(ui,limit,right-maxWidth,startY,digitH,true);
		JeanneGlyph(ui,{126,42,9,13},slashX,startY,digitH);
		JeanneNumber(ui,v,slashX-JeanneNumber(ui,v,0,0,digitH,false),startY,digitH,true);
	}else{
		Text(ui,mp?"MP":"HP",x+4,y+1,w/3,std::max(8,int(labelH)),gold);
		Text(ui,StringFromFormat("%u/ %u",v,limit),x+4,y,w-8,std::max(8,int(digitH)),gold,2);
	}
	int bx=labelEnd+3,bw=std::max(0,x+w-4-bx);
	ui.Rect(bx,y+h-5,bw,4,Rgb(0x05070b));
	int fill=limit?int(bw*std::min(1.f,float(v)/limit)):0;
	if(limit && ghost>v)ui.Rect(bx,y+h-5,std::clamp(int(bw*ghost/limit),0,bw),4,Rgb(0xf4e6c8));
	Gradient(ui,bx,y+h-5,fill,4,mp?Rgb(0x72d67e):enemy?Rgb(0xf2a646):Rgb(0x8ae2f6),mp?Rgb(0x1e7a35):enemy?Rgb(0xb01e26):Rgb(0x2457c8));
}
struct JeanneScroll {
	int firstY=0,lastY=0,side=-1;
	std::array<int,2> offset{},maxOffset{};
	void Touch(int slot,bool down,int x,int y){
		if(slot!=0)return;
		if(!down){side=-1;return;}
		if(side<0){if(y<108||y>452)return;side=x<320?0:1;lastY=firstY=y;}
		offset[side]=std::clamp(offset[side]+lastY-y,0,maxOffset[side]);lastY=y;
	}
};
static JeanneScroll jeanneScroll;
static bool JeannePanel(Canvas &ui,const PanelData &data){
	Gradient(ui,0,0,640,480,Rgb(0x1c2438),Rgb(0x090c15));
	auto cream=Rgb(0xf2e3c0);
	if(!data.turn){Text(ui,"Start a battle to see the units",0,226,640,20,cream,1);return true;}
	if(s.rpg.labels){
		float n=JeanneNumber(ui,data.turn,0,0,26,false),x=(640-JeanneGlyph(ui,{177,80,28,11},0,0,22,false)-10-n)/2;
		x+=JeanneGlyph(ui,{177,80,28,11},x,35,22);
		JeanneNumber(ui,data.turn,x+10,32,26,true);
	}else Text(ui,StringFromFormat("Turn %u",data.turn),0,28,640,24,cream,1);
	const double now=SDL_GetTicks()/1000.;
	for(const auto &u:data.units)unitMotion[MotionKey(u)].Sample(u,now);
	for(unsigned side=0;side<2;++side){
		int x=side?330:28,w=282;std::vector<const UnitData*> units;
		for(const auto &u:data.units)if(u.enemy==bool(side))units.push_back(&u);
		std::stable_partition(units.begin(),units.end(),[&](auto u){return u->hp!=0 || now-unitMotion[MotionKey(*u)].dead<.75;});
		unsigned n=units.size(),alive=std::count_if(units.begin(),units.end(),[](auto u){return u->hp>0;});
		if(s.rpg.labels){
			JeanneGlyph(ui,side?SDL_Rect{180,244,35,11}:SDL_Rect{180,232,39,12},x,76,20);
			float right=x+w-JeanneNumber(ui,n,0,0,19,false);
			JeanneNumber(ui,n,right,76,19,true);right-=8*19.f/13;
			JeanneGlyph(ui,{126,42,9,13},right,76,19);
			JeanneNumber(ui,alive,right-JeanneNumber(ui,alive,0,0,19,false),76,19,true);
		}else{
			Text(ui,side?"ENEMIES":"PARTY",x,75,w,17,side?red:accent);
			Text(ui,StringFromFormat("%u / %u",alive,n),x,75,w,17,cream,2);
		}
		ui.Rect(x,100,w,2,Rgb(0x7a6142));
		if(!n)continue;
		int fit=(344+8)/n-8;bool compact=fit<72;
		int h=compact?44:std::min(side?104:120,fit),gap=compact?5:8;
		jeanneScroll.maxOffset[side]=std::max(0,int(n)*(h+gap)-gap-344);
		jeanneScroll.offset[side]=std::min(jeanneScroll.offset[side],jeanneScroll.maxOffset[side]);
		int index=0,origin=x;
		for(auto u:units){
			auto &motion=unitMotion[MotionKey(*u)];
			int y=108-jeanneScroll.offset[side]+int(std::lround((h+gap)*motion.Position(index++,now)));
			x=origin+int(std::lround(motion.Shake(now)));
			if(y+h>108 && y<452){
				ui.BeginClip(x,108,w,344);
				Gradient(ui,x,y,w,h,Rgb(0x7a6142),Rgb(0x7a6142));
				Gradient(ui,x+2,y+2,w-4,h-4,Rgb(0x3a475e),Rgb(0x1c2333));ui.Rect(x+2,y+2,w-4,1,Rgb(0xd5ae7c));
				int ph=h-14,pw=std::min(int(ph*.75),int(w*.30)),px=x+6,py=y+8;
				ui.Rect(px,py,pw,ph,Rgb(0x121824));
				// Crop before blitting so a scrolled portrait cannot escape the column.
				auto it=s.rpg.sprites.find(u->portrait);
				if(it!=s.rpg.sprites.end() && it->second.bounds.w){
					auto &sp=it->second;
                    auto src=sp.bounds;float aspect=float(pw)/ph;
                    if(src.w>src.h*aspect){int crop=std::max(1,int(src.h*aspect));src.x+=(src.w-crop)/2;src.w=crop;}
                    else src.h=std::max(1,int(src.w/aspect));
                    auto *face=sp.image.get();
                    if(!u->hp && now>motion.dead+.45){
                        float t=std::clamp(float((now-motion.dead-.45)/.3),0.f,1.f);
                        SDL_SetSurfaceAlphaMod(face,255-int(105*t));
                        if(t>=1 && sp.Gray())face=sp.Gray();
                    }
                    ui.Blit(face,src,px,py,pw,ph);
                    SDL_SetSurfaceAlphaMod(sp.image.get(),255);
				}
				int lh=std::min(17.f,ph*.18f);
				if(s.rpg.labels){float dx=JeanneGlyph(ui,{137,0,16,11},px+4,py+ph-lh-3,lh);JeanneNumber(ui,u->level,px+6+dx,py+ph-lh-3,lh,true,true);}
				else Text(ui,StringFromFormat("Lv %u",u->level),px+3,py+ph-lh-4,pw,lh,cream);
				int left=px+pw+8,rw=x+w-6-left,plate=compact?15:std::min(28,h*26/100);
				if(s.rpg.window)ui.Blit(s.rpg.window.get(),{116,2,139,17},left,py,rw,plate);
				else ui.Rect(left,py,rw,plate,Rgb(0xb99c76));
				Text(ui,u->name,left+6,py+1,rw-10,std::max(10,plate-5),Rgb(0x2a1f14));
				if(u->guest && s.rpg.labels)JeanneGlyph(ui,{140,244,36,12},left+rw-49,py+2,plate*.6f);
				int top=py+plate+4,sh=y+h-6-top;bool showMp=u->maxSP && sh>=36;
				int row=showMp?(sh-4)/2:sh;
				JeanneStat(ui,left,top,rw,row,u->hp,u->maxHP,false,side,motion.Ghost(false,now));
				if(showMp)JeanneStat(ui,left,top+row+4,rw,row,u->sp,u->maxSP,true,side,motion.Ghost(true,now));
				ui.EndClip();
			}
		}
	}
	return true;
}
static void PersonaDungeon(Canvas &ui,const PanelData &data){
    const auto &m=*data.dungeon;
    const auto *floor=m.floor<s.rpg.floors.size()?&s.rpg.floors[m.floor]:nullptr;
    constexpr int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    for(int y=0;y<24;++y)for(int x=0;x<24;++x){
        int l=127+16*x,t=9+16*y;
        if(!m.Explored(x,y)){ui.Rect(l+1,t+1,14,14,Rgb(0x141414));continue;}
        ui.Rect(l,t,16,16,Rgb(0x5a4318));
        for(int dir=0;dir<4;++dir){
            int nx=x+dx[dir],ny=y+dy[dir],k=y*24+x,other=ny*24+nx;
            bool inside=nx>=0 && nx<24 && ny>=0 && ny<24;
            unsigned bit=1<<dir,reverse=1<<((dir+2)%4);
            bool door=floor && ((floor->doors[k]&bit) || (inside && (floor->doors[other]&reverse)));
            bool wall=floor?((floor->walls[k]&bit) || (inside && (floor->walls[other]&reverse))):!m.Explored(nx,ny);
            if(!wall && !door)continue;
            int inset=door?4:0,thick=door?4:2;
            auto color=Rgb(door?0xffdbc0:0xe0a030);
            if(dir==0 || dir==2)ui.Rect(l+inset,t+(dir==2?16-thick:0),16-2*inset,thick,color);
            else ui.Rect(l+(dir==1?16-thick:0),t+inset,thick,16-2*inset,color);
        }
    }
    const float a=-m.angle*3.14159265f/180.f;
    auto tip=[&](float x,float y)->Point{
        return {135.f+16*m.x+x*std::cos(a)-y*std::sin(a),17.f+16*m.y+x*std::sin(a)+y*std::cos(a)};
    };
    ui.Polygon({tip(0,-7),tip(6,5),tip(0,2),tip(-6,5)},Rgb(0x80e4ff));
    int left=7;
    for(const auto &u:data.units){
        if(u.enemy)continue;
        ui.Rect(left,406,122,67,Rgb(0x6e6e74));
        ui.Rect(left+2,408,118,63,Rgb(0x202024));Sprite(ui,u,true,left+3,409,40,59);
        Text(ui,u.name,left+45,409,74,11,bright);
        Text(ui,StringFromFormat("HP  %u",u.hp),left+45,427,74,13,Rgb(0xe8d84a));
        Text(ui,StringFromFormat("SP  %u",u.sp),left+45,447,74,13,Rgb(0x55c8f5));
        left+=126;
    }
}
static bool PersonaCards(Canvas &ui,const PanelData &data){
	ui.Rect(0,0,640,480,Rgb(0x080808));
	if(data.units.empty()){Text(ui,"Waiting for the party…",0,229,640,14,muted,1);return true;}
	if(data.dungeon){PersonaDungeon(ui,data);return true;}
	std::array<std::vector<const UnitData*>,2> rows;
	for(const auto &u:data.units)rows[u.enemy].push_back(&u);
	for(int side=0;side<2;++side){
		int count=rows[side].size();if(!count)continue;
		int h=rows[1].empty()?253:229;
		float w=std::min((626-4.444f*(std::max(5,count)-1))/std::max(5,count),h*.62f);
		float at=(640-count*w-(count-1)*4.444f)*.5f;
		int y=rows[1].empty()?(480-h)/2:side?243:7;
		for(auto u:rows[side]){
			double now=SDL_GetTicks()/1000.;auto &motion=unitMotion[MotionKey(*u)];motion.Sample(*u,now);
            int x=std::lround(at+motion.Shake(now)),cw=std::lround(w);at+=w+4.444f;float scale=w/230;
			ui.Rect(x,y,cw,h,Rgb(0x6e6e74));int inner=cw-4,top=y+2,left=x+2;
			int nameH=40*scale,rowH=38*scale;
			Gradient(ui,left,top,inner,nameH,Rgb(0x4a4a50),Rgb(0x26262a));
			Text(ui,u->name,left+2,top+1,inner-4,26*scale,bright,1);
			top+=nameH;
			for(bool sp:{false,true}){
				unsigned v=sp?u->sp:u->hp,max=sp?u->maxSP:u->maxHP;
				auto color=sp?Rgb(0x55c8f5):(uint64_t(v)*4<=max?red:Rgb(0xe8d84a));
				ui.Rect(left,top,inner,rowH,Rgb(0x1c1c20));
				ui.Rect(left+2,top+2,20,9,color);Text(ui,sp?"SP":"HP",left+3,top+1,20,8,Rgb(0x101010));
				Text(ui,std::to_string(v),left,top,inner-4,26*scale,bright,2);
				ui.Rect(left+2,top+rowH-3,inner-4,2,Rgb(0x3a3a40));
				if(max)ui.Rect(left+2,top+rowH-3,(inner-4)*std::min(v,max)/max,2,color);
				top+=rowH;
			}
			int ph=y+h-2-top;
			Gradient(ui,left,top,inner,ph,Rgb(u->hp?(side?0xe8dcd4:0xdce6f0):0x8a8a8e),Rgb(u->hp?(side?0x9c8478:0x8fa6bd):0x4a4a4e));
			Sprite(ui,*u,true,left,top,inner,ph);
			if(now-motion.hit<.45){ui.Rect(x,y,cw,2,Rgb(0xe03c32));}
			if(u->level){ui.Rect(left,y+h-20,48,18,Rgb(0x15151a));Text(ui,StringFromFormat("Lv.  %u",u->level),left+4,y+h-19,46,13,bright);}
		}
	}
	return true;
}
