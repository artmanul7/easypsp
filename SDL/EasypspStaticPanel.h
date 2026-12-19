// SPDX-License-Identifier: GPL-2.0-or-later
// Included next to the panel renderer. Only reuse the previously drawn
// scene while the panel stays attached. Never suppress input or game sampling.
struct StaticPanel {
    bool dashValid=false,cityValid=false,luminesValid=false;
    std::array<uint8_t,12> blocks{};
    std::vector<Metric> stats;
    unsigned fill=0;
    bool regional=false;
    bool sameLumines(const PanelData &data) {
        const bool waiting=data.hint.find("Regional")!=std::string::npos;
        if(luminesValid && blocks==data.blocks && fill==data.boardFill &&
            regional==waiting && stats.size()==data.metrics.size() &&
            std::equal(stats.begin(),stats.end(),data.metrics.begin(),[](const Metric &a,const Metric &b){
                return a.label==b.label && a.value==b.value;
            })) return true;
        blocks=data.blocks;
        stats=data.metrics;
        fill=data.boardFill;
        regional=waiting;
        luminesValid=true;
        return false;
    }
    int width=0,height=0;
    double expires=0;
    CityData city{};
    float cx=0,cy=0,scale=0;
    bool follow=false;
    static auto snapshot(const Dashboard &d,const std::string &title) {
        return std::make_tuple(title,d.playing,d.paused,d.fast,d.pressed,d.confirm,d.subtitle,
            d.speed,d.clock,d.slot,d.date,d.battery,d.fps,d.notice,d.charging,d.icon.get(),
            g_Config.bEnableSound,d.playing && PSP_CoreParameter().fpsLimit!=FPSLimit::NORMAL,
            easypsp_classic::CurrentPalette());
    }
    void reset() {dashValid=cityValid=luminesValid=false;}
    bool same(const PanelData &data, Game view, const std::string &title, int w,int h,double now) {
        static decltype(snapshot(dashboard,title)) last;
        if(w!=width || h!=height || now>=expires) reset();
        width=w;height=h;
        if(view!=Game::Lumines) luminesValid=false;
        if(view==Game::Lumines) {
            dashValid=cityValid=false;
            if(sameLumines(data)) return true;
        } else if(view==Game::Dashboard) {
            cityValid=false;
            auto current=snapshot(dashboard,title);
            if(dashValid && last==current) return true;
            last=std::move(current);
            dashValid=true;
        } else if(view==Game::GTA && data.city && s.cityMap.done && s.cityMap.bitmap && s.cityMap.tiles && !mapCamera.rotate) {
            dashValid=false;
            const auto &c=*data.city;
            const auto &m=mapCamera;
            if(cityValid && follow==m.follow && scale==m.scale && (m.follow || (cx==m.cx && cy==m.cy)) &&
                city.player==c.player && city.heading==c.heading && city.markers==c.markers &&
                city.colors==c.colors && city.dest==c.dest) return true;
            city=c; cx=m.cx; cy=m.cy; scale=m.scale; follow=m.follow;
            cityValid=true;
        } else reset();
        expires=now+2.0;
        return false;
    }
};
static StaticPanel staticPanel;
