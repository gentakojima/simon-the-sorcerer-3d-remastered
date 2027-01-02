/* 103. Reconstruct the open tasks from the chapter script, without a
   second quest log. Several puzzles can be solved in either order. The
   script removes ingredients when used, so check the result first. */
#include "guide_stops.h"

/* Identify subjects and physical destinations independently. Some
   questions have no journey, and several answers share a location. */
typedef enum {
    TASK_COINS, TASK_FIND, TASK_CASH, TASK_JOIN, TASK_COUNT, TASK_GATE, TASK_ROPE,
    TASK_SHOT, TASK_GUN, TASK_GNOME, TASK_CHILLI, TASK_BRIDGE, TASK_SIGN,
    TASK_PARTS, TASK_DETECTOR, TASK_FIELD, TASK_DIG, TASK_SHINE, TASK_JAR,
    TASK_COW, TASK_CANDY, TASK_BELL, TASK_NEEDLE, TASK_BUTTER, TASK_RECIPE,
    TASK_FROG, TASK_BREW, TASK_MINE, TASK_DYNAMITE, TASK_FISH
} HintTask;
typedef struct { HintTask task; int place,answerPlace; const char *clue,*answer; } HintTopic;
enum { HINT_CAPACITY=24 };
typedef struct { const char *goal; int count; HintTopic topic[HINT_CAPACITY]; } HintList;

static void hintWithRoute(HintList *list,HintTask task,int place,int answerPlace,const char *clue,const char *answer) {
    if (list->count<(int)(sizeof list->topic/sizeof *list->topic))
        list->topic[list->count++]=(HintTopic){task,place,answerPlace,clue,answer};
}

static void hintAdd(HintList *list,HintTask task,int place,const char *clue,const char *answer) {
    hintWithRoute(list,task,place,place,clue,answer);
}

static int hintButterflyStop(int full) {
    if (full && !hintOwn("EmperorJar")) return GUIDE_COLLECTOR;
    if (!hintBit(422) && !hintOwn("ButterflyBook")) return GUIDE_BOOK;
    if (!hintBit(284)) return GUIDE_NONE; /* read the book in hand */
    return full?GUIDE_COLLECTOR:GUIDE_MEADOW;
}

static const char *hintButterfly(int full) {
    if (full && !hintOwn("EmperorJar")) return "Talk to the butterfly collector to sell your catch and empty the jar. You can only carry one butterfly at a time.";
    if (!hintBit(422) && !hintOwn("ButterflyBook")) return "Walk up behind the collector and take the book from his back pocket. Read it before selling him a Purple Emperor.";
    if (!hintBit(284)) return "Hold the butterfly book, close the inventory and use the book before selling. A Purple Emperor is worth 250 groats!";
    return full?"Take the Purple Emperor to the collector. Use what you read in his book to insist on 250 groats.":
        "Equip the net in the meadow opposite the collector. Swing as a butterfly crosses the hoop. Sell one at a time. Smaller catches pay too.";
}

static int hintCoinStop(void) {
    int west=!hintBit(424) || !hintBit(425);
    if (!hintBit(478) && (FLAG(242)==1 || (!west && hintBit(426)))) return GUIDE_RESERVOIR;
    if (!hintBit(426)) return GUIDE_FIELD;
    if (west) return hintBit(424)?GUIDE_HAY_EAST:GUIDE_HAY_WEST;
    return GUIDE_NONE;
}

static void hintMoney(HintList *list,int net,int jar,int butterfly,int detector) {
    /* The jar is lost for good when it becomes the fishing bomb. Each
       of the four coin deposits works just once, for a variable sum. */
    if (net && (jar || butterfly)) {
        hintAdd(list,TASK_COINS,hintButterflyStop(butterfly),
                "Don’t take the collector’s word for what a butterfly is worth. He keeps a price guide very close.",
                hintButterfly(butterfly));
    }
    int field=hintCoinStop();
    if (detector && field!=GUIDE_NONE) {
        const char *find;
        if (field==GUIDE_RESERVOIR)
            find="Use the detector by the pair of trees near the Pointless Bridge, on the shore of the reservoir.";
        else if (field==GUIDE_FIELD)
            find="Sweep the ploughed field near the man in the hole with the detector. Switch it back on after each find.";
        else
            find="Search the hayfield beyond the Lonely Hut with the detector. There are two separate caches. Switch it back on after each find.";
        hintAdd(list,TASK_FIND,field,
                "People drop money in fields and by the water. Lucky for you, Simon.",
                find);
    } else if (detector && !jar && !butterfly && (FLAG(205)>0 || !FLAG(227))) {
        hintAdd(list,TASK_CASH,FLAG(205)>0?GUIDE_TEMPLE:GUIDE_ACRE,
                "One person’s rubbish is another’s spending money.",
                "Return empty cans to the trader at the temple. If you haven’t met Lord Fnar yet, try apologising to him in the white tent at Acre Gap.");
    }
}

