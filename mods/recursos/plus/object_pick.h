/* 091. The script's interaction point can be on the edge of a door,
   behind a sign or at the base of a large statue. Approach the surface
   the player chose, staying inside the object's horizontal reach. */
static NavTarget objectApproach(NavTarget hit,NavPoint focus,NavPoint player) {
    hit.focus=focus;
    float reach=navClamp(hit.range*.66f,36,128);
    NavPoint d=minusPoint(hit.goal,focus);
    float gap=hypotf(d.x,d.y);
    if (gap>reach) {
        hit.goal.x=focus.x+d.x*reach/gap;
        hit.goal.y=focus.y+d.y*reach/gap;
    }
    /* A floor switch can be just below the floor's collision surface. */
    if (hit.base.z<player.z && player.z-hit.base.z<30) hit.base.z=player.z;
    return hit;
}
/* Only a live focus slot authorizes an action. X advances its cursor
   before choosing the object, unlike Action and Use. */
static int interactionSlot(int primary,int secondary,int examine) {
    int slot=primary?1:secondary?2:0;
    return slot?slot-examine:-1;
}
