#include "emissile.h"
#include <cmath>

#include "engine/egameboard.h"
#include "engine/etile.h"
#include "characters/actions/egodaction.h"

#include "erockmissile.h"
#include "egodmissile.h"
#include "earrowmissile.h"
#include "espearmissile.h"
#include "ewavemissile.h"
#include "elavamissile.h"
#include "edustmissile.h"
#include "characters/eracinghorse.h"

eMissile::eMissile(eGameBoard& board, const eMissileType type,
                   const std::vector<ePathPoint>& path) :
    mType(type), mBoard(board), mPath(path) {
    mBoard.registerMissile(this);
}

eMissile::~eMissile() {
    mBoard.unregisterMissile(this);
}

void eMissile::incTime(const int by) {
    mTime += by;
    if(mPath.finished()) return;
    mPath.progress(0.025*mSpeed*by);
    const auto& pos = mPath.pos();
    const int tx = pos.fX;
    const int ty = pos.fY;
    const auto t = mBoard.tile(tx, ty);
    changeTile(t);
    const bool f = mPath.finished();
    if(f) {
        if(mFinish) mFinish->act();
        changeTile(nullptr);
    }
}

void eMissile::destroy() {
    changeTile(nullptr);
}

double eMissile::x() const {
    if(mTile) {
        return mPath.pos().fX - mTile->x();
    } else {
        return mPath.pos().fX;
    }
}

double eMissile::y() const {
    if(mTile) {
        return mPath.pos().fY - mTile->y();
    } else {
        return mPath.pos().fY;
    }
}

double eMissile::globalX() const {
    return mPath.pos().fX;
}

double eMissile::globalY() const {
    return mPath.pos().fY;
}

void eMissile::snapshotRenderPos(const int snapshotId) {
    mPrevGX = globalX();
    mPrevGY = globalY();
    mPrevH = height();
    mPrevSnapshotId = snapshotId;
}

void eMissile::renderPos(const double alpha, const int snapshotId,
                         const double byPerStep,
                         double& gx, double& gy, double& h) const {
    gx = globalX();
    gy = globalY();
    h = height();
    if(mPrevSnapshotId != snapshotId) return;
    if(alpha >= 1.) return;
    const double dx = gx - mPrevGX;
    const double dy = gy - mPrevGY;
    // eMissile::incTime progresses by 0.025*speed*by per step
    const double maxDist = 1. + 2.*0.025*std::abs(mSpeed)*byPerStep;
    if(dx*dx + dy*dy > maxDist*maxDist) return;
    gx = mPrevGX + dx*alpha;
    gy = mPrevGY + dy*alpha;
    h = mPrevH + (h - mPrevH)*alpha;
}

void eMissile::setFinishAction(const stdsptr<eGodAct>& act) {
    mFinish = act;
}

void eMissile::read(eReadStream& src) {
    mPath.read(src);
    src >> mTime;
    src >> mSpeed;
    mFinish = src.readGodAct(mBoard);
    const auto t = src.readTile(mBoard);
    changeTile(t);
}

void eMissile::write(eWriteStream& dst) const {
    mPath.write(dst);
    dst << mTime;
    dst << mSpeed;
    dst.writeGodAct(mFinish.get());
    dst.writeTile(mTile);
}

stdsptr<eMissile> eMissile::sCreate(
        eGameBoard& brd, const eMissileType type) {
    switch(type) {
    case eMissileType::rock:
        return e::make_shared<eRockMissile>(brd);
    case eMissileType::god:
        return e::make_shared<eGodMissile>(brd);
    case eMissileType::arrow:
        return e::make_shared<eArrowMissile>(brd);
    case eMissileType::spear:
        return e::make_shared<eSpearMissile>(brd);
    case eMissileType::wave:
        return e::make_shared<eWaveMissile>(brd);
    case eMissileType::lava:
        return e::make_shared<eLavaMissile>(brd);
    case eMissileType::dust:
        return e::make_shared<eDustMissile>(brd);
    case eMissileType::racingHorse:
        return e::make_shared<eRacingHorse>(brd);
    }
    return nullptr;
}

void eMissile::changeTile(eTile* const t) {
    if(t != mTile) {
        const auto r = ref<eMissile>();
        if(mTile) {
            mTile->removeMissile(r);
        }
        mTile = t;
        if(mTile) {
            mTile->addMissile(r);
        }
    }
}