static void hintRegistration(HintList *list,int butterflyStop,int canAskForWork) {
    /* Once inside the grounds don't send Simon back out to the road
       when he asks where to enter the contest without the full fee. */
    int desk=hintGroats()>=50 || hintBit(369) || hintBit(330) || FLAG(234)>0;
    /* Bit 256 is set before Simon actually picks up the detector. Only
       recommend equipment he can use with his current inventory. */
    /* A clue points to the clerk. After the full answer, take Simon to
       the next step without adding an unseen place to the travel menu. */
    int place=desk?GUIDE_DESK:GUIDE_ACRE,next=place;
    const char *answer;
    if (hintGroats()>=50)
        answer="At Acre Gap, enter the big red tent and speak to the clerk at the desk. Pay 50 groats to enter and keep the bowl.";
    else if (butterflyStop!=GUIDE_NONE) {
        next=butterflyStop;
        answer="Entry costs 50 groats. Sell butterflies to the collector until you have enough, then pay the clerk in the big red tent.";
    } else if (hintOwn("MetalDetector") && hintCoinStop()!=GUIDE_NONE) {
        next=hintCoinStop();
        answer="Entry costs 50 groats. Use your detector to find buried coins, then pay the clerk in the big red tent.";
    } else if (canAskForWork) {
        next=GUIDE_COLLECTOR;
        answer="Entry costs 50 groats. Try looking for work through the little gate by the big tree at the crossroads. Then pay the clerk in the big red tent.";
    } else
        answer="Entry costs 50 groats. Once you have enough, pay the clerk in the big red tent at Acre Gap.";
    hintWithRoute(list,TASK_JOIN,place,next,
            "Stealing the trophy will just set off the alarm. Ask the clerk in the big tent how to win it.",answer);
}

