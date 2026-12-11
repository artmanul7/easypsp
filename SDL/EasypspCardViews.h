// SPDX-License-Identifier: GPL-2.0-or-later
// Card panels adapted from MetalGearAcidMod and TagForceMod.
static int Wrapped(Canvas &ui,std::string_view text,int x,int y,int w,int size,Color color,int maxY,int skip=0){
	auto *font=Font(size);
	if(!font || w<=0 || size<1)return y;
	int lineHeight=std::max(1,int(size*1.22));
	std::string line;
	auto output=[&](){if(y>=skip && y<maxY)Text(ui,line,x,y,w,size,color);y+=lineHeight;line.clear();};
	for(size_t i=0;i<text.size();){
		if(text[i]=='\n'){output();++i;continue;}
		size_t end=text.find_first_of(" \n",i);
		if(end==std::string_view::npos)end=text.size();
		if(i==end){++i;continue;}
		std::string word(text.substr(i,end-i)),candidate=line.empty()?word:line+" "+word;
		int width=0,h=0;TTF_GetStringSize(font,candidate.data(),candidate.size(),&width,&h);
		if(!line.empty() && width>w*s.height/480){output();line=word;}else line=candidate;
		i=end;
	}
	if(!line.empty())output();
	return y;
}
struct MgaSelection{
	std::vector<SDL_Rect> cells;
	int tapped=-1,target=-1,cursor=-1,lastY=0,scroll=0,maxScroll=0,detailX=640;
	bool down=false,drag=false,handPhase=false;
	unsigned held=0;double next=0;int stalls=0,previous=-1;
	void Release(){if(held)g_controlMapper.PSPKey(DEVICE_ID_TOUCH,held,KeyInputFlags::UP);held=0;}
	void Touch(int slot,bool press,int x,int y){
		if(slot)return;
		if(press && down && drag)scroll=std::clamp(scroll+lastY-y,0,maxScroll);
		if(press && !down){
			drag=x>=detailX;
			if(!drag)for(unsigned i=0;i<cells.size();++i){
				auto r=cells[i];
				if(x>=r.x && x<r.x+r.w && y>=r.y && y<r.y+r.h){
					tapped=i;scroll=0;target=handPhase?int(i):-1;stalls=0;previous=-1;next=0;break;
				}
			}
		}
		down=press;lastY=y;
	}
	void Advance(double now){
		if(now<next)return;
		if(held){Release();next=now+.06;return;}
		if(target<0 || !handPhase || cursor<0 || cursor==target || size_t(target)>=cells.size()){target=-1;return;}
		stalls=previous==cursor?stalls+1:0;previous=cursor;
		if(stalls>=4){target=-1;return;}
		held=target>cursor?CTRL_RIGHT:CTRL_LEFT;
		g_controlMapper.PSPKey(DEVICE_ID_TOUCH,held,KeyInputFlags::DOWN);next=now+.07;
	}
};
static MgaSelection mgaSelection;
static void MgaPanel(Canvas &ui,const PanelData &p){
	auto &sel=mgaSelection;
	if(p.selected!=sel.cursor && sel.target<0){sel.tapped=-1;sel.scroll=0;}
	sel.cursor=p.selected;sel.handPhase=p.handPhase;
	int selected=sel.tapped>=0?sel.tapped:p.selected;
	bool detail=!p.hand.empty();
	int left=24,width=detail?346:592,top=24;
	ui.Rect(0,0,640,480,Rgb(0x0b0c0c));
	if(p.snake){
		const auto &v=*p.snake;
		int pw=std::min(230,int(width*.42f)),sw=width-pw-14;
		Text(ui,"SNAKE",left,top,sw,17,bright);
		Text(ui,StringFromFormat("◆ %u/%u",v[0],v[1]),left,top-3,sw,22,bright,2);
		ui.Rect(left,top+28,sw,7,Rgb(0x3a3c3e));ui.Rect(left,top+28,sw*Ratio(v[0],v[1]),7,bright);
		int px=left+width-pw;ui.Rect(px,top,pw,86,Rgb(0));ui.Rect(px,top,pw,3,bright);
		const char *icons[]={"▣","◴","▶"};
		for(int i=0;i<3;i++){Color color=i==1 && v[3]?orange:bright;Text(ui,icons[i],px+9,top+4+i*26,23,17,color);Text(ui,std::to_string(v[i+2]),px,top+2+i*26,pw-12,22,color,2);}
		top+=100;
	}else top+=26;
	sel.detailX=detail?382:640;sel.cells.clear();
	if(p.hand.empty()){Text(ui,"Start a mission to see your hand",24,222,592,18,muted,1);return;}
	Text(ui,StringFromFormat("HAND (%u)",unsigned(p.hand.size())),left,top-30,width,13,muted);
	int count=p.hand.size(),cols=count>4?3:2,rows=(count+cols-1)/cols,cw=(width-(cols-1)*10)/cols;
	int ch=std::max(1,std::min(int(cw*1.6f),(456-top-8-(rows-1)*10)/rows));
	static constexpr unsigned bands[]={0xc8aa6a,0x67965b,0x82a8bf,0xc0ad57,0xae5855};
	static constexpr const char *names[]={"Character","Item","Support","Action","Weapon"};
	auto draw=[&](const CardData &c,int x,int y,int w,int h,bool detailCard){
		Color ink=Rgb(0x151619),band=c.type>=0 && c.type<5?Rgb(bands[c.type]):Rgb(0xdce9ef);
		ui.Rounded(x,y,w,h,4,Rgb(0xdce9ef));Gradient(ui,x+2,y+2,w-4,h-4,Rgb(0xf4f4ef),Rgb(0xd8d7ce));
		int bw=std::max(5,int(w*.05f)),iw=w-bw-7,head=std::min(int(h*.12f),int(iw*.15f));
		ui.Rect(x+w-bw,y+2,bw-1,h-4,band);
		if(c.type>=0 && c.type<5){Text(ui,names[c.type],x+5,y+2,iw,head*.8f,ink);Text(ui,std::to_string(c.cost),x+5,y,iw,head*1.3f,ink,2);}
		int at=y+head+7,ah=std::min(int(iw*72/112.f),h/2);
		if(auto *art=s.mga.Picture(c))ui.Blit(art,{0,0,art->w,art->h},x+5,at,iw,ah);
		else ui.Rect(x+5,at,iw,ah,Rgb(0x9a9c9e));
		int bh=std::max(14,int(head*1.05f));ui.Rect(x+5,at+ah,iw,bh,Rgb(0x303030));
		auto name=s.mga.GetText(8+c.id);if(name.empty())name=StringFromFormat("#%u",c.id);
		Text(ui,name,x+5,at+ah,iw,bh*.77f,bright,1);
		if(!detailCard)Wrapped(ui,s.mga.GetText(510+c.id),x+6,at+ah+bh+2,iw-3,std::max(7,std::min(14,head)),ink,y+h-5);
	};
	for(int i=0;i<count;++i){
		SDL_Rect r{left+(i%cols)*(cw+10),top+8+(i/cols)*(ch+10),cw,ch};
		if(i==selected)r.y-=8;
		sel.cells.push_back(r);draw(p.hand[i],r.x,r.y,r.w,r.h,false);
		if(i==selected){ui.Rect(r.x,r.y,r.w,2,bright);ui.Rect(r.x+r.w/2-5,r.y-7,10,3,bright);}
	}
	if(detail){
		int x=382,w=234;
        if(selected<0 || size_t(selected)>=p.hand.size()){
            ui.Rounded(x,12,w,444,5,Rgb(0xe4e3db));
            Text(ui,"Tap a card for details",x+8,218,w-16,15,Rgb(0x55585c),1);
            return;
        }
        const auto &c=p.hand[selected];
		ui.Rounded(x,12,w,444,5,Rgb(0xe4e3db));draw(c,x+8,20,w-18,175,true);
		Text(ui,"INFORMATION",x+12,204,w-24,13,Rgb(0x181818));
		ui.BeginClip(x+12,226,w-28,218);
		int end=Wrapped(ui,s.mga.GetText(259+c.id),x+12,226-sel.scroll,w-28,15,Rgb(0x171719),444,207);
		ui.EndClip();sel.maxScroll=std::max(0,end+sel.scroll-444);
	}
}
static void TagPanel(Canvas &ui,const PanelData &p){
	auto gold=Rgb(0xffda28),you=Rgb(0x64bfff),opp=Rgb(0xf67d69);
	auto image=[&](unsigned idx,SDL_Rect src,int x,int y,int w,int h){
		auto *srf=s.tag.Texture(idx);if(!srf)return false;
		ui.Blit(srf,src,x,y,w,h);return true;
	};
	ui.Rect(0,0,640,480,Rgb(0x0c152c));
	if(auto *bg=s.tag.Texture(7)){SDL_SetSurfaceAlphaMod(bg,150);ui.Blit(bg,{0,0,bg->w,bg->h},0,0,640,480);}
	if(!p.duel){Text(ui,"Start a duel to see the duel panel",0,226,640,18,bright,1);return;}
	const auto &d=*p.duel;
	image(5,{0,0,166,27},58,13,249,40);
	if(auto *redBar=s.tag.Texture(6))image(6,{redBar->w-166,0,166,27},333,13,249,40);
	auto digits=[&](unsigned v,int x,int y,int h){
		std::string str=std::to_string(v);int dx=0;
		for(char c:str){if(!image(3,{(c-'0')*18,0,18,37},x+dx,y,18*h/37,h)){Text(ui,str,x,y-2,180,h,gold);break;}dx+=17*h/37;}
	};
	Text(ui,"LP",69,24,44,18,gold);digits(d.player,102,16,33);Text(ui,"LP",519,24,52,18,gold,2);digits(d.opponent,548-int(std::to_string(d.opponent).size())*16,16,33);
	Text(ui,"YOU",64,57,90,13,you);Text(ui,"OPPONENT",454,57,122,13,opp,2);Text(ui,d.opponentTurn?"OPPONENT TURN":"YOUR TURN",202,57,236,14,d.opponentTurn?opp:you,1);
	const char *phases[]={"DP","SP","MP1","BP","MP2","EP"};
	for(unsigned i=0;i<6;++i){
		int x=58+i*98;bool on=i==d.phase;
		if(image(4,{int(i)*20,on?0:32,19,19},x,89,34,34)){
			image(4,{int(i)*20,on?21:53,20,11},x-1,125,36,19);
			if(i<5)image(4,{120,0,7,11},x+60,99,10,15);
		}else{ui.Rounded(x,89,34,55,4,on?Rgb(0x399beb):Rgb(0x1c2430));Text(ui,phases[i],x,103,34,12,bright,1);}
	}
	auto entry=s.tag.cards.find(d.card);
	if(entry==s.tag.cards.end()){Text(ui,d.card?"Loading card…":"Select a card to see its details",60,300,520,16,bright,1);return;}
	const auto &c=entry->second;int x=58,y=151,w=223,h=318;
	static const unsigned colors[]={0xc9a04a,0xb96f43,0x8952aa,0x517eb2,0x44877c,0xa04d79};
	ui.Rounded(x,y,w,h,8,Rgb(colors[std::min(c.kind,5u)]));
	if(auto *frame=s.tag.Frame(c.kind))ui.Blit(frame,{0,0,108,154},x,y,w,h);
	if(c.picture)ui.Blit(c.picture.get(),{0,0,78,78},x+29,y+70,161,161);
	else ui.Rect(x+29,y+70,161,161,Rgb(0x1a1a22));
	std::string name=c.name;for(char &ch:name)if(ch>='a'&&ch<='z')ch-=32;
	int titleSize=18;
    for(;titleSize>7;--titleSize){
        int pixels=0,height=0;auto *font=Font(titleSize);
        if(font && TTF_GetStringSize(font,name.c_str(),name.size(),&pixels,&height) && pixels<=(w-54)*s.height/480)break;
    }
    Text(ui,name,x+17,y+14+(18-titleSize)/2,w-54,titleSize,Rgb(0x201408));
	if(c.attribute>=1 && c.attribute<=9){
		int sx=c.attribute<=6?(c.attribute-1)*17:c.attribute==9?85:102;
		image(1,{sx,(c.attribute==7||c.attribute==9)?85:68,16,16},x+177,y+9,32,32);
	}
    for(unsigned i=0;i<std::min(12u,c.level);++i)
        image(1,{56,120,8,8},x+int((97-8*(i+1))*w/108),y+50,15,15);
    static const char *races[]={"","DRAGON","ZOMBIE","FIEND","PYRO","SEA SERPENT","ROCK","MACHINE","FISH","DINOSAUR","INSECT","BEAST","BEAST-WARRIOR","PLANT","AQUA","WARRIOR","WINGED BEAST","FAIRY","SPELLCASTER","THUNDER","REPTILE"};
    std::string type;
    if(c.kind>=4)type=c.kind==4?"[SPELL CARD]":"[TRAP CARD]";
    else if(c.race && c.race<std::size(races)){
        const char *suffix[]={"","/EFFECT","/FUSION","/RITUAL"};
        type=std::string("[")+races[c.race]+suffix[c.kind]+"]";
    }
    if(c.kind>=4)Text(ui,type,x+14,y+46,w-38,11,Rgb(0x1a1208),2);
    ui.BeginClip(x+20,y+244,w-40,c.kind<4?36:55);
    Wrapped(ui,c.text,x+22,y+246,w-43,7,Rgb(0x1a1208),y+(c.kind<4?280:299));
    ui.EndClip();
	bool monster=c.kind<4;
	if(monster){
		Text(ui,StringFromFormat("ATK/%u  DEF/%u",d.attack,d.defense),x+18,y+281,w-37,13,Rgb(0x201408),2);
	}
	int textEnd=monster?339:464;
	int lines=std::max(1,int(c.text.size()+30)/31);
	int textSize=std::clamp((textEnd-176)/lines,9,18);
	int nameY=std::max(151,textEnd-(type.empty()?54:70)-(c.text.empty()?0:lines*int(textSize*1.2f)));
	Text(ui,name,294,nameY,279,20,gold);
	if(!type.empty())Text(ui,type,294,nameY+24,280,14,bright);
	Wrapped(ui,c.text,294,nameY+(type.empty()?24:43),280,textSize,bright,textEnd);
	if(monster){
		if(image(2,{0,127,156,111},294,341,181,128)){
			digits(d.attack,391,357,34);digits(d.defense,391,415,34);
		}else{
			Text(ui,StringFromFormat("ATK %u",d.attack),294,350,240,28,gold);
			Text(ui,StringFromFormat("DEF %u",d.defense),294,389,240,28,you);
		}
		if(c.attribute>=1 && c.attribute<=7)
            image(1,{c.attribute==7?102:int(17*(c.attribute-1)),c.attribute==7?85:68,16,16},501,354,53,53);
        if(c.level){
            image(1,{56,120,8,8},501,425,22,22);
            Text(ui,StringFromFormat("×%u",c.level),527,423,65,21,bright);
        }
	}
}
