#include "emovearoundaction.h"

#include "characters/echaracter.h"
#include "engine/egameboard.h"
#include "erand.h"

eMoveAroundAction::eMoveAroundAction(eCharacter* const c,
                                     const int startX, const int startY,
                                     const stdsptr<eWalkableObject>& walkable) :
    eMoveAction(c, walkable, eCharActionType::moveAroundAction) {
    mStartTX = startX;
    mStartTY = startY;
}

eMoveAroundAction::eMoveAroundAction(eCharacter* const c) :
    eMoveAroundAction(c, 0, 0, nullptr) {}

void eMoveAroundAction::increment(const int by) {
    mRemTime -= by;
    const auto home = ranchStartTile();
    eMoveAction::increment(by);
    if(!home) return;

    const auto c = character();
    const auto tile = c->tile();
    if(!tile || tile->underBuilding() == home->underBuilding()) return;
    // An older save can contain a horse or a pending step in another pen.
    c->changeTile(home);
    c->setX(0.5);
    c->setY(0.5);
    setState(eCharacterActionState::finished);
}

eTile* eMoveAroundAction::ranchStartTile() const {
    const auto walkable = walkableObject();
    if(!walkable || walkable->type() != eWalkableObjectType::ranch) return nullptr;
    const auto home = board().tile(mStartTX, mStartTY);
    if(!home || home->underBuildingType() != eBuildingType::horseRanchEnclosure) {
        return nullptr;
    }
    return home;
}

void eMoveAroundAction::setTime(const int t) {
    mRemTime = t;
}

void eMoveAroundAction::setMaxDistance(const int md) {
    mMaxDist = md;
}

void eMoveAroundAction::read(eReadStream& src) {
    eMoveAction::read(src);
    src >> mStartTX;
    src >> mStartTY;
    src >> mMaxDist;
    src >> mRemTime;
}

void eMoveAroundAction::write(eWriteStream& dst) const {
    eMoveAction::write(dst);
    dst << mStartTX;
    dst << mStartTY;
    dst << mMaxDist;
    dst << mRemTime;
}

eCharacterActionState eMoveAroundAction::nextTurn(eOrientation& turn) {
    if(mRemTime <= 0) {
        return eCharacterActionState::finished;
    }
    std::vector<eOrientation> os{eOrientation::topRight,
                                 eOrientation::right,
                                 eOrientation::bottomRight,
                                 eOrientation::bottom,
                                 eOrientation::bottomLeft,
                                 eOrientation::left,
                                 eOrientation::topLeft,
                                 eOrientation::top};
    eRand::randomShuffle(os);
    const auto c = character();
    const bool keepO = (eRand::rand() % (mMaxDist/2)) != 0;
    if(keepO) os.insert(os.begin(), c->orientation());
    const auto t = c->tile();
    if(!t) return eCharacterActionState::failed;
    const auto cid = t->cityId();
    const auto home = ranchStartTile();
    const auto pen = home ? home->underBuilding() : nullptr;
    const int tx = t->x() - mStartTX;
    const int ty = t->y() - mStartTY;
    const int oldDist = std::sqrt(tx*tx + ty*ty);
    for(const auto o : os) {
        const auto tt = t->neighbour<eTile>(o);
        if(!tt || !walkable(tt) || tt->cityId() != cid) continue;
        // Ranch walkability checks the tile and its two lower neighbors.
        if(pen && (tt->underBuilding() != pen ||
                   tt->bottomLeft<eTile>()->underBuilding() != pen ||
                   tt->bottomRight<eTile>()->underBuilding() != pen)) continue;
        const int ttx = tt->x() - mStartTX;
        const int tty = tt->y() - mStartTY;
        const int dist = std::sqrt(ttx*ttx + tty*tty);
        if(dist >= mMaxDist && dist > oldDist) continue;
        turn = o;
        return eCharacterActionState::running;
    }
    return eCharacterActionState::failed;
}
