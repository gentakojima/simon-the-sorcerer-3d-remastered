/* Options opens a reference spread. The same three index tabs and page
   number stay in place when comparing bindings for different devices. */
static int guideSpreads(void) {return jb.learned?3:2;}

static void selectGuideTab(int tab) {
    jb.guideTab=tab;
    jb.clicked=jb.hover=jb.focus=0;
    jb.dirty=1;
}
static void openControlGuide(int click) {
    /* The game loop is paused, so detectar() may still describe the device
       used to open the book. Check the actual confirm button and use the
       layout selected in the book, even before settings have been saved. */
    int layout=valores[6]-'0',tab=click?JMOUSE:JKEYBOARD;
    jb.guidePad=layout?layout:GENERICO;
    for (DWORD i=0;i<XUSER_MAX_COUNT;i++) {
        XINPUT_STATE state;
        if (XInputGetState(i,&state)) continue;
        jb.guidePad=modelo(i,layout);
        if (!click && state.Gamepad.wButtons&(XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_DPAD_LEFT|XINPUT_GAMEPAD_DPAD_RIGHT))
            tab=JPAD;
        break;
    }
    jb.learned=controlProgress(jb.inGame);
    if (!fairyGuide && !fairyHints) jb.learned&=~CONTROL_FAIRY;
    jb.guidePage=0;
    prepareGuideDesk();
    selectGuideTab(tab);
}

typedef struct {
    unsigned unlock;
    const char *action,*key,*description;
    const Hint *button;
} ControlLesson;

static void lessonText(HDC dc,int x,int y,const ControlLesson *lesson) {
    WCHAR text[256];
    const Hint *button=lesson->button;
    int face=button?button->face:0;
    localized(text,256,lesson->action);
    inscription(dc,cajaLibro(x,y,face?274:175,49),text,33,inkRed,1,DT_LEFT);
    if (face) {
        int d=libroH*44/1000;
        RECT r=cajaLibro(x+291,y+2,0,0);
        r.right=r.left+d;r.bottom=r.top+d;
        HFONT font=journalFont(29,1);
        HGDIOBJ old=SelectObject(dc,font);
        faceKey(dc,r,face-1,jb.guidePad);
        SelectObject(dc,old);DeleteObject(font);
    } else {
        bindingLabel(text,256,button?hintKey(button,jb.guidePad):lesson->key,
                     jb.guideTab==JPAD?jb.guidePad:TECLADO);
        inscription(dc,cajaLibro(x+178,y,141,49),text,28,inkBrown,1,DT_RIGHT);
    }
    localized(text,256,lesson->description);
    inscription(dc,cajaLibro(x,y+47,321,112),text,27,inkBrown,0,DT_WORDBREAK|DT_LEFT);
}

