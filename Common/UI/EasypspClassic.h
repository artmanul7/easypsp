// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "Common/Data/Format/JSONReader.h"
#include "Core/Config.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <array>
namespace easypsp_classic {
using Palette=std::array<unsigned,11>;
static const Palette dark={0x1c1b22,0x49444d,0x1a1921,0x39353d,0x0e0e13,0xe7e0d4,0xf4f0e7,0xf5b828,0x17171c,0x09090e,0x10151a};
static const Palette light={0xeeeae0,0xdedacc,0xfffcf6,0xffffff,0xdfdace,0x504d57,0x201e27,0xd28a00,0x17171c,0xcac6bd,0x10151a};
static unsigned color(const std::string &v,unsigned fallback) {
 if(v.size()==7 && v[0]=='#' && v.find_first_not_of("0123456789abcdefABCDEF",1)==std::string::npos)
  return (unsigned)strtoul(v.c_str()+1,nullptr,16);
 static const std::pair<const char*,unsigned> colors[]={{"yellow",0xf5b828},{"red",0xf05255},{"orange",0xff9135},{"blue",0x559bff},{"green",0x4ac582},{"purple",0xab86ef},{"pink",0xf078ad},{"cyan",0x3cc6e8},{"teal",0x39c5bd}};
 for(auto &c:colors) if(v==c.first)return c.second;
 return fallback;
}
static Palette palette(int mode) {
 if(mode)return mode==2?light:dark;
 const char* dir=getenv("EASYPSP_BANANA_DATA");
 std::string root=dir?dir:"/data/banana", theme,accent,line;
 std::ifstream in(root+"/settings.conf");
 while(std::getline(in,line)){
  line.erase(std::remove_if(line.begin(),line.end(),[](unsigned char c){return isspace(c);}),line.end());
  if(line.find("theme=")==0)theme=line.substr(6);
  if(line.find("accent=")==0)accent=line.substr(7);
 }
 Palette p=theme=="light"?light:dark;
 p[7]=color(accent,p[7]);
 if(theme.find("user:")!=0 || theme.find_first_of("/\\")!=std::string::npos)return p;
 std::string name=theme.substr(5)+".json";
 std::ifstream file(root+"/themes/"+name);
 if(!file)file.open("/usr/share/banana/themes/"+name);
 if(!file)return dark;
 std::string contents((std::istreambuf_iterator<char>(file)), {});
 json::JsonReader document(contents.data(), contents.size());
 if (!document.ok()) return dark;
 auto dict = document.root();
 if (!dict) return dark;
 p = std::string_view(dict.getStringOr("base","dark")) == "light" ? light : dark;
 p[7] = color(accent,p[7]);
 p[7] = color(dict.getStringOr("accent",""),p[7]);
 if (auto base = dict.getDict("accent")) p[7] = color(base.getStringOr("base",""),p[7]);
 if (auto accents = dict.getDict("accents")) p[7] = color(accents.getStringOr(accent.c_str(),""),p[7]);
 const char *names[] = {"screenBg","screenBand","panelBody","panelBand","panelLow","edge","ink"};
 if (auto colors = dict.getDict("colors")) {
     for (int i=0; i<7; ++i) p[i] = color(colors.getStringOr(names[i],""),p[i]);
 }
 return p;
}
inline const Palette &CurrentPalette() {
    static const Palette system = palette(0);
    if (g_Config.iEasypspTheme == 1) return dark;
    if (g_Config.iEasypspTheme == 2) return light;
    return system;
}
static const unsigned char glyphs[][5]={
{126,17,17,17,126},
{127,73,73,73,54},
{62,65,65,65,34},
{127,65,65,34,28},
{127,73,73,73,65},
{127,9,9,9,1},
{62,65,65,81,114},
{127,8,8,8,127},
{0,65,127,65,0},
{32,64,65,63,1},
{127,8,20,34,65},
{127,64,64,64,64},
{127,2,12,2,127},
{127,4,8,16,127},
{62,65,65,65,62},
{127,9,9,9,6},
{62,65,81,33,94},
{127,9,25,41,70},
{38,73,73,73,50},
{1,1,127,1,1},
{63,64,64,64,63},
{31,32,64,32,31},
{127,32,24,32,127},
{99,20,8,20,99},
{3,4,120,4,3},
{97,81,73,69,67},
{62,81,73,69,62},
{0,66,127,64,0},
{66,97,81,73,70},
{33,65,69,75,49},
{24,20,18,127,16},
{39,69,69,69,57},
{60,74,73,73,48},
{1,113,9,5,3},
{54,73,73,73,54},
{6,73,73,41,30},
{0,0,0,0,0},
{0,0,54,0,0},
{0,0,96,0,0},
{35,19,8,100,98},
{32,16,8,4,2},
{8,8,8,8,8},
};
static unsigned contrast(unsigned c){
 auto channel=[](unsigned n){
  float v=(n&255)/255.f;
  return v<=.04045f?v/12.92f:std::pow((v+.055f)/1.055f,2.4f);
 };
 const float lum=.2126f*channel(c>>16)+.7152f*channel(c>>8)+.0722f*channel(c);
 return lum>.20f?0x17171c:0xfffcf6;
}
static const unsigned char* glyph(unsigned char c){
 static const unsigned char lower[][5]={
 {32,84,84,84,120},{127,72,68,68,56},{56,68,68,68,32},{56,68,68,72,127},
 {56,84,84,84,24},{8,126,9,1,2},{12,82,82,82,62},{127,8,4,4,120},
 {0,68,125,64,0},{32,64,68,61,0},{127,16,40,68,0},{0,65,127,64,0},
 {124,4,24,4,120},{124,8,4,4,120},{56,68,68,68,56},{124,20,20,20,8},
 {8,20,20,24,124},{124,8,4,4,8},{72,84,84,84,32},{4,63,68,64,32},
 {60,64,64,32,124},{28,32,64,32,28},{60,64,48,64,60},{68,40,16,40,68},
 {12,80,80,80,60},{68,100,84,76,68}};
 if(c>='a'&&c<='z')return lower[c-'a'];
 const char* orig="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 :.%/-";
 if(auto pos=strchr(orig,c))return glyphs[pos-orig];
 const char* extra="!@#$^&*()_=+[]{}\\|;'\",<>?\x60~";
 static const unsigned char bits[][5]={
 {0,0,95,0,0},{62,65,93,85,30},{20,127,20,127,20},{36,42,127,42,18},
 {4,2,1,2,4},{54,73,85,34,80},{20,8,62,8,20},{0,28,34,65,0},{0,65,34,28,0},
 {64,64,64,64,64},{20,20,20,20,20},{8,8,62,8,8},{0,127,65,65,0},{0,65,65,127,0},
 {8,54,65,65,0},{0,65,65,54,8},{2,4,8,16,32},{0,0,127,0,0},{0,64,54,0,0},
 {0,0,3,0,0},{0,3,0,3,0},{0,64,48,0,0},{8,20,34,65,0},{0,65,34,20,8},
 {2,1,81,9,6},{0,1,2,4,0},{8,4,8,16,8}};
 auto pos=strchr(extra,c);
 return pos?bits[pos-extra]:bits[24];
}
}  // namespace easypsp_classic
