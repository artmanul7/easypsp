// SPDX-License-Identifier: GPL-2.0-or-later
// Included inside namespace UI. Retain the PPSSPP TextEdit and dialog result handling.
namespace classic_keys {
using easypsp_classic::CurrentPalette;
static constexpr char rows[][41] = {
    "1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM,._",
    "1234567890qwertyuiopasdfghjkl-zxcvbnm,._",
    "!@#$%^&*()-_=+[]{}\\|;:'\",.<>/?\x60~12345678"
};

static std::string Caption(int index, SoftKeyboardState mode) {
    if (index < 40) return std::string(1, rows[(int)mode][index]);
    if (index == 41 && mode == SoftKeyboardState::Symbols) return "ABC";
    static const char *names[] = {"Shift","#+=","Space","Del","Cancel","OK","Left","Right"};
    return names[index-40];
}

struct Pixels {
    UIContext &dc;
    Bounds area;
    void Rect(int x,int y,int w,int h,unsigned rgb) const {
        auto color = 0xff000000u | ((rgb & 255)<<16) | (rgb & 0xff00) | (rgb>>16);
        dc.FillRect(Drawable(color),Bounds(area.x+area.w*x/640,area.y+area.h*y/480,area.w*w/640,area.h*h/480));
    }
    void Text(int x,int y,std::string_view text,int size,unsigned ink) const {
        x-=(6*(int)text.size()-1)*size/2;
        y-=7*size/2;
        for (unsigned char ch : text) {
            const auto *mask=easypsp_classic::glyph(ch);
            for (int i=0;i<5;i++) {
                for (int row=0;row<7;) {
                    if (!(mask[i] & (1<<row))) { ++row; continue; }
                    const int start=row;
                    while (row<7 && (mask[i] & (1<<row))) ++row;
                    Rect(x+i*size,y+start*size,size,(row-start)*size,ink);
                }
            }
            x+=6*size;
        }
    }
};

class ClassicKey : public Button {
public:
    ClassicKey(int i,SoftKeyboardState *mode) : Button(Caption(i,*mode)),index(i),mode_(mode) {}
    const int index;
    Bounds panel{};
    std::string CurrentCaption() const { return Caption(index,*mode_); }
    std::string DescribeText() const override { return CurrentCaption(); }

    void Draw(UIContext &dc) override {
        const auto &p=CurrentPalette();
        const bool active=HasFocus() || down_;
        const auto ink=active?easypsp_classic::contrast(p[7]):p[6];
        Pixels pixels{dc,panel};
        if (index>=46) {
            int x=500+(index-46)*63;
            pixels.Rect(x,18,57,54,active?p[7]:p[5]);
            if(!active)pixels.Rect(x+2,20,53,50,p[2]);
            for(int i=-7;i<=7;i++)
                pixels.Rect(x+(index==46?22+abs(i):29-abs(i)),45+i,4,2,active?ink:p[7]);
            return;
        }
        int count=index>=40?6:10;
        int col=index%10, x=10+col*620/count, y=96+(index/10)*74;
        int w=(col+1)*620/count-col*620/count;
        pixels.Rect(x+3,y+3,w-6,68,active?p[7]:p[5]);
        if(!active)pixels.Rect(x+5,y+5,w-10,64,p[2]);
        pixels.Text(x+w/2,y+37,CurrentCaption(),index<40?4:2,ink);
    }
private:
    SoftKeyboardState *mode_;
};

class Board : public AnchorLayout {
public:
    Board(TextEdit *field,bool secret,std::string_view title)
        : AnchorLayout(new LayoutParams(FILL_PARENT,FILL_PARENT)), field_(field), secret_(secret) {
        label_=secret ? "Password" : std::string(title);
        if(label_.empty()) label_="Input";
        if(label_.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ ")!=std::string::npos)
            label_="Input";
        if(label_.size()>9) label_=label_.substr(0,6)+"...";
        field->SetVisibility(V_GONE);
        Add(field);
    }
    void Layout() override {
        for(int i=0;i<48;i++) {
            auto *key=static_cast<ClassicKey*>(GetViewByIndex(i+1));
            const int count=i>=40?6:10;
            const int x=i<46?10+(i%10)*620/count:500+(i-46)*63;
            const int y=i<46?96+i/10*74:18;
            const int w=i<46?10+(i%10+1)*620/count-x:57;
            key->panel=bounds_;
            key->SetBounds(Bounds(bounds_.x+bounds_.w*x/640,bounds_.y+bounds_.h*y/480,
                bounds_.w*w/640,bounds_.h*(i<46?74:54)/480));
        }
    }
    void Draw(UIContext &dc) override {
        const auto &p=CurrentPalette();
        Pixels pixels{dc,bounds_};
        pixels.Rect(0,0,640,480,p[0]);
        pixels.Rect(14,12,612,66,p[2]);
        pixels.Rect(134,22,2,44,p[5]);
        pixels.Text(72,45,label_,2,p[6]);
        const auto &value=field_->GetText();
        int caret=0;
        std::string visible;
        for(size_t i=0;i<value.size();i++) {
            auto ch=(unsigned char)value[i];
            if((ch&0xc0)==0x80)continue;
            if((int)i<field_->CaretOffset())++caret;
            visible+=secret_?'*':ch>=32 && ch<127?char(ch):'?';
        }
        int start=std::max(0,caret-17);
        visible=visible.substr(start,18);
        pixels.Text(318,45,visible,3,p[6]);
        pixels.Rect(318-9*(int)visible.size()+18*(caret-start)+1,32,3,26,p[7]);
        AnchorLayout::Draw(dc);
    }
private:
    TextEdit *field_;
    bool secret_;
    std::string label_;
};
}

UI::Margins TextEditPopupScreen::RootMargins() const {
    return easypsp_keyboard::route ? UI::Margins(0) : PopupScreen::RootMargins();
}

void TextEditPopupScreen::CreateViews() {
    if (!easypsp_keyboard::route) {
        PopupScreen::CreateViews();
        return;
    }
    textEditValue_=*value_;
    edit_=new TextEdit(textEditValue_,Title(),placeholder_);
    edit_->SetMaxLen(maxLen_);
    edit_->SetPasswordMasking(passwordMasking_);
    auto *board=new classic_keys::Board(edit_,passwordMasking_,Title());
    root_=keyboard_=board;
    kbState_=SoftKeyboardState::Lower;
    for(int i=0;i<48;i++) {
        auto *key=board->Add(new classic_keys::ClassicKey(i,&kbState_));
        if(i==10) board->SetDefaultFocusView(key);
        key->OnClick.Add([this,i](EventParams &) {
            switch(i) {
            case 40: kbState_=kbState_==SoftKeyboardState::Upper?SoftKeyboardState::Lower:SoftKeyboardState::Upper; break;
            case 41: kbState_=kbState_==SoftKeyboardState::Symbols?SoftKeyboardState::Lower:SoftKeyboardState::Symbols; break;
            case 42: edit_->InsertAtCaret(" "); break;
            case 43: edit_->Backspace(); break;
            case 44: TriggerFinish(DR_CANCEL); break;
            case 45: TriggerFinish(DR_OK); break;
            case 46: edit_->MoveLeft(); break;
            case 47: edit_->MoveRight(); break;
            default: edit_->InsertAtCaret(classic_keys::Caption(i,kbState_).c_str()); break;
            }
        });
    }
}