static void journalControls(HDC dc) {
    int mouse=jb.guideTab==JMOUSE,keyboard=jb.guideTab==JKEYBOARD;
    int padLayout=jb.guidePad;
    const char *historyButton=padLayout==XBOX?"View":padLayout==SONY?"Create / Share":
                              padLayout==NINTENDO?"−":"Back";
    const char *directions=cameraControls?
        "Move towards that side of the screen. Keep holding through a camera cut to stay on course.":
        "Up moves forward and down backs up. Left and right turn Simon in place.";
    const ControlLesson lessons[]={
        {0,"Move",mouse?"Click":keyboard?"Arrows":"Left stick / D-pad",
            mouse?(runOnClick?"Click the ground to run there. Double-click to walk.":"Click the ground to walk there. Double-click to run."):
            keyboard || !cameraControls?directions:"Tilt gently to walk, push farther to run. The D-pad moves at full speed.",NULL},
        {0,mouse?"Pathfinding":"Walk",mouse?"Click":"Shift",
            mouse?"Click beyond an open doorway to cross it. Simon finds a route around obstacles.":
            keyboard?"Hold while moving to walk. Release to run.":"Hold the trigger to walk even at full tilt. Release to run.",
            mouse || keyboard?NULL:padHelp+6},
        {0,keyboard?"Settings":"Camera",mouse?"Right drag":keyboard?"F2":"Right stick",
            mouse?"Hold the right button and drag to turn the camera outdoors, even while moving.":
            keyboard?"Open Options and change Movement to switch between camera-relative and tank controls.":
            "Turn the camera outdoors while you move. This needs camera-relative movement.",NULL},
        {0,"Action",mouse?"Click":"Enter",
            mouse?"The hat lights up over a target. Click to approach it and perform the suggested action.":
            "Face a person or object and press to talk, pick it up or interact.",mouse || keyboard?NULL:padHelp},
        {0,"Examine",mouse?"Hold left":"X",
            mouse?"Hold over an object, slide to Examine and release. A click on the eye examines a nearby target.":
            "Face an object and press to hear Simon describe it.",mouse || keyboard?NULL:padHelp+1},
        {0,"Use",mouse?"Right click":"Alt",
            mouse?"Right-click the hand to use what Simon holds. For a target, hold the left button over it and choose Use.":
            "Hold an item, face the target and press to use it. Some items work on their own.",mouse || keyboard?NULL:padHelp+2},

        {0,"Book",mouse?"Click":"Space",
            mouse?"Click the hand at the top right to open the book. Click an item to hold it.":
            keyboard?"Select an item with the arrows and press Enter to hold it. Space closes the book.":
            "Choose an item with the D-pad and confirm with the bottom button. Press the top button again to close.",mouse || keyboard?NULL:padHelp+3},
        {0,"Change item",mouse?"Wheel":"C",
            mouse?"Scroll over the hand to change items without opening the book.":
            keyboard?"Cycle through your items. Hold Shift to go in reverse.":
            "Use the shoulder buttons to cycle through the items in your hand.",mouse || keyboard?NULL:padHelp+4},
        {0,"Combine",mouse?"Drag":"X",
            mouse?"Drag one item onto another. Or click the first and right-click the second.":
            keyboard?"Hold the first item with Enter. Highlight the second and press X to combine them.":
            "Hold the first item with the bottom button. Highlight the second and press the left face button.",mouse || keyboard?NULL:padHelp+1},
        {0,"Saves",mouse?"Click":"Esc",
            mouse?"Click the hand and choose Saves. Select a slot, then save or load.":
            "Choose a slot, move right to the actions and confirm to save or load.",mouse || keyboard?NULL:padHelp+8},
        {0,"Dialogue",mouse?"Click":"Enter",
            "Tap to advance a line. Hold until the ring fills to skip the scene. Choose a reply to continue.",
            mouse || keyboard?NULL:padHelp},
        {0,"History",mouse?"Middle click":keyboard?"H":historyButton,
            mouse?"Hold the wheel during play or press it during dialogue to read recent lines, including skipped ones.":
            keyboard?"Read recent lines, including skipped ones. Turn pages with the arrows.":
            "Review recent lines, including skipped ones. Turn pages with the D-pad.",NULL},

        {CONTROL_SPRINT,"Sprint",mouse?"Middle click":"Caps Lock",
            mouse?"Press the wheel on a destination to sprint. Simon slows down as he arrives.":
            keyboard?"Press to toggle sprint, then move. Press again to return to normal speed.":
            "Press the left stick to toggle sprint. Push it all the way to reach top speed.",mouse || keyboard?NULL:padHelp+9},
        {CONTROL_LOOK,"Look",mouse?"Hold left":"Tab",
            mouse?"Hold the left button over the eye and choose Look. Move the mouse to look around. Click to finish.":
            keyboard?"Hold Tab and use the arrows to look around. Release Tab to return.":
            "Hold the trigger and move the right stick to look around. Release the trigger to return.",mouse || keyboard?NULL:padHelp+5},
        {CONTROL_CROUCH,"Crouch",mouse?"Hold left":"Z",
            mouse?"Hold over the eye and choose Crouch. Click to crawl, drag with the right button to turn. Press the wheel to stand.":
            keyboard?"Press to crouch or stand. When crouched, up and down crawl, left and right turn.":
            "Press the right stick to crouch or stand. Use the left stick to crawl forward, back up or turn.",mouse || keyboard?NULL:padHelp+7},
        {CONTROL_FAIRY,"Fairy",mouse?"Hold left":keyboard?"G":summonBinding(padLayout),
            mouse?"Hold the left button and choose Call the Fairy Godmother for a hint or, in the forest, directions.":
            keyboard?"Call the Fairy Godmother for a hint. In the forest, she can also lead you.":
            "Hold the trigger and tap the other button for a hint. In the forest, the fairy can also lead you.",NULL},
        {CONTROL_CHAKARA,"Chakara",mouse?"Right click":"Alt",
            mouse?"Equip it and right-click the hand. Move to aim, click to throw and right-click to finish.":
            keyboard?"Equip it and press Alt. Aim with the arrows, throw with Enter and press Alt again to finish.":
            "Equip it and press the right face button. Aim with the left stick, throw with the bottom button and press the right face button again to finish.",mouse || keyboard?NULL:padHelp+2},
        {CONTROL_DETECTOR,"Metal detector",mouse?"Right click":"Alt",
            "Equip it and use it to start or stop searching. Walk slowly. More lit segments mean metal is closer.",
            mouse || keyboard?NULL:padHelp+2}
    };
    const char *headings[]={"Movement","Actions","Inventory","Book & dialogue","Skills","Special actions"};
    _Static_assert(sizeof lessons/sizeof *lessons==3*sizeof headings/sizeof *headings,"Three lessons per page");
    for (int side=0;side<2;side++) {
        int column=2*jb.guidePage+side,x=side?538:142,row=0;
        for (int i=0;i<3;i++) {
            const ControlLesson *lesson=&lessons[column*3+i];
            if (lesson->unlock && !(jb.learned&lesson->unlock)) continue;
            if (!row) journalHeading(dc,side,headings[column]);
            int y=243+169*row++;
            if (row>1) journalLine(dc,x+8,y-5,301,inkGold);
            lessonText(dc,x,y,lesson);
        }
        if (!row) {
            ornament(dc,x+93,410,135,8,inkGold);
            WCHAR message[256];localized(message,256,"More controls appear here as you learn them.");
            inscription(dc,cajaLibro(x+26,428,269,155),message,30,inkBrown,0,DT_WORDBREAK|DT_CENTER);
            ornament(dc,x+93,600,135,8,inkGold);
        }
    }
    ornament(dc,153,762,298,5,inkGold);
    WCHAR controls[256];localized(controls,256,"Left/right switch tabs. Up/down turn pages.");
    inscription(dc,cajaLibro(140,771,324,74),controls,24,inkBrown,0,DT_WORDBREAK|DT_CENTER);
    journalPager(dc,1,jb.guidePage,guideSpreads(),"Previous","Next");
}