static void hintObjectives(HintList *list) {
    *list=(HintList){0};
    if (hintChapter()!=2) {
        list->goal="I haven’t worked out the hints for this chapter yet, Simon. I can help you with Chapter Two.";
        return;
    }
    int crossed=hintBit(318) && FLAG(240)>=65 && !hintBit(355);
    int prize=hintBit(318) || hintOwn("Trophy") || hintBit(368);
    list->goal=crossed?"The way to Poliganis is open. One last step, Simon!":
        prize && hintBit(315)?"You’ve won! Now you need to get across the gorge to Poliganis.":
        hintBit(315)?"The count wants the trophy. What’s giving you trouble?":"You need to reach Poliganis. Which part are you stuck on?";
    if (prize) {
        /* Flag 240 counts balancing steps. A fall leaves it nonzero. */
        if (!hintBit(318)) hintAdd(list,TASK_COUNT,hintBit(315)?GUIDE_COUNT:GUIDE_BRIDGE,
            "The man on the other side of the gorge has something more useful than a trophy.",
            "Return to the broken bridge with the trophy. Talk to the count across the gorge so he can send a rope over.");
        else if (crossed) hintAdd(list,TASK_GATE,GUIDE_GATE,
            "You’ve made it across! Stay on this side of the gorge.",
            "Follow the passage beyond the rope to the city gate. Go through to enter Poliganis.");
        else hintAdd(list,TASK_ROPE,GUIDE_ROPE,
                "You kept the pole from that old sign. Watch which way you lean and correct each wobble with a tap.",
                "Use the rope at the broken bridge. Tap right first, then left, alternating against each tilt. The middle section is faster. If you fall, try again at the edge.");
        return;
    }
    /* Inventory combinations have no individual progress flags.
       A loaded tube supersedes all the ingredient and capture tasks. */
    if (hintOwn("LoadedGnomeGun")) {
        hintAdd(list,TASK_SHOT,GUIDE_RANGE,
            "Wait for your turn and stay behind the white line. A little sunshine will set things off.",
                hintBit(341)?"It’s your turn! Stand on the firing mark behind the white line and combine the telescope lens with the loaded launcher.":"Walk into the firing area at Acre Gap. When announced, stand on the firing mark behind the line and combine the lens with the loaded launcher. If time runs out, leave and re-enter.");
        return;
    }
    int greased=hintOwn("GreasedGnome"),caught=greased || hintOwn("StunnedGnome") || hintBit(311);
    int butter=greased || hintBit(322) || hintOwn("Butter");
    int gun=hintOwn("GnomeGun"),dynamite=hintBit(357) || hintOwn("Dynamite");
    int hammer=caught || hintBit(298) || hintOwn("WarHammer");
    int bell=caught || hintBit(466) || hintBit(308) || hintOwn("SoulBell");
    int clean=caught || hintOwn("CleanWasher");
    int detector=hintBit(256) || hintOwn("MetalDetector");
    int dug=clean || hintBit(352) || hintOwn("RustyWasher");
    int lens=hintBit(275) || hintOwn("Telescopelens");
    int jar=hintOwn("SpecimenJar"),net=hintOwn("ButterflyNet");
    int butterfly=hintOwn("AdonisJar") || hintOwn("PeacockJar") || hintOwn("PaintedLadyJar") ||
                  hintOwn("ViceroyJar") || hintOwn("EmperorJar");
    int bomb=hintBit(454) || hintOwn("DynamiteJar");
    int brewed=butter || hintBit(321) || hintBit(351) || hintOwn("MagicBeans");
    int cola=hintOwn("ColaFull");
    int cans=(!clean)+(!brewed && !hintBit(360))-cola;
    int entered=hintBit(317) || hintOwn("WoodenBowl") || hintBit(338);
    int needCash=hintGroats()<(entered?0:50)+(cans>0?5*cans:0);
    int cave=dynamite || hammer || hintBit(294);
    int cottage=hintBit(413);
    int recipe=hintBit(343);
    int chilli=hintBit(338) || hintOwn("ChillieBeans") || hintBit(361);
    int frog=hintBit(350) || hintOwn("FrogSweat") || hintBit(359);
    int metFrog=hintBit(349) || hintOwn("Frog") || frog;
    int sign=hintBit(312) || hintOwn("WoodwormSign");

    /* Put actions that can be taken immediately near the top. */
    const char *launcher=NULL;
    if (greased && gun) launcher="Combine the greased gnome with the tube containing dynamite. Now you’re ready to compete.";
    else if (caught && !greased && butter) launcher="Combine the butter with the stunned gnome in your inventory so he’ll slide into the tube.";
    else if (!gun && dynamite && lens) launcher="Combine unlit dynamite with the telescope tube. Save the lens for the firing line.";
    if (launcher) hintAdd(list,TASK_GUN,GUIDE_NONE,
                "A hollow tube, a charge and a gnome. You’ll need something slippery to make them fit.",
                launcher);
    if (!caught && hammer && bell && clean) {
        hintAdd(list,TASK_GNOME,GUIDE_TREE,
            "Gnomes love shiny things. You’ll need a lure, something to drop over a gnome and something to strike it with.",
                hintBit(310)?"Lift the bell now and take the stunned gnome.":
                hintBit(308)?"Leave the bell where it is! Strike it with the dwarf’s hammer before you lift it or the gnome will escape.":
                hintBit(378)?"Quick! Use the bell on the gnome before he gets away. If he escapes, use the washers on the same house again.":"Crouch and open the door of the biggest tree by the river. Crawl in. Use the shiny washers on the mushroom house immediately to your right, then quickly put the bell over the gnome.");
    }
    int contest=hintBit(369) || hintBit(315) || hintGroats()>=50;
    int sell=butterfly?GUIDE_COLLECTOR:net && jar?GUIDE_MEADOW:GUIDE_NONE;
    int canAskForWork=!net && !jar && !butterfly && !bomb && !hintBit(301) && !hintBit(302);
    if (!entered && contest) hintRegistration(list,sell,canAskForWork);
    if (entered && !chilli && !brewed)
        hintAdd(list,TASK_CHILLI,GUIDE_CHILLI,
                "The entry fee includes lunch. I seem to remember there’s something you hate in it.",
                "Use your wooden bowl on the pot of chilli beside the contest clerk. Simon will pick out the kidney beans.");
    if (!dug && !sign) hintAdd(list,TASK_SIGN,GUIDE_SIGN,
                "Even a warning about woodworm has its uses. Look along the road from the temple.",
                "Take the path to Poliganis from the temple. Examine the wooden warning sign near the beach. The woodworms will do the rest.");
    if (!hintBit(315))
        hintAdd(list,TASK_BRIDGE,GUIDE_BRIDGE,
                "They call it the safest bridge in the world. I’d ask someone on the far bank for a second opinion.",
                "Follow the road uphill past the talking sign to the broken bridge. Talk to the count across the gap. He’ll help you cross in return for a trophy.");
    if (!lens && (!gun || !hammer)) hintAdd(list,TASK_PARTS,GUIDE_TEMPLE,
                "The best view is at the top of the temple. Try the instrument up there.",
                "Return to the Temple of Life. Climb the outside of the pyramid and use the telescope by the bell. You’ll keep the lens and tube.");
    if (!detector && (!dug || needCash)) {
        int met=FLAG(213)>0;
        hintAdd(list,met?TASK_DETECTOR:TASK_FIELD,met?GUIDE_HOLE:GUIDE_HUNTER,
            met?"Remember how you got that peach down from the tree? Let’s see if the trick works the other way up.":
                "Hear someone shouting for help near the waterfall? There’s a field with a very deep hole nearby.",
                met?"Stand at the edge of the hole. Centre the black box just below the man’s hand on the screen and throw the Chakara. Give his thumb a break, Simon.":"Take the gate near the waterfall and the ring of stones. Approach the hole, speak to the man and agree to help him.");
    }
    if (!dug && detector && sign)
        hintAdd(list,TASK_DIG,GUIDE_STONES,
                "Why would anyone arrange stones in a ring? Try listening for metal in the middle.",
                hintBit(423)?"Look down at the six-sided patch in the stone circle. Use the woodworm sign on it to dig up the chest.":"Equip the detector and sweep the centre of the stone circle by the waterfall. Follow the faster beeps until Simon puts it away and a patch of earth appears.");
    if (dug && !clean) hintAdd(list,TASK_SHINE,cola?GUIDE_NONE:GUIDE_TEMPLE,
                "I wouldn’t drink that stuff they sell at the temple. It’ll strip the rust off anything.",
                cola?"Combine a full can of Choker Cola with the rusty washers in your inventory. Keep the shiny washers for the gnomes.":"Buy a can of Choker Cola for 5 groats at the temple shop. Return empty cans to the trader for a groat each.");

    if (!hammer && !jar && !butterfly && !bomb && !hintBit(301) && !hintBit(302))
        hintAdd(list,TASK_JAR,GUIDE_COLLECTOR,
                "The butterfly collector needs an assistant. You’ll want his jar even if you’re rich.",
                "At the big crossroads tree, go through the little gate and left into the collector’s field. Ask what he’ll pay you for catching butterflies.");
    if (needCash) hintMoney(list,net,jar,butterfly,detector);
    if (!entered && !contest) hintRegistration(list,sell,canAskForWork);

    /* The witch, cow and gnome branches interact. The book can be read
       too early, and the cauldron tracks each ingredient independently. */
    if (!brewed && !recipe && FLAG(214)==0)
        hintAdd(list,TASK_COW,GUIDE_FARM,
                "The farmer’s waiting for a witch. Find out what he wants before you go reading recipes.",
                "From the crossroads above the temple, take the road towards the waterfall. Enter the field on the right and talk to the farmer by Daisy until he asks for magic beans.");
    if (!cottage && (!brewed || !bell)) hintAdd(list,TASK_CANDY,GUIDE_SWEETS,
            "A trail of sweets near the gnomes’ tree leads to a very pink clearing. Be quick or it’ll vanish.",
            FLAG(242)==2?"Near the Lonely Hut, take the tunnel by the sleeping flowers to the river. Across from the gnomes’ tree, find three sweets by the fence. Sprint over them and the trail will start.":"Start at the fence by the gnomes’ tree. Sprint over all ten groups of sweets. Head for the trees, turn sharply left to the fence, then follow the tunnel mouth, rock, shore and phone box to the pink clearing.");
    if (!bell && (cottage || hintBit(347) || hintBit(244))) {
        if (hintBit(244) || hintBit(347) || hintOwn("Needle"))
            hintAdd(list,TASK_BELL,GUIDE_TEMPLE,
                "The bell keeper swears he’ll never fall asleep on duty. Care to test that?",
                hintBit(244)?"The priest is out of the way. Take the bell at the top of the pyramid.":"Climb the pyramid at the Temple of Life. Use the sleeping needle on the priest guarding the bell.");
        else hintAdd(list,TASK_NEEDLE,metFrog?GUIDE_CLOTHES:GUIDE_COTTAGE,
                "A spinning wheel in a witch’s cottage. What could possibly go wrong?",
                metFrog?"Search the hero’s clothes just outside the cottage and take the needle. The sleeping potion is still on it.":
                hintBit(346)?"Step outside the cottage. You might want to see what’s become of your hero.":
                "Inside the candy cottage, touch the spinning wheel’s needle. Once you wake up, go outside and search the clothes on the path.");
    }
    if (!butter && brewed) hintAdd(list,TASK_BUTTER,hintBit(321)?GUIDE_TEMPLE:GUIDE_FARM,
            "You need milk and a machine. You’ve seen a rather odd contraption in the temple grounds.",
        hintBit(320)?"Pick up the butter from the slot beside the lever in the temple cowshed.":
        hintBit(321)?"Go into the cowshed at the Temple of Life and pull the lever beside Daisy.":"Give the magic beans to the farmer in Daisy’s field. He’ll send the cow straight to the temple.");
    if (cottage && !brewed) {
        if (!recipe && FLAG(214)>0) hintAdd(list,TASK_RECIPE,GUIDE_COTTAGE,
                "That spell book makes more sense once you know what the farmer wants.",
                "Read the book on the corner table in the candy cottage, even if you’ve read it before. You need kidney beans, frog sweat and Choker Cola.");
        if (!frog && metFrog)
            hintAdd(list,TASK_FROG,GUIDE_COTTAGE,
                "Your little green friend looks cold. Where could you warm him up in the cottage?",
                "Use the frog on the oven door inside the candy cottage. Now you can squeeze its sweat into the cauldron.");
        if (recipe) {
            const char *step="Climb the ramp in the cottage and face the top of the cauldron. Add the kidney beans, sweaty frog and a full cola in any order. Only add what’s missing.";
            if (!hintBit(360) && !cola) step="Buy a can of Choker Cola for 5 groats at the temple shop. Return empty cans to the trader for a groat each.";
            else if (hintBit(359) && hintBit(360) && chilli) step="From the platform, add the kidney beans from the chilli to the cauldron.";
            else if (hintBit(359) && hintBit(361)) step="From the platform, pour a full can of Choker Cola into the cauldron.";
            else if (hintBit(360) && hintBit(361) && frog) step="From the platform, use the sweaty frog on the top of the cauldron.";
            hintAdd(list,TASK_BREW,!hintBit(360) && !cola?GUIDE_TEMPLE:GUIDE_COTTAGE,
                "The cauldron is taller than you are. You can reach the rim from the ramp.",
                step);
        }
    }

    if (!cave) hintAdd(list,TASK_MINE,hintBit(293)?(lens?GUIDE_FUSE:GUIDE_TEMPLE):GUIDE_MINE,
            "There’s a hidden path beyond the big rock by the shore. Don’t be afraid to get your feet wet.",
        !hintBit(293)?"From the candy cottage go right to the hint rock. Wade right through the shallows around it. Talk to the rocks blocking the cave until a fuse pokes out.":!lens?"Return to the Temple of Life. Climb the outside of the pyramid and use the telescope by the bell. You’ll keep the lens and tube.":"Use the telescope lens on the fuse sticking out of the rocks at the cave entrance. Sunlight will do the rest.");
    else if (!dynamite && !gun) hintAdd(list,TASK_DYNAMITE,GUIDE_POWDER,
                "The dwarf prince has a whole box of the stuff. Ask him about it.",
                "Go inside the cave you opened and take dynamite from the box. You’ll need it for fishing and for the contest.");
    else if (!hammer && (jar || butterfly || bomb || hintBit(301) || hintBit(302))) {
        const char *meal;
        int fish=GUIDE_LADDER;
        if (hintBit(302) || hintOwn("SteamedFish")) {meal="Give the cooked fish to the dwarf prince at the cave. He’ll hand over his hammer.";fish=GUIDE_PRINCE;}
        else if (hintBit(301)) {meal="Climb down from the diving board and pick up the cooked fish at the water’s edge.";fish=GUIDE_FISH;}
        else if (bomb) meal="Climb the diving board at the beach, walk right to the tip and use the jar of lit dynamite.";
        else if (butterfly) {meal=hintButterfly(1);fish=hintButterflyStop(1);}
        else if (hintBit(299) || hintOwn("LitDynamite")) {
            meal="Combine the lit dynamite with the empty specimen jar in your inventory. You won’t be able to catch more butterflies, so sell what you need first.";
            fish=GUIDE_NONE;
        }
        else meal="At the beach climb the diving board ladder. Combine dynamite with the telescope lens, then put the lit stick in the empty specimen jar.";
        hintAdd(list,TASK_FISH,fish,
                "The prince likes his fish cooked. What if you could catch it and cook it in the same splash?",
                meal);
    }
}
