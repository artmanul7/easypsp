// SPDX-License-Identifier: GPL-2.0-or-later
// MapView from PPSSPP-Duo. Coordinates are map pixels before the camera transform.
struct MapCamera {
	MapRasterCache raster;
	float cx=512,cy=512, scale=480.f/1024*4, angle=0;
	bool follow=true,rotate=false;
	std::array<Point,2> fingers{};
	std::array<bool,2> down{};
	int button=-1;
	double lastTap=-1;
	bool moved=false;
	void Zoom(float factor){scale=std::clamp(scale*factor,480.f/1024,16*480.f/1024);}
	void Touch(int slot,bool held,int x,int y) {
		if(slot>1)return;
		int hit=x>=576 && x<632 && y>=116 && y<364 && (y-116)%64<56 ? (y-116)/64 : -1;
		auto before=fingers[slot];
		auto other=fingers[1-slot];
		if(held && !down[slot]){if(slot==0){button=hit;moved=false;}}
		else if(held && down[slot] && button<0){
			if(down[1-slot]){
				float old=std::hypot(before.first-other.first,before.second-other.second);
				if(old>8)Zoom(std::hypot(x-other.first,y-other.second)/old);
				moved=true;
			}else{
				float dx=before.first-x,dy=before.second-y;
				if(dx||dy){
					cx=std::clamp(cx+(dx*std::cos(angle)+dy*std::sin(angle))/scale,0.f,1024.f);
					cy=std::clamp(cy+(-dx*std::sin(angle)+dy*std::cos(angle))/scale,0.f,1024.f);
					follow=false;moved=true;
				}
			}
		}else if(!held && down[slot] && slot==0 && x>=0){
			if(button>=0 && hit==button){
				if(button<2)Zoom(button==0?1.5f:1/1.5f);
				else if(button==2)follow=true;
				else {rotate=!rotate; if(!rotate)angle=0;}
			}else if(!moved && button<0){
				const double now=time_now_d();
				if(now-lastTap<.35)follow=true;
				lastTap=now;
			}
		}
		fingers[slot]={float(x),float(y)};down[slot]=held;
	}
};
static MapCamera mapCamera;

bool PaintCity(Canvas &ui,const PanelData &data) {
	constexpr Color sea{38,66,104},ink{230,237,243},button{28,36,48};
	ui.Rect(0,0,640,480,sea);
	auto &m=mapCamera;
	auto map=[](Point p){return Point{(p.first+2000)*.256f,(2000-p.second)*.256f};};
	if(data.city){
		if(m.follow)std::tie(m.cx,m.cy)=map(data.city->player);
		if(m.rotate) m.angle+=.35f*std::remainder(-data.city->heading-m.angle,6.2831853f);
	}
	float ca=std::cos(m.angle),sa=std::sin(m.angle);
	auto project=[&](Point world){
		auto [mx,my]=map(world); mx=(mx-m.cx)*m.scale;my=(my-m.cy)*m.scale;
		return Point{320+mx*ca-my*sa,240+mx*sa+my*ca};
	};
	if(s.cityMap.bitmap && s.cityMap.tiles && s.cityMap.done){
		ui.MapBitmap(s.cityMap.bitmap.get(),m.cx,m.cy,m.scale,m.angle,m.raster);
		for(size_t i=1;i<data.trail.size();++i){
			auto [ax,ay]=project(data.trail[i-1]);auto [bx,by]=project(data.trail[i]);
			ui.Line(ax,ay,bx,by,{225,181,70},3);
		}
		if(data.city){
			for(size_t i=0;i<data.city->markers.size();++i){
				auto [x,y]=project(data.city->markers[i]);
				const uint32_t rgb=data.city->colors.size()>i?data.city->colors[i]:0xf5d547;
				const Color color{uint8_t(rgb>>16),uint8_t(rgb>>8),uint8_t(rgb)};
				float dx=x-320,dy=y-240;
				if(std::abs(dx)>302 || std::abs(dy)>222){
					float t=std::min(302.f/std::max(.001f,std::abs(dx)),222.f/std::max(.001f,std::abs(dy)));
					x=320+dx*t;y=240+dy*t;
					float length=std::hypot(dx,dy);dx/=length;dy/=length;
					ui.Polygon({{x+dx*8,y+dy*8},{x-dx*4-dy*7,y-dy*4+dx*7},{x-dx*4+dy*7,y-dy*4-dx*7}},color);
				}else{
					if(i<data.city->dest.size() && data.city->dest[i])ui.Ring(x,y,13,2,color);
					ui.RaceDot(x,y,8,{16,16,16});ui.RaceDot(x,y,6,color);
				}
			}
			auto [x,y]=project(data.city->player);
			float a=data.city->heading+m.angle,dx=std::sin(a),dy=-std::cos(a);
			auto arrow=[&](float r,Color color){
				ui.Polygon({{x+dx*r*1.3f,y+dy*r*1.3f},{x-dx*r*.8f-dy*r*.9f,y-dy*r*.8f+dx*r*.9f},
					{x-dx*r*.35f,y-dy*r*.35f},{x-dx*r*.8f+dy*r*.9f,y-dy*r*.8f-dx*r*.9f}},color);
			};
			arrow(15,{224,64,42});arrow(12,{255,255,255});
		}
		float nx=320+214*sa,ny=240-214*ca;
		ui.RaceDot(nx,ny,15,button,.8f);
		ui.DrawText(Font(16,true),"N",nx-16,ny-10,32,m.rotate?Color{224,64,42}:ink,1);
	}else{
		ui.DrawText(Font(20),"Building the city map…",20,220,600,ink,1);
	}
	for(int i=0;i<4;++i){
		int y=116+i*64;
		ui.Rounded(576,y,56,56,14,i==3 && m.rotate?Color{61,155,233}:button);
		if(i==2){ui.Ring(604,y+28,7,2,ink);ui.Ring(604,y+28,3,1,ink);}
		else if(i==3){ui.Polygon({{604.f,float(y+17)},{614.f,float(y+29)},{608.f,float(y+29)},{608.f,float(y+37)},{600.f,float(y+37)},{600.f,float(y+29)},{594.f,float(y+29)}},ink);}
		else ui.DrawText(Font(24,true),i==0?"+":"−",576,y+12,56,ink,1);
	}
	return true;
}
